/* x86 QEMU installation, translation, execution-start, and MMU notification callbacks. */
#include "tracer/x86_64/tracer.hpp"
#include "tracer/options.hpp"
#include "tracer/x86_64/memory.hpp"
#include "tracer/x86_64/registers.hpp"
#include "tracer/x86_64/retirement.hpp"
#include "tracer/x86_64/session.hpp"
#include <cassert>
#include <cstdio>
#include <print>
#include <string_view>

namespace tracer::x86_64 {

// Bind register interfaces once per core; execution-time capture may start after initialization.
static void vcpu_init(qemu_plugin_id_t, unsigned cpu_index) {
    std::lock_guard<std::mutex> guard(state->decoder_mutex);
    auto * cpu = &get_cpu(cpu_index);
    if (!cpu->initialized) {
        init_registers(cpu);
        if (!cpu->pc_register) state->logger.fatal("target does not expose its architectural PC");
        cpu->initialized = true;
    }
}

// Read the actual dynamic VA on each TB entry, allowing one physical TB to execute through different virtual aliases.
static void vcpu_tb_start(unsigned int cpu_index, void *) {
    CPUState * cpu = &get_cpu(cpu_index);
    cpu->tb_vaddr = read_register(cpu, cpu->pc_register);
    cpu->fetch_page_valid = false;
}

/* Start execution: fill the previous branch's successor PA -> handle closing -> create this snapshot and capture required inputs.
 * Accept fetch information during finalization without creating new records awaiting retirement. */
template <bool CaptureRegisters> static void vcpu_instruction_start(unsigned int cpu_index, void * userdata) {
    const auto * site = static_cast<const Instruction *>(userdata);
    const auto * info = site->decoded.get();
    if (!state->active.load() && !state->closing.load() && info->static_info.marker != decoder::x86_64::Marker::WorkBegin) return;
    CPUState * cpu = &get_cpu(cpu_index);
    std::unique_lock<std::mutex> guard(cpu->mutex);
    if (state->finalized.load()) return;
    // The branch stream records the actual successor fetch; its address remains valid even if that instruction later faults.
    if (cpu->pending_branch && site->fetch_valid) {
        assert(*cpu->pending_branch < cpu->branches.size());
        cpu->branches[*cpu->pending_branch].p_addr = site->p_addr;
        cpu->pending_branch.reset();
    }
    if (state->closing.load()) {
        guard.unlock();
        finish_roi();
        return;
    }
    // Before a new execution, clear the previous unretired snapshot and interrupted REP state.
    cpu->begin_execution(info, site->p_addr);
    cpu->cancel_pending();
    if (!state->active.load() && info->static_info.marker != decoder::x86_64::Marker::WorkBegin) return;
    if (!info->selector) {
        std::string encoding;
        for (size_t index = 0; index < info->static_info.size; ++index) {
            if (index) encoding += ' ';
            encoding += std::format("{:02x}", info->static_info.special().bytes[index]);
        }
        state->logger.fatal("instruction executed in ROI has no supported decoder path: pc=0x{:x}, bytes={}", cpu->tb_vaddr + site->offset, encoding);
    }
    if (!site->fetch_valid) state->logger.fatal("instruction has no captured physical fetch");

    cpu->dynamic.info = info;
    cpu->dynamic.pc = cpu->tb_vaddr + site->offset;
    cpu->dynamic.ppc = site->p_addr;
    {
        const uint64_t pc = cpu->dynamic.pc;
        // Query the current page tables at execution, not TB translation. A new
        // TB can reuse old translated code after CR3 changes or page splitting.
        if (!cpu->fetch_page_valid || cpu->fetch_vpage != (pc >> 12)) {
            uint64_t pa;
            unsigned shift;
            bool global;
            if (!qemu_plugin_vcpu_fetch_info_ext(cpu_index, pc, &pa, &shift, &global)) state->logger.fatal("cannot query executed fetch page at 0x{:x}", pc);
            cpu->fetch_vpage = pc >> 12;
            cpu->fetch_ppage = pa >> 12;
            cpu->fetch_page_shift = shift;
            cpu->fetch_page_global = global;
            cpu->fetch_page_walk = cpu->page_walks.fetch(cpu_index, pc, shift);
            if (qemu_plugin_vcpu_x86_paging_flags(cpu_index) & 0x400) state->logger.fatal("PCID is not supported by the trace MMU model");
            cpu->fetch_page_valid = true;
        }
        cpu->pending_page_accesses.push_back(
            { pc, (cpu->fetch_ppage << 12) | (pc & 4'095), cpu->fetch_page_shift, 0, cpu->fetch_page_global, cpu->fetch_page_walk });
        if ((pc & 4'095) + info->static_info.size > 4'096) {
            const uint64_t next = (pc & ~uint64_t{ 4'095 }) + 4'096;
            uint64_t pa;
            unsigned shift;
            bool global;
            if (!qemu_plugin_vcpu_fetch_info_ext(cpu_index, next, &pa, &shift, &global))
                state->logger.fatal("cannot query executed fetch continuation at 0x{:x}", next);
            cpu->pending_page_accesses.push_back({ next, pa, shift, 0, global, cpu->page_walks.fetch(cpu_index, next, shift) });
        }
    }
    if constexpr (CaptureRegisters) capture_before(cpu, &cpu->dynamic);
}

static void vcpu_tb_translate(qemu_plugin_id_t, struct qemu_plugin_tb * tb) {
    std::lock_guard<std::mutex> guard(state->decoder_mutex);
    const uint64_t base = qemu_plugin_tb_vaddr(tb);
    // The encoding buffer spans the TB translation; each decode consumes the current instruction's valid bytes.
    std::vector<std::byte> bytes;
    bytes.reserve(15);
    qemu_plugin_register_vcpu_tb_exec_cb(tb, vcpu_tb_start, QEMU_PLUGIN_CB_R_REGS, nullptr);
    for (size_t i = 0; i < qemu_plugin_tb_n_insns(tb); ++i) {
        auto * insn = qemu_plugin_tb_get_insn(tb, i);
        const size_t size = qemu_plugin_insn_size(insn);
        bytes.resize(size);
        if (qemu_plugin_insn_data(insn, bytes.data(), size) != size) state->logger.fatal("cannot read translated x86 encoding");
        auto & site = state->instructions.emplace_back();
        site.decoded.reset(decoder::x86_64::Decoder::decode(bytes));
        site.offset = qemu_plugin_insn_vaddr(insn) - base;
        site.fetch_valid = qemu_plugin_insn_paddr(insn, &site.p_addr);
        const auto * info = site.decoded.get();

        // Register start/retirement callbacks and their register-read permissions according to the static plan.
        const auto & flags = info->static_info;
        qemu_plugin_register_vcpu_insn_exec_cb(insn,
                                               flags.start_reads_regs ? vcpu_instruction_start<true> : vcpu_instruction_start<false>,
                                               flags.start_reads_regs ? QEMU_PLUGIN_CB_R_REGS : QEMU_PLUGIN_CB_NO_REGS,
                                               &site);
        // Memory callbacks supply transaction values for dynamic path selection and dependency matching; atomics use separate callback instances.
        if (flags.memory)
            qemu_plugin_register_vcpu_mem_cb(insn,
                                             info->static_info.atomic_memory ? vcpu_memory<true> : vcpu_memory<false>,
                                             QEMU_PLUGIN_CB_NO_REGS,
                                             QEMU_PLUGIN_MEM_RW,
                                             nullptr);
        qemu_plugin_register_vcpu_insn_retire_cb(insn,
                                                 flags.special().observes_xcr0 ? vcpu_xcr0_retire
                                                 : flags.simple                ? vcpu_simple_retire
                                                                               : vcpu_instruction_retire,
                                                 flags.retire_reads_regs ? QEMU_PLUGIN_CB_R_REGS : QEMU_PLUGIN_CB_NO_REGS,
                                                 flags.simple ? nullptr : &site);
    }
}

// ISA backends supply only the core state lock and retirement position; the shared capture layer maintains event formats.
static void mmu_event(qemu_plugin_id_t, unsigned index, uint32_t flags, uint64_t va) {
    if (!state || !state->active) return;
    auto * cpu = &get_cpu(index);
    std::lock_guard<std::mutex> guard(cpu->mutex);
    if (!state->active || state->finalized) return;
    cpu->mmu_events.notify(flags, va, cpu->written.idx.instr + cpu->instructions.size());
    cpu->fetch_page_valid = false;
}

static void plugin_exit(qemu_plugin_id_t, void *) { finalize(); }

int qemu_plugin_install(qemu_plugin_id_t id, const qemu_info_t * info, int argc, char ** argv) {
    if (installed || lifecycle == Lifecycle::Finalized) {
        std::println(stderr, "gipsim x86 plugin: only one installation is supported per process");
        return -1;
    }
    initialize();
    if (!info->system_emulation || std::string_view(info->target_name) != "x86_64") {
        std::println(stderr, "gipsim x86 plugin requires x86_64 full-system emulation");
        finalize();
        return -1;
    }
    Options options;
    if (!parse_arguments(argc, argv, options)) {
        std::println(stderr, "gipsim plugin: {}", option_usage);
        finalize();
        return -1;
    }
    auto session = std::make_unique<Session>("tracer.x86_64");
    session->trace_path = std::move(options.trace_path);
    session->max_instructions = options.max_instructions;
    session->cpus.reserve(info->system.smp_vcpus);
    for (unsigned core = 0; core < info->system.smp_vcpus; ++core) {
        auto cpu = std::make_unique<CPUState>();
        session->cpus.push_back(std::move(cpu));
    }
    state = session.release();

    // Translate TBs throughout execution; execution callbacks gate capture by ROI state, so pretranslated TBs can also be recorded.
    qemu_plugin_register_vcpu_init_cb(id, vcpu_init);
    qemu_plugin_register_vcpu_tb_trans_cb_pcrel(id, vcpu_tb_translate);
    qemu_plugin_register_vcpu_tlb_invalidate_cb(id, mmu_event);
    installed = true;
    qemu_plugin_register_atexit_cb(id, plugin_exit, nullptr);
    return 0;
}

} // namespace tracer::x86_64
