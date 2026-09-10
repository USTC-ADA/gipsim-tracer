/* x86 successful retirement, REP iterations, record appends, and synchronization dependency commits. */
#include "tracer/x86_64/retirement.hpp"
#include "tracer/x86_64/memory.hpp"
#include "tracer/x86_64/registers.hpp"
#include "tracer/x86_64/session.hpp"
#include <algorithm>
#include <cassert>

namespace tracer::x86_64 {

namespace {

void emit_instruction(unsigned index, decoder::x86_64::InstrDynamicInfo * pending, std::optional<uint64_t> branch_target = std::nullopt);

// Extract the first read and last write for acquire/release matching; AMOs serve both roles.
decoder::x86_64::MemoryAccess * first_load(decoder::x86_64::InstrDynamicInfo * pending) {
    for (size_t index = 0; index < pending->memory.size(); ++index) {
        decoder::x86_64::MemoryAccess * access = &pending->memory[index];
        if (!access->metadata_only && access->type != decoder::x86_64::MEMORY_WRITE) return access;
    }
    return nullptr;
}

decoder::x86_64::MemoryAccess * last_store(decoder::x86_64::InstrDynamicInfo * pending) {
    for (size_t index = pending->memory.size(); index > 0; --index) {
        decoder::x86_64::MemoryAccess * access = &pending->memory[index - 1];
        if (!access->metadata_only && access->type != decoder::x86_64::MEMORY_READ) return access;
    }
    return nullptr;
}

const PageAccess * captured_page(const CPUState * cpu, uint64_t va, uint64_t pa, bool fetch) {
    for (const auto & page : cpu->pending_page_accesses)
        if ((page.kind == 0) == fetch && (page.vaddr >> 12) == (va >> 12) && (page.paddr >> 12) == (pa >> 12)) return &page;
    return nullptr;
}

void instruction_record(unsigned cpu_index, CPUState * cpu, const decoder::x86_64::InstrDynamicInfo * pending, int32_t index) {
    const auto & info = pending->info->static_info;
    if (cpu->mmu_events.commit(cpu->position().idx.instr + 1)) cpu->fetch_page_valid = false;
    const auto * page = captured_page(cpu, pending->pc, pending->ppc, true);
    if (!page) state->logger.fatal("retired instruction has no actual fetch translation");
    uint64_t next_pa = 0;
    uint8_t next_attributes = 0;
    uint32_t next_path = 0;
    if ((pending->pc & 4'095) + info.size > 4'096) {
        const auto va = (pending->pc & ~uint64_t{ 4'095 }) + 4'096;
        for (const auto & next : cpu->pending_page_accesses)
            if (next.kind == 0 && next.vaddr == va) {
                next_pa = next.paddr;
                next_attributes = page_attributes(next.page_shift, next.global);
                next_path = next.page_walk;
                break;
            }
        if (!next_attributes) state->logger.fatal("cross-page fetch has no continuation translation");
    }
    cpu->instruction(pending->ppc,
                     pending->pc,
                     info.size,
                     index,
                     info.branch_kind,
                     page_attributes(page->page_shift, page->global),
                     page->page_walk,
                     next_pa,
                     next_attributes,
                     next_path);
}

void append_memory(CPUState * cpu, const decoder::x86_64::InstrDynamicInfo * pending, const decoder::x86_64::PathInfo & layout, int32_t uops_index) {
    // Normalize only CMPS output source/destination address order, without changing data used for dependency matching.
    const bool reverse = pending->memory.size() == 2 && pending->info->static_info.special().repeat_cmps;
    const auto append_access = [&](const decoder::x86_64::MemoryAccess & access) {
        const auto * page = captured_page(cpu, access.va, access.pa, false);
        if (!page && !access.metadata_only) state->logger.fatal("normalized memory access has no captured translation");
        uint8_t next_attributes = 0;
        uint32_t next_path = 0;
        if ((access.va & 4'095) + access.size > 4'096) {
            const auto next_va = (access.va & ~uint64_t{ 4'095 }) + 4'096;
            const auto * next = captured_page(cpu, next_va, access.next_page_pa, false);
            if (!next && !access.metadata_only) state->logger.fatal("cross-page memory access has no continuation translation");
            if (next) {
                next_attributes = page_attributes(next->page_shift, next->global);
                next_path = next->page_walk;
            }
        }
        cpu->memory(access.pa,
                    access.va,
                    access.size,
                    page ? page_attributes(page->page_shift, page->global) : 0,
                    page ? page->page_walk : 0,
                    access.next_page_pa,
                    next_attributes,
                    next_path);
    };
    if (layout.address_check_sources.empty()) {
        for (size_t i = 0; i < pending->memory.size(); ++i) append_access(pending->memory[reverse ? 1 - i : i]);
    }
    else {
        size_t ordinal = 0, data_index = 0;
        for (auto * u = trace::IrBuilder::instr_list().at(uops_index); u; u = u->next(), ++ordinal) {
            const auto type = u->type();
            if (type != trace::MicroOp::Type::LOAD && type != trace::MicroOp::Type::STORE && type != trace::MicroOp::Type::TRANSLATE) continue;
            const auto source = layout.address_check_sources[ordinal];
            const auto index = type == trace::MicroOp::Type::TRANSLATE ? source - 1 : data_index++;
            if (index >= pending->memory.size()) LOG_FATAL("Address-check EA has no stable QEMU data transaction (source={})", source);
            append_access(pending->memory[index]);
        }
        if (data_index != pending->memory.size()) LOG_FATAL("Data and address-check streams disagree");
    }
}

// Both retirement entries share checkpoints and batch counting; instructions and address streams are fully appended before publication.
void account_retirement(unsigned cpu_index, CPUState * cpu) {
    // Save the periodic cursor at batch boundaries; merge unpublished increments into the global count when they reach the batch size.
    const size_t count = cpu->position().idx.instr;
    if (count % InstructionBatchSize == 0) cpu->periods.push_back(cpu->position());
    if (cpu->instructions.size() >= InstructionBatchSize) state->publish(cpu_index, *cpu);
}

/* Commit successful execution: prepare logical accesses and path -> match acquire -> append streams -> publish release.
 * The caller holds this core's lock; close ROI recording when batch publication reaches the global instruction limit. */
void emit_instruction(unsigned int cpu_index, decoder::x86_64::InstrDynamicInfo * pending, std::optional<uint64_t> branch_target) {
    const auto & decoded = *pending->info;
    const auto & info = decoded.static_info;
    CPUState * cpu = &get_cpu(cpu_index);
    const unsigned path = prepare_memory(cpu_index, cpu, pending);
    const auto & layout = info.paths[path];
    const int32_t uops_index = static_cast<int32_t>(decoded.instr_idx + layout.instr_offset);
    if (layout.memory_types.size() != pending->memory.size())
        state->logger.fatal("final memory stream does not match the selected uop path: pc=0x{:x}, expected={}, actual={}",
                            pending->pc,
                            layout.memory_types.size(),
                            pending->memory.size());

    const auto * load = first_load(pending);
    auto dependency_lock = state->synchronization.begin_retirement(info.acquire, info.release, cpu->synchronization, *cpu, load);

    // Append one dynamic instruction, then memory and branch addresses in its uops' consumption order.
    instruction_record(cpu_index, cpu, pending, uops_index);

    append_memory(cpu, pending, layout, uops_index);
    // Only ISA-confirmed internal backedges provide targets directly; other branches await the next actual fetch.
    if (info.branch) {
        if (branch_target) { cpu->branches.push_back({ *branch_target }); }
        else {
            cpu->pending_branch = cpu->branches.size();
            cpu->branches.push_back({ 0 });
        }
    }

    const auto * store = last_store(pending);
    state->synchronization.finish_retirement(cpu_index,
                                             info.acquire,
                                             info.release,
                                             cpu->synchronization,
                                             *cpu,
                                             load,
                                             store,
                                             store && store->type == decoder::x86_64::MEMORY_ATOMIC);

    if (dependency_lock.owns_lock()) dependency_lock.unlock();
    account_retirement(cpu_index, cpu);
}

void retire_instruction(unsigned cpu_index, CPUState * cpu, decoder::x86_64::InstrDynamicInfo * pending) {
    const auto & info = pending->info->static_info;
    if (info.retire_reads_regs) capture_after(cpu, pending);
    if (info.special().iret_width) normalize_x86_iret_memory(pending);
    if (!info.special().repeat_string) {
        emit_instruction(cpu_index, pending);
        if (info.special().monitor) {
            cpu->x86_monitor_vaddr = pending->pre_rax;
            cpu->x86_monitor_valid = true;
        }
        return;
    }
    // An empty completion callback after a same-address final iteration only consumes the suppression flag; REP with an initial zero count still commits normally.
    if (pending->memory.empty() && cpu->suppress_repeat_empty && cpu->suppress_repeat_pc == pending->ppc) {
        cpu->suppress_repeat_empty = false;
        return;
    }
    // An unchanged PC with a remaining count denotes continuation; known internal backedges may directly use the current physical PC.
    const bool has_memory = !pending->memory.empty();
    const bool continuing = has_memory && pending->repeat_at_same_pc && pending->repeat_has_remaining;
    const bool internal_fetch = continuing || (!has_memory && pending->repeat_at_same_pc);
    emit_instruction(cpu_index, pending, internal_fetch ? std::optional<uint64_t>(pending->ppc) : std::nullopt);
    cpu->repeat_continuing = continuing;
    if (!continuing) {
        cpu->suppress_repeat_empty = has_memory && pending->repeat_at_same_pc;
        cpu->suppress_repeat_pc = pending->ppc;
    }
}

} // namespace

/* Successful retirement: read current execution -> handle workbegin -> commit path -> handle workend/instruction limit.
 * workbegin opens ROI before committing itself; workend closes ROI after committing itself; both markers remain in the stream.
 * Release this core's lock before cross-core finalization to follow the common finalization lock order. */
void vcpu_instruction_retire(unsigned int cpu_index, void * userdata) {
    const decoder::x86_64::DecodeResult * info = static_cast<const Instruction *>(userdata)->decoded.get();
    if (!state->active.load() && !state->closing.load() && info->static_info.marker != decoder::x86_64::Marker::WorkBegin) return;
    CPUState * cpu = &get_cpu(cpu_index);
    std::unique_lock<std::mutex> guard(cpu->mutex);
    if (state->finalized.load()) return;
    if (state->closing.load()) {
        guard.unlock();
        finish_roi();
        return;
    }
    auto * pending = cpu->pending();
    if (pending) {
        info = pending->info;
        if (info->static_info.marker == decoder::x86_64::Marker::WorkBegin) state->start();
        retire_instruction(cpu_index, cpu, pending);
        cpu->cancel_pending();
    }
    if (info->static_info.marker == decoder::x86_64::Marker::WorkEnd && state->active) { state->close(); }
    guard.unlock();
    if (state->closing.load()) finish_roi();
}

/* Single-path instructions needing no extra capture append directly to the instruction stream and update periodic checkpoints and batch counts.
 * These instructions have no memory accesses; retain the pending load until a new load or acquire consumes it. */
void vcpu_simple_retire(unsigned int cpu_index, void *) {
    if (!state->active.load()) {
        if (state->closing.load()) finish_roi();
        return;
    }
    CPUState * cpu = &get_cpu(cpu_index);
    std::unique_lock<std::mutex> guard(cpu->mutex);
    if (!state->active.load()) return;
    const auto * pending = cpu->pending();
    if (!pending) return;
    const auto & current = *pending->info;
    instruction_record(cpu_index, cpu, pending, static_cast<int32_t>(current.instr_idx));
    cpu->cancel_pending();
    account_retirement(cpu_index, cpu);
    guard.unlock();
    if (state->closing.load()) finish_roi();
}

// Successful retirement is the only evidence used to update XCR0. Register
// operands survive XSETBV; XGETBV(0) returns the same state in EDX:EAX.
void vcpu_xcr0_retire(unsigned int cpu_index, void * userdata) {
    auto * cpu = &get_cpu(cpu_index);
    {
        std::lock_guard<std::mutex> guard(cpu->mutex);
        // Scalar read wrapper: assemble values in target little-endian order; wide registers should use the byte-view interface below.
        if (static_cast<uint32_t>(read_register(cpu, cpu->gpr_registers[1])) == 0) {
            const uint64_t low = static_cast<uint32_t>(read_register(cpu, cpu->gpr_registers[0]));
            const uint64_t high = static_cast<uint32_t>(read_register(cpu, cpu->gpr_registers[2]));
            cpu->xcr0 = (high << 32) | low;
        }
    }
    vcpu_instruction_retire(cpu_index, userdata);
}

} // namespace tracer::x86_64
