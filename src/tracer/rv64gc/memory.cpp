/* Capture actual memory transactions and normalize logical accesses as required by the ISA. */
#include "tracer/rv64gc/memory.hpp"
#include "tracer/rv64gc/registers.hpp"
#include "tracer/rv64gc/session.hpp"
#include <algorithm>
#include <cassert>
#include <cstring>

namespace tracer::rv64gc {

// Copy value slots within the callback; atomic reads/writes share one explicit access, and SC accepts only successful writes.
template <bool Atomic, bool Conditional> void vcpu_memory(unsigned index, qemu_plugin_meminfo_t meminfo, uint64_t va, void *) {
    if (!state->active) return;
    auto & core = get_cpu(index);
    std::lock_guard<std::mutex> guard(core.mutex);
    if (!state->active || !core.dynamic.info) return;
    const bool store = qemu_plugin_mem_is_store(meminfo);
    if constexpr (Conditional)
        if (!store || !qemu_plugin_mem_is_successful(meminfo)) return;
    const auto * address = qemu_plugin_get_hwaddr(meminfo, va);
    if (!address) state->logger.fatal("memory callback has no physical address");
    auto & accesses = core.dynamic.memory;
    if (!Atomic || accesses.empty()) {
        auto & access = accesses.emplace_back();
        access.va = va;
        access.pa = qemu_plugin_hwaddr_phys_addr(address);
        access.page_size = page_attributes(qemu_plugin_hwaddr_page_shift(address), qemu_plugin_hwaddr_is_global(address));
        access.page_walk = core.page_walks.memory(address);
        access.type = Atomic ? decoder::rv64gc::MEMORY_ATOMIC : store ? decoder::rv64gc::MEMORY_WRITE : decoder::rv64gc::MEMORY_READ;
    }
    auto & access = accesses.back();
    const auto value = qemu_plugin_mem_get_value(meminfo);
    uint64_t low = 0;
    unsigned size = 0;
    switch (value.type) {
    case QEMU_PLUGIN_MEM_VALUE_U8:
        size = 1;
        low = value.data.u8;
        break;
    case QEMU_PLUGIN_MEM_VALUE_U16:
        size = 2;
        low = value.data.u16;
        break;
    case QEMU_PLUGIN_MEM_VALUE_U32:
        size = 4;
        low = value.data.u32;
        break;
    case QEMU_PLUGIN_MEM_VALUE_U64:
        size = 8;
        low = value.data.u64;
        break;
    default:
        state->logger.fatal("unsupported transaction value width");
    }
    assert(size == (1u << qemu_plugin_mem_size_shift(meminfo)));
    assert(access.va == va && access.pa == qemu_plugin_hwaddr_phys_addr(address));
    assert(!access.size || access.size == size);
    access.size = size;
    if ((va & 4'095) + size > 4'096) {
        const auto * next = qemu_plugin_get_hwaddr(meminfo, (va | 4'095) + 1);
        if (!next) state->logger.fatal("cross-page memory callback lacks second translation");
        access.next_page_pa = qemu_plugin_hwaddr_phys_addr(next);
        access.next_page_size = page_attributes(qemu_plugin_hwaddr_page_shift(next), qemu_plugin_hwaddr_is_global(next));
        access.next_page_walk = core.page_walks.memory(next);
    }
    auto * destination = Atomic && store ? access.written_value : access.value;
    for (unsigned i = 0; i < size; ++i) destination[i] = low >> (i * 8);
    if (Atomic && store) access.written_value_valid = true;
    else access.value_valid = true;
}

template void vcpu_memory<false, false>(unsigned, qemu_plugin_meminfo_t, uint64_t, void *);
template void vcpu_memory<true, false>(unsigned, qemu_plugin_meminfo_t, uint64_t, void *);
template void vcpu_memory<false, true>(unsigned, qemu_plugin_meminfo_t, uint64_t, void *);

} // namespace tracer::rv64gc
