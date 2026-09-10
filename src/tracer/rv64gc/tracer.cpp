/* QEMU installation, translation, execution-start, and MMU notification callbacks. */
#include "tracer/rv64gc/tracer.hpp"
#include "tracer/options.hpp"
#include "tracer/rv64gc/memory.hpp"
#include "tracer/rv64gc/registers.hpp"
#include "tracer/rv64gc/retirement.hpp"
#include "tracer/rv64gc/session.hpp"

namespace tracer::rv64gc {

static void vcpu_init(qemu_plugin_id_t, unsigned index) { initialize_registers(get_cpu(index)); }

static void vcpu_tb_start(unsigned index, void *) {
    auto & core = get_cpu(index);
    capture_tb_pc(core);
    core.fetch_page_valid = false;
}

void vcpu_instruction_start(unsigned index, void * userdata) {
    const auto * site = static_cast<const Instruction *>(userdata);
    const auto * decoded = site->decoded.get();
    const auto & info = decoded->static_info;
    if (!state->active && !state->closing && info.marker != decoder::rv64gc::Marker::WorkBegin) return;
    auto & core = get_cpu(index);
    std::unique_lock<std::mutex> guard(core.mutex);
    if (state->finalized) return;
    if (core.pending_branch && site->fetch_valid) {
        core.branches[*core.pending_branch].p_addr = site->p_addr;
        core.pending_branch.reset();
    }
    if (state->closing) {
        guard.unlock();
        finish_roi();
        return;
    }
    core.cancel_pending();
    if (!decoded->selector || !site->fetch_valid) state->logger.fatal("unsupported instruction or unavailable fetch address at {:#x}", site->p_addr);
    const uint64_t va = core.tb_vaddr + site->offset;
    if (!core.fetch_page_valid || core.fetch_page != (va >> 12)) {
        uint64_t pa;
        unsigned shift;
        bool global;
        if (!qemu_plugin_vcpu_fetch_info_ext(index, va, &pa, &shift, &global) || pa != site->p_addr)
            state->logger.fatal("cannot obtain current fetch translation at {:#x}", va);
        core.fetch_page = va >> 12;
        core.fetch_page_size = page_attributes(shift, global);
        core.fetch_page_walk = core.page_walks.fetch(index, va, shift);
        core.fetch_page_valid = true;
    }
    // RVC allows 32-bit instructions on halfword boundaries; record the second fetch when crossing a base page.
    core.next_fetch_page_size = 0;
    core.next_fetch_page_walk = 0;
    if ((va & 4'095) + info.size > 4'096) {
        unsigned shift;
        bool global;
        if (!qemu_plugin_vcpu_fetch_info_ext(index, (va | 4'095) + 1, &core.next_fetch_page_pa, &shift, &global))
            state->logger.fatal("cross-page instruction lacks second translation");
        core.next_fetch_page_size = page_attributes(shift, global);
        core.next_fetch_page_walk = core.page_walks.fetch(index, (va | 4'095) + 1, shift);
    }
    core.dynamic.info = decoded;
    core.dynamic.pc = va;
    core.dynamic.ppc = site->p_addr;
}

static void vcpu_tb_translate(qemu_plugin_id_t, qemu_plugin_tb * tb) {
    std::lock_guard<std::mutex> guard(state->decoder_mutex);
    const uint64_t base = qemu_plugin_tb_vaddr(tb);
    qemu_plugin_register_vcpu_tb_exec_cb(tb, vcpu_tb_start, QEMU_PLUGIN_CB_R_REGS, nullptr);
    std::vector<std::byte> bytes;
    bytes.reserve(4);
    for (size_t i = 0; i < qemu_plugin_tb_n_insns(tb); ++i) {
        auto * insn = qemu_plugin_tb_get_insn(tb, i);
        bytes.resize(qemu_plugin_insn_size(insn));
        if (qemu_plugin_insn_data(insn, bytes.data(), bytes.size()) != bytes.size()) state->logger.fatal("cannot read translated encoding");
        auto & site = state->instructions.emplace_back();
        site.decoded.reset(decoder::rv64gc::Decoder::decode(bytes));
        site.offset = qemu_plugin_insn_vaddr(insn) - base;
        site.fetch_valid = qemu_plugin_insn_paddr(insn, &site.p_addr);
        const auto & info = site.decoded->static_info;
        qemu_plugin_register_vcpu_insn_exec_cb(insn, vcpu_instruction_start, QEMU_PLUGIN_CB_NO_REGS, &site);
        qemu_plugin_register_vcpu_insn_retire_cb(insn, vcpu_instruction_retire, QEMU_PLUGIN_CB_NO_REGS, &site);
        if (info.memory)
            qemu_plugin_register_vcpu_mem_cb(insn,
                                             info.atomic_memory       ? vcpu_memory<true, false>
                                             : info.store_conditional ? vcpu_memory<false, true>
                                                                      : vcpu_memory<false, false>,
                                             QEMU_PLUGIN_CB_NO_REGS,
                                             QEMU_PLUGIN_MEM_RW,
                                             nullptr);
    }
}

// Buffer local notifications until retirement; the target core records broadcasts directly at execution boundaries.
static void mmu_event(qemu_plugin_id_t, unsigned index, uint32_t flags, uint64_t va) {
    if (!state || !state->active) return;
    auto & core = get_cpu(index);
    std::lock_guard<std::mutex> guard(core.mutex);
    if (!state->active || state->finalized) return;
    core.mmu_events.notify(flags, va, core.position().idx.instr);
    core.fetch_page_valid = false;
}

static void plugin_exit(qemu_plugin_id_t, void *) { finalize(); }

int qemu_plugin_install(qemu_plugin_id_t id, const qemu_info_t * info, int argc, char ** argv) {
    if (lifecycle != Lifecycle::Uninitialized) return -1;
    initialize();
    const auto fail = [] {
        state->logger.error("{}", option_usage);
        finalize();
        return -1;
    };
    if (!info->system_emulation) return fail();
    Options options;
    if (!parse_arguments(argc, argv, options)) return fail();
    state->trace_path = std::move(options.trace_path);
    state->max_instructions = options.max_instructions;
    for (int i = 0; i < info->system.smp_vcpus; ++i) state->cpus.push_back(std::make_unique<CPUState>());
    qemu_plugin_register_vcpu_init_cb(id, vcpu_init);
    qemu_plugin_register_vcpu_tb_trans_cb_pcrel(id, vcpu_tb_translate);
    qemu_plugin_register_vcpu_tlb_invalidate_cb(id, mmu_event);
    qemu_plugin_register_atexit_cb(id, plugin_exit, nullptr);
    return 0;
}

} // namespace tracer::rv64gc
