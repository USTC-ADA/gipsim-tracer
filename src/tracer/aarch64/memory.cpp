/* Capture actual memory transactions and normalize logical accesses as required by the ISA. */
#include "tracer/aarch64/memory.hpp"
#include "tracer/aarch64/registers.hpp"
#include "tracer/aarch64/session.hpp"
#include <algorithm>
#include <cassert>
#include <cstring>

namespace tracer::aarch64 {

static bool predicate_bit(std::span<const uint8_t> predicate, unsigned bit) { return bit / 8 < predicate.size() && (predicate[bit / 8] & (1u << (bit % 8))); }

// Add metadata only for address-only operations without ordinary callbacks; DC ZVA requires actual write values.
static void metadata_access(unsigned index, CPUState & cpu) {
    auto & dynamic = cpu.dynamic;
    const auto & info = dynamic.info->static_info;
    const auto & address = info.special().metadata_address;
    if (!dynamic.memory.empty() || address.kind == decoder::aarch64::MetaAddress::Kind::None) return;
    if (address.kind == decoder::aarch64::MetaAddress::Kind::Zero) common::Logger::get("tracer.aarch64").fatal("retired DC ZVA has no zero-store callbacks");
    uint64_t va = address.pc_relative ? dynamic.pc : address.base < 0 ? 0 : read_scalar(cpu, cpu.gprs[address.base]);
    uint64_t offset = address.index < 0 ? 0 : read_scalar(cpu, cpu.gprs[address.index]);
    if (address.index32) offset = static_cast<uint32_t>(offset);
    if (address.index_signed) offset = static_cast<int32_t>(offset);
    va += (offset << address.shift) + address.displacement;
    const bool cache = address.kind == decoder::aarch64::MetaAddress::Kind::Cache;
    if (cache) va &= ~uint64_t(63);
    uint64_t pa;
    if (!qemu_plugin_vcpu_translate_vaddr(index, va, &pa)) {
        if (cache) common::Logger::get("tracer.aarch64").fatal("cannot translate cache-maintenance address");
        return;
    }
    auto & access = dynamic.memory.emplace_back();
    access.va = va;
    access.pa = pa;
    access.size = 1;
    access.type = cache ? decoder::aarch64::MEMORY_WRITE : decoder::aarch64::MEMORY_READ;
    access.metadata_only = true;
}

// Group contiguous accesses into logical requests by known uop widths; neither split equally by expected count nor join noncontiguous addresses.
static void normalize_contiguous(std::vector<decoder::aarch64::MemoryAccess> & memory, size_t expected, unsigned chunk) {
    if (!chunk || !expected || memory.empty() || memory.size() == expected) return;
    std::vector<decoder::aarch64::MemoryAccess> fragments(memory);
    std::ranges::sort(fragments, {}, &decoder::aarch64::MemoryAccess::va);
    if (fragments.front().type == decoder::aarch64::MEMORY_ATOMIC) return;
    for (size_t i = 1; i < fragments.size(); ++i)
        if (fragments[i - 1].va + fragments[i - 1].size != fragments[i].va || fragments[i - 1].type != fragments[i].type) return;
    const uint64_t base = fragments.front().va;
    const size_t total = fragments.back().va + fragments.back().size - base;
    if ((total + chunk - 1) / chunk != expected) return;
    memory.clear();
    for (size_t offset = 0; offset < total; offset += chunk) {
        auto & combined = memory.emplace_back();
        combined.va = base + offset;
        combined.size = std::min<size_t>(chunk, total - offset);
        combined.type = fragments.front().type;
        combined.value_valid = fragments.front().value_valid;
        combined.written_value_valid = fragments.front().written_value_valid;
        for (const auto & fragment : fragments) {
            if (fragment.va <= combined.va && combined.va < fragment.va + fragment.size) {
                const bool second = (fragment.va >> 12) != (combined.va >> 12);
                combined.pa = second ? fragment.next_page_pa + (combined.va & 4'095) : fragment.pa + combined.va - fragment.va;
                combined.page_size = second ? fragment.next_page_size : fragment.page_size;
                combined.page_walk = second ? fragment.next_page_walk : fragment.page_walk;
            }
            const uint64_t boundary = (combined.va | 4'095) + 1;
            if (boundary < combined.va + combined.size && fragment.va <= boundary && boundary < fragment.va + fragment.size) {
                const bool second = (fragment.va >> 12) != (boundary >> 12);
                combined.next_page_pa = second ? fragment.next_page_pa : fragment.pa + boundary - fragment.va;
                combined.next_page_size = second ? fragment.next_page_size : fragment.page_size;
                combined.next_page_walk = second ? fragment.next_page_walk : fragment.page_walk;
            }
            const uint64_t begin = std::max(fragment.va, combined.va);
            const uint64_t end = std::min(fragment.va + fragment.size, combined.va + combined.size);
            if (begin >= end) continue;
            if (fragment.value_valid) std::memcpy(combined.value + begin - combined.va, fragment.value + begin - fragment.va, end - begin);
            if (fragment.written_value_valid)
                std::memcpy(combined.written_value + begin - combined.va, fragment.written_value + begin - fragment.va, end - begin);
        }
    }
}

// Place vector transactions into statically described logical windows, retaining predicate-induced byte holes and each window's address.
static void normalize_vector(CPUState & cpu) {
    auto & memory = cpu.dynamic.memory;
    const auto & layout = cpu.dynamic.info->static_info.special().vector_layout;
    if (!layout.enabled || memory.empty()) return;
    const unsigned vector_bytes = read_scalar(cpu, cpu.vector_granules) * 8;
    const unsigned stride = layout.fixed_stride                ? layout.fixed_stride
                            : layout.predicate_register_access ? vector_bytes / 8
                                                               : (vector_bytes >> layout.element_shift) << layout.memory_shift;
    if (!stride || stride > sizeof(decoder::aarch64::MemoryAccess::value)) common::Logger::get("tracer.aarch64").fatal("unsupported SVE logical access width");
    const auto predicate = layout.predicated ? read_bytes(cpu, cpu.predicates[layout.predicate_register]) : std::span<const uint8_t>{};
    const unsigned predicate_bytes = layout.fixed_stride ? std::min(vector_bytes, layout.fixed_stride) : vector_bytes;
    unsigned first_lane = 0;
    while (!predicate.empty() && (first_lane << layout.element_shift) < predicate_bytes && !predicate_bit(predicate, first_lane << layout.element_shift))
        ++first_lane;
    if ((first_lane << layout.element_shift) >= predicate_bytes) common::Logger::get("tracer.aarch64").fatal("memory event without active predicate");
    const auto & first = memory.front();
    const uint64_t base = first.va - (uint64_t(first_lane * layout.transfers) << layout.memory_shift);
    std::vector<decoder::aarch64::MemoryAccess> logical(layout.transfers);
    for (unsigned i = 0; i < layout.transfers; ++i) {
        auto & access = logical[i];
        access.va = base + i * stride;
        access.size = stride;
        access.type = first.type;
        access.byte_enable_valid = true;
        access.value_valid = first.value_valid;
        access.written_value_valid = first.written_value_valid;
    }
    for (const auto & fragment : memory) {
        if (fragment.va < base || fragment.va + fragment.size > base + layout.transfers * stride || fragment.type != first.type)
            common::Logger::get("tracer.aarch64").fatal("SVE callback lies outside its logical window");
        for (unsigned byte = 0; byte < fragment.size; ++byte) {
            const uint64_t offset = fragment.va + byte - base;
            auto & access = logical[offset / stride];
            const unsigned within = offset % stride;
            if (!access.byte_enable) {
                access.pa = fragment.pa + byte - within;
                access.page_size = fragment.page_size;
                access.page_walk = fragment.page_walk;
            }
            if ((access.va >> 12) != ((fragment.va + byte) >> 12)) {
                const bool second = (fragment.va >> 12) != ((fragment.va + byte) >> 12);
                access.next_page_pa = second ? fragment.next_page_pa : (fragment.pa + byte) & ~uint64_t(4'095);
                access.next_page_size = second ? fragment.next_page_size : fragment.page_size;
                access.next_page_walk = second ? fragment.next_page_walk : fragment.page_walk;
            }
            access.byte_enable |= uint64_t(1) << within;
            access.value[within] = fragment.value[byte];
            access.written_value[within] = fragment.written_value[byte];
        }
    }
    memory.clear();
    for (auto & access : logical)
        if (access.byte_enable) memory.push_back(access);
}

// Gather selects paths per element; structure accesses select by whether each window has valid elements; first-fault uses the successful prefix.
static unsigned memory_mask(CPUState & cpu) {
    const auto & info = cpu.dynamic.info->static_info;
    const unsigned vector_bytes = read_scalar(cpu, cpu.vector_granules) * 8;
    if (!vector_bytes || !info.special().predicate_element_bytes || vector_bytes % info.special().predicate_element_bytes)
        common::Logger::get("tracer.aarch64").fatal("invalid predicate/vector-length metadata");
    const auto predicate = read_bytes(cpu, cpu.predicates.at(info.special().predicate_register));
    unsigned mask = 0;
    if (!info.special().predicate_structure) {
        size_t successful = 0;
        for (unsigned transfer = 0; transfer < info.special().predicated_memory_count; ++transfer) {
            if (!predicate_bit(predicate, transfer * info.special().predicate_element_bytes)) continue;
            if (info.special().first_fault_gather && successful == cpu.dynamic.memory.size()) break;
            mask |= 1u << transfer;
            ++successful;
        }
    }
    else {
        const unsigned elements = vector_bytes / info.special().predicate_element_bytes;
        for (unsigned transfer = 0; transfer < info.special().predicated_memory_count; ++transfer)
            for (unsigned lane = 0; lane < elements; ++lane)
                if (predicate_bit(predicate,
                                  ((transfer * elements + lane) / info.special().predicated_memory_count) * info.special().predicate_element_bytes)) {
                    mask |= 1u << transfer;
                    break;
                }
    }
    return mask;
}

// Complete address metadata and predicates before retirement, then arrange actual transactions into this instruction's logical accesses.
void prepare_instruction(unsigned index, CPUState & cpu) {
    metadata_access(index, cpu);
    normalize_vector(cpu);
    const auto & info = cpu.dynamic.info->static_info;
    cpu.dynamic.memory_mask = info.special().mask_selector ? memory_mask(cpu) : 0;
    const auto path = cpu.dynamic.info->selector(cpu.dynamic);
    if (!info.special().vector_layout.enabled) normalize_contiguous(cpu.dynamic.memory, info.paths.at(path).memory_count, info.contiguous_chunk);
}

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
        access.type = Atomic ? decoder::aarch64::MEMORY_ATOMIC : store ? decoder::aarch64::MEMORY_WRITE : decoder::aarch64::MEMORY_READ;
    }
    auto & access = accesses.back();
    const auto value = qemu_plugin_mem_get_value(meminfo);
    uint64_t low = 0, high = 0;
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
    case QEMU_PLUGIN_MEM_VALUE_U128:
        size = 16;
        low = value.data.u128.low;
        high = value.data.u128.high;
        break;
    default:
        state->logger.fatal("unsupported transaction value width");
    }
    assert(size == (1u << qemu_plugin_mem_size_shift(meminfo)));
    assert(access.va == va && access.pa == qemu_plugin_hwaddr_phys_addr(address));
    assert(!access.size || access.size == size);
    access.size = size;
    if ((va & 4'095) + size > 4'096) {
        const uint64_t next_va = (va | 4'095) + 1;
        const auto * next = qemu_plugin_get_hwaddr(meminfo, next_va);
        if (!next) state->logger.fatal("cross-page memory callback lacks second translation");
        access.next_page_pa = qemu_plugin_hwaddr_phys_addr(next);
        access.next_page_size = page_attributes(qemu_plugin_hwaddr_page_shift(next), qemu_plugin_hwaddr_is_global(next));
        access.next_page_walk = core.page_walks.memory(next);
    }
    auto * destination = Atomic && store ? access.written_value : access.value;
    for (unsigned i = 0; i < size; ++i) destination[i] = i < 8 ? low >> (i * 8) : high >> ((i - 8) * 8);
    if (Atomic && store) access.written_value_valid = true;
    else access.value_valid = true;
}

template void vcpu_memory<false, false>(unsigned, qemu_plugin_meminfo_t, uint64_t, void *);
template void vcpu_memory<true, false>(unsigned, qemu_plugin_meminfo_t, uint64_t, void *);
template void vcpu_memory<false, true>(unsigned, qemu_plugin_meminfo_t, uint64_t, void *);

} // namespace tracer::aarch64
