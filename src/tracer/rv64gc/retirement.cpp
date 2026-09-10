/* Select paths, append records, and establish synchronization dependencies at successful retirement. */
#include "tracer/rv64gc/retirement.hpp"
#include "tracer/rv64gc/memory.hpp"
#include "tracer/rv64gc/session.hpp"

namespace tracer::rv64gc {

// One retirement: backend capture/path selection -> match committed releases -> append streams -> publish this release.
static void commit_instruction(unsigned index, CPUState & core) {
    auto & dynamic = core.dynamic;
    const auto & info = dynamic.info->static_info;
    const ptrdiff_t selected = dynamic.info->selector(dynamic);
    const auto & path = info.paths.at(selected);
    if (dynamic.memory.size() != path.memory_count)
        state->logger.fatal("instruction at {:#x}: expected {} accesses, got {}", dynamic.ppc, path.memory_count, dynamic.memory.size());
    const auto before = core.position();
    if (core.mmu_events.commit(before.idx.instr + 1)) core.fetch_page_valid = false;
    const decoder::rv64gc::MemoryAccess * load = nullptr;
    const decoder::rv64gc::MemoryAccess * store = nullptr;
    for (const auto & access : dynamic.memory) {
        if (!access.value_valid || (access.type == decoder::rv64gc::MEMORY_ATOMIC && !access.written_value_valid))
            state->logger.fatal("retired memory access lacks a transaction value");
        if (access.type != decoder::rv64gc::MEMORY_WRITE && !load) load = &access;
        if (access.type != decoder::rv64gc::MEMORY_READ) store = &access;
    }
    auto guard = state->synchronization.begin_retirement(info.acquire, info.release, core.synchronization, core, load);
    core.instruction(dynamic.ppc,
                     dynamic.pc,
                     info.size,
                     dynamic.info->instr_idx + path.instr_offset,
                     info.branch_kind,
                     core.fetch_page_size,
                     core.fetch_page_walk,
                     core.next_fetch_page_pa,
                     core.next_fetch_page_size,
                     core.next_fetch_page_walk);
    for (const auto & access : dynamic.memory)
        core.memory(access.pa, access.va, access.size, access.page_size, access.page_walk, access.next_page_pa, access.next_page_size, access.next_page_walk);
    if (info.branch) {
        core.pending_branch = core.branches.size();
        core.branches.push_back({ 0 });
    }
    if (core.position().idx.instr % 1'000 == 0) core.periods.push_back(core.position());
    state->synchronization
        .finish_retirement(index, info.acquire, info.release, core.synchronization, core, load, store, store && store->type == decoder::rv64gc::MEMORY_ATOMIC);
    if (guard.owns_lock()) guard.unlock();
    if (core.instructions.size() >= 1'000) state->publish(index, core);
}

void vcpu_instruction_retire(unsigned index, void * userdata) {
    const auto * site = static_cast<const Instruction *>(userdata);
    const auto * decoded = site->decoded.get();
    if (!state->active && !state->closing && decoded->static_info.marker != decoder::rv64gc::Marker::WorkBegin) return;
    auto & core = get_cpu(index);
    std::unique_lock<std::mutex> guard(core.mutex);
    if (state->finalized) return;
    if (!state->closing && core.dynamic.info) {
        const auto marker = core.dynamic.info->static_info.marker;
        if (marker == decoder::rv64gc::Marker::WorkBegin) { state->start(); }
        commit_instruction(index, core);
        core.cancel_pending();
        if (marker == decoder::rv64gc::Marker::WorkEnd) state->close();
    }
    guard.unlock();
    if (state->closing) finish_roi();
}

} // namespace tracer::rv64gc
