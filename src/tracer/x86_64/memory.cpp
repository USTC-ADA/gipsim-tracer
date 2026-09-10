/* x86 transaction capture, address-only operations, and logical access normalization. */
#include "tracer/x86_64/memory.hpp"
#include "tracer/x86_64/registers.hpp"
#include "tracer/x86_64/session.hpp"
#include <algorithm>
#include <cassert>
#include <cstring>

namespace tracer::x86_64 {

// Data accesses require callback-captured values, and AMOs also require write values; address-only metadata needs no data values.
static void require_memory_values(const decoder::x86_64::InstrDynamicInfo * pending) {
    for (size_t index = 0; index < pending->memory.size(); ++index) {
        const decoder::x86_64::MemoryAccess * memory = &pending->memory[index];
        if (!memory->metadata_only && !memory->value_valid) { state->logger.fatal("retired memory access has no transaction value"); }
        if (memory->type == decoder::x86_64::MEMORY_ATOMIC && !memory->written_value_valid) {
            state->logger.fatal("retired atomic access has no written value");
        }
    }
}

/* IRET's program data operand is a stack frame with up to five slots: RIP, CS, RFLAGS, RSP, and SS.
 * QEMU helpers also report descriptor reads; gem5 treats these as internal segment-space accesses, so retain only the stack window. */
void normalize_x86_iret_memory(decoder::x86_64::InstrDynamicInfo * pending) {
    unsigned element_size = pending->info->static_info.special().iret_width;
    if (!element_size || pending->memory.empty()) { return; }

    uint64_t stack_base = pending->memory[0].va;
    std::erase_if(pending->memory, [=](const auto & access) {
        return access.type != decoder::x86_64::MEMORY_READ || access.va < stack_base || access.va - stack_base >= static_cast<uint64_t>(element_size) * 5;
    });
}

/* INS performs a dummy write to check for page faults before reading the port, then writes the actual value.
 * When merging same-address callbacks for this transfer, retain the final transaction value and emit IR read-then-write order;
 * do not treat the dummy write as an architectural access or limit merging to adjacent callbacks. */
static void normalize_x86_io_string_callbacks(decoder::x86_64::InstrDynamicInfo * pending) {
    if (!pending->info->static_info.special().io_string || pending->memory.size() < 2) { return; }
    size_t written = 0;
    for (const auto & access : pending->memory) {
        const auto prefix = std::span(pending->memory).first(written);
        const auto previous = std::ranges::find_if(prefix, [&](const auto & previous) {
            return access.va == previous.va && access.pa == previous.pa && access.size == previous.size && access.type == previous.type;
        });
        if (previous != prefix.end()) *previous = access;
        else pending->memory[written++] = access;
    }
    pending->memory.resize(written);
    if (written == 2 && pending->memory[0].type == decoder::x86_64::MEMORY_WRITE && pending->memory[1].type == decoder::x86_64::MEMORY_READ)
        std::swap(pending->memory[0], pending->memory[1]);
}

/* Single-read/single-write paths use the first read and last write as operands; both must have the same address and width.
 * Intermediate helper callbacks do not create additional explicit accesses on this path. */
static void normalize_x86_rmw_callbacks(decoder::x86_64::InstrDynamicInfo * pending, const decoder::x86_64::PathInfo & path) {
    if (pending->memory.size() < 3 || !path.read_modify_write) { return; }

    const decoder::x86_64::MemoryAccess * load = nullptr;
    const decoder::x86_64::MemoryAccess * store = nullptr;
    for (size_t index = 0; index < pending->memory.size(); ++index) {
        const auto & access = pending->memory[index];
        if (access.type == decoder::x86_64::MEMORY_READ && !load) load = &access;
        else if (access.type == decoder::x86_64::MEMORY_WRITE) store = &access;
        else if (access.type != decoder::x86_64::MEMORY_READ) return;
    }
    if (!load || !store || load->va != store->va || load->pa != store->pa || load->size != store->size) { return; }
    decoder::x86_64::MemoryAccess normalized_load = *load;
    decoder::x86_64::MemoryAccess normalized_store = *store;
    pending->memory.clear();
    pending->memory.push_back(normalized_load);
    pending->memory.push_back(normalized_store);
}

/* Sort floating-point fragments by read/write direction and increasing VA, then interleave them in the path's declared direction order.
 * Handle only purely floating-point memory layouts whose access count matches the path. */
static void normalize_x86_split_float_operand(decoder::x86_64::InstrDynamicInfo * pending, const decoder::x86_64::PathInfo & path) {
    if (!path.float_memory || path.memory_types.size() != pending->memory.size()) return;

    std::vector<decoder::x86_64::MemoryAccess> reads;
    std::vector<decoder::x86_64::MemoryAccess> writes;
    for (size_t index = 0; index < pending->memory.size(); ++index) {
        const auto access = pending->memory[index];
        if (access.type == decoder::x86_64::MEMORY_READ) reads.push_back(access);
        else if (access.type == decoder::x86_64::MEMORY_WRITE) writes.push_back(access);
        else return;
    }
    std::ranges::stable_sort(reads, {}, &decoder::x86_64::MemoryAccess::va);
    std::ranges::stable_sort(writes, {}, &decoder::x86_64::MemoryAccess::va);
    size_t read = 0;
    size_t write = 0;
    pending->memory.clear();
    for (const auto type : path.memory_types) {
        if (type == decoder::x86_64::MEMORY_READ) {
            if (read >= reads.size()) state->logger.fatal("split float operand is missing a load");
            auto access = reads[read++];
            pending->memory.push_back(access);
        }
        else if (type == decoder::x86_64::MEMORY_WRITE) {
            if (write >= writes.size()) state->logger.fatal("split float operand is missing a store");
            auto access = writes[write++];
            pending->memory.push_back(access);
        }
    }
}

/* Project transaction fragments with the same direction onto the uop width/offset layout.
 * Explicit offsets use the minimum VA as their base; without an offset table, actual fragments must be contiguous and match the total width.
 * Copy valid bytes from fragments into each output access and use the actual same-page translation to determine its starting PA. */
static void normalize_memory_layout(decoder::x86_64::InstrDynamicInfo * pending, const std::vector<int32_t> & offsets, const std::vector<uint8_t> & widths) {
    const bool single_nonzero_offset = offsets.size() == 1 && offsets[0] != 0;
    if (widths.empty() || pending->memory.empty() || (pending->memory.size() == widths.size() && !single_nonzero_offset)
        || std::ranges::any_of(widths, [](unsigned width) { return width == 0 || width > 64; })) {
        return;
    }

    // Mixed read/write and atomic records use their respective normalization flows.
    const decoder::x86_64::MemoryType type = pending->memory.front().type;
    if (type == decoder::x86_64::MEMORY_ATOMIC || std::ranges::any_of(pending->memory, [type](const auto & access) { return access.type != type; })) return;
    auto fragments = pending->memory;
    std::ranges::sort(fragments, {}, &decoder::x86_64::MemoryAccess::va);
    const uint64_t base_va = fragments.front().va;
    if (offsets.empty()) {
        // Implicit layouts require ranges without gaps or overlaps that cover the full uop width.
        size_t total = 0;
        for (unsigned width : widths) total += width;
        if (fragments.back().va + fragments.back().size - base_va != total) return;
        for (size_t i = 1; i < fragments.size(); ++i) {
            if (fragments[i - 1].va + fragments[i - 1].size != fragments[i].va) return;
        }
    }
    assert(offsets.empty() || offsets.size() == widths.size());

    // Resolve only from mappings captured by the completed memory callbacks.
    const auto physical_address = [&](uint64_t va) -> uint64_t {
        for (const auto & fragment : fragments) {
            if ((fragment.va >> 12) == (va >> 12)) return fragment.pa + va - fragment.va;
            if ((fragment.va & 4'095) + fragment.size > 4'096 && (fragment.va >> 12) + 1 == (va >> 12)) { return fragment.next_page_pa + (va & 4'095); }
        }
        state->logger.fatal("native memory-uop address has no actual page translation");
    };

    pending->memory.clear();
    // Construct explicit accesses according to the declared layout; implicit offsets accumulate by width.
    size_t contiguous_offset = 0;
    for (size_t index = 0; index < widths.size(); ++index) {
        assert(offsets.empty() || offsets[index] >= 0);
        decoder::x86_64::MemoryAccess split{};
        split.va = base_va + (offsets.empty() ? contiguous_offset : static_cast<size_t>(offsets[index]));
        split.size = widths[index];
        split.pa = physical_address(split.va);
        if ((split.va & 4'095) + split.size > 4'096) split.next_page_pa = physical_address((split.va & ~uint64_t{ 4'095 }) + 4'096);
        contiguous_offset += split.size;
        split.type = type;
        // Preserve valid byte ranges in sparse data; bytes not accessed must not participate in dependency matching.
        split.byte_enable_valid = true;
        for (const auto & fragment : fragments) {
            const uint64_t begin = std::max(fragment.va, split.va);
            const uint64_t end = std::min(fragment.va + fragment.size, split.va + split.size);
            for (uint64_t byte = begin; byte < end; ++byte) {
                const size_t source = byte - fragment.va;
                const size_t destination = byte - split.va;
                if (fragment.byte_enable_valid && !(fragment.byte_enable & (uint64_t{ 1 } << source))) continue;
                if (fragment.value_valid) {
                    split.value[destination] = fragment.value[source];
                    split.value_valid = true;
                    split.byte_enable |= uint64_t{ 1 } << destination;
                }
                if (fragment.written_value_valid) {
                    split.written_value[destination] = fragment.written_value[source];
                    split.written_value_valid = true;
                }
            }
        }
        split.metadata_only = !split.value_valid;
        pending->memory.push_back(split);
    }
}

static void synthesize_metadata_access(unsigned cpu_index, CPUState * cpu, decoder::x86_64::InstrDynamicInfo * pending) {
    const auto & address = pending->info->static_info.special().metadata_address;
    if (!address.enabled || !pending->memory.empty()) return;
    uint64_t vaddr = address.displacement;
    if (address.rip_relative) vaddr += pending->pc + pending->info->static_info.size;
    if (address.base_register >= 0) vaddr += read_register(cpu, cpu->gpr_registers[address.base_register]);
    if (address.index_register >= 0) vaddr += read_register(cpu, cpu->gpr_registers[address.index_register]) << address.scale;
    if (address.address32) vaddr = static_cast<uint32_t>(vaddr);
    uint64_t paddr = 0;
    if (!qemu_plugin_vcpu_translate_vaddr(cpu_index, vaddr, &paddr)) {
        if (address.suppress_fault) return;
        state->logger.fatal("cannot translate retired x86 cache-line address");
    }
    decoder::x86_64::MemoryAccess access{};
    access.va = vaddr;
    access.pa = paddr;
    access.size = 1;
    access.type = decoder::x86_64::MEMORY_READ;
    access.metadata_only = true;
    pending->memory.push_back(access);
}

/* Record MASKMOV addresses using gem5's full-width read/merge/write decomposition; QEMU reports masked byte accesses.
 * Use RDI as the base with one position per 8 bytes, emitting all read positions followed by all write positions. */
static void synthesize_maskmov_accesses(unsigned int cpu_index, CPUState * cpu, decoder::x86_64::InstrDynamicInfo * pending) {
    const unsigned bytes = pending->info->static_info.special().maskmov_width;
    if (!bytes) return;

    pending->memory.clear();
    const uint64_t base = read_register(cpu, cpu->gpr_registers[7]);
    for (decoder::x86_64::MemoryType type : { decoder::x86_64::MEMORY_READ, decoder::x86_64::MEMORY_WRITE }) {
        for (unsigned offset = 0; offset < bytes; offset += 8) {
            decoder::x86_64::MemoryAccess access{};
            access.va = base + offset;
            if (!qemu_plugin_vcpu_translate_vaddr(cpu_index, access.va, &access.pa)) { state->logger.fatal("cannot translate x86 MASKMOV address"); }
            access.size = 1;
            access.type = type;
            access.metadata_only = true;
            pending->memory.push_back(access);
        }
    }
}

// MWAIT's load uop targets the most recent successful MONITOR address, represented by one address-metadata record.
static void synthesize_mwait_access(unsigned int cpu_index, CPUState * cpu, decoder::x86_64::InstrDynamicInfo * pending) {
    if (!pending->info->static_info.special().mwait || pending->memory.size()) return;
    if (!cpu->x86_monitor_valid) state->logger.fatal("retired x86 MWAIT has no preceding MONITOR address");

    decoder::x86_64::MemoryAccess access{};
    access.va = cpu->x86_monitor_vaddr;
    if (!qemu_plugin_vcpu_translate_vaddr(cpu_index, access.va, &access.pa)) state->logger.fatal("cannot translate retired x86 MWAIT monitor address");
    access.size = 1;
    access.type = decoder::x86_64::MEMORY_READ;
    access.metadata_only = true;
    pending->memory.push_back(access);
}

// Collect address-only metadata before selecting a path, then normalize actual accesses to that path's layout.
unsigned prepare_memory(unsigned cpu_index, CPUState * cpu, decoder::x86_64::InstrDynamicInfo * pending) {
    synthesize_metadata_access(cpu_index, cpu, pending);
    synthesize_maskmov_accesses(cpu_index, cpu, pending);
    synthesize_mwait_access(cpu_index, cpu, pending);
    normalize_x86_io_string_callbacks(pending);
    require_memory_values(pending);
    const auto * info = pending->info;
    const ptrdiff_t selected = info->selector(*pending);
    assert(selected >= 0 && static_cast<size_t>(selected) < info->static_info.paths.size());
    const auto & path = info->static_info.paths[selected];
    // Address-only observations must not create operands absent from the final uop path.
    if (path.memory_types.empty()) pending->memory.clear();
    normalize_x86_rmw_callbacks(pending, path);
    normalize_memory_layout(pending, path.memory_offsets, path.memory_widths);
    normalize_x86_split_float_operand(pending, path);
    return static_cast<unsigned>(selected);
}

// Copy little-endian bytes by transaction value type and return the width; the caller provides a buffer holding at least 128 bits.
static unsigned copy_transaction_value(qemu_plugin_mem_value value, uint8_t * bytes) {
    uint64_t low = 0;
    uint64_t high = 0;
    unsigned value_size = 0;

    switch (value.type) {
    case QEMU_PLUGIN_MEM_VALUE_U8:
        low = value.data.u8;
        value_size = 1;
        break;
    case QEMU_PLUGIN_MEM_VALUE_U16:
        low = value.data.u16;
        value_size = 2;
        break;
    case QEMU_PLUGIN_MEM_VALUE_U32:
        low = value.data.u32;
        value_size = 4;
        break;
    case QEMU_PLUGIN_MEM_VALUE_U64:
        low = value.data.u64;
        value_size = 8;
        break;
    case QEMU_PLUGIN_MEM_VALUE_U128:
        low = value.data.u128.low;
        high = value.data.u128.high;
        value_size = 16;
        break;
    default:
        state->logger.fatal("unsupported QEMU transaction value type");
    }
    for (size_t index = 0; index < std::min(static_cast<size_t>(value_size), sizeof(low)); ++index) { bytes[index] = low >> (index * 8); }
    for (size_t index = sizeof(low); index < value_size; ++index) { bytes[index] = high >> ((index - sizeof(low)) * 8); }
    return value_size;
}

/* Memory callbacks within ROI append to the execution created by the start callback, immediately copying values from QEMU's temporary slots.
 * Append ordinary accesses in callback order; atomic read/write halves populate the same explicit access record.
 * Transaction type determines value width, and the first atomic callback determines the address; Debug assertions check auxiliary consistency. */
template <bool Atomic> void vcpu_memory(unsigned int cpu_index, qemu_plugin_meminfo_t meminfo, uint64_t vaddr, void *) {
    if (!state->active.load()) return;
    auto * cpu = &get_cpu(cpu_index);
    std::lock_guard<std::mutex> guard(cpu->mutex);
    auto * pending = cpu->pending();
    if (!state->active.load() || !pending) { return; }
    const auto physical_address = [=](uint64_t address) {
        const auto * hwaddr = qemu_plugin_get_hwaddr(meminfo, address);
        if (!hwaddr) state->logger.fatal("full-system memory callback has no physical address");
        return qemu_plugin_hwaddr_phys_addr(hwaddr);
    };
    const bool is_store = qemu_plugin_mem_is_store(meminfo);
    {
        const auto capture_page = [&](uint64_t address) {
            const auto * hwaddr = qemu_plugin_get_hwaddr(meminfo, address);
            if (!hwaddr) state->logger.fatal("cannot query actual memory page");
            cpu->pending_page_accesses.push_back({ address,
                                                   qemu_plugin_hwaddr_phys_addr(hwaddr),
                                                   qemu_plugin_hwaddr_page_shift(hwaddr),
                                                   is_store ? 2u : 1u,
                                                   qemu_plugin_hwaddr_is_global(hwaddr),
                                                   cpu->page_walks.memory(hwaddr) });
        };
        capture_page(vaddr);
        if ((vaddr & 4'095) + (1u << qemu_plugin_mem_size_shift(meminfo)) > 4'096) capture_page((vaddr & ~uint64_t{ 4'095 }) + 4'096);
    }
    auto & accesses = pending->memory;
    if constexpr (Atomic) {
        // The first callback establishes access identity; later callbacks complete read or write values.
        const bool first = accesses.empty();
        if (first) {
            auto & atomic = accesses.emplace_back();
            atomic.va = vaddr;
            atomic.pa = physical_address(vaddr);
            atomic.type = decoder::x86_64::MEMORY_ATOMIC;
        }
        auto & completed = accesses.front();
        assert(first || (completed.va == vaddr && completed.pa == physical_address(vaddr)));
        const unsigned size = copy_transaction_value(qemu_plugin_mem_get_value(meminfo), is_store ? completed.written_value : completed.value);
        if (first) {
            completed.size = size;
            if ((vaddr & 4'095) + size > 4'096) completed.next_page_pa = physical_address((vaddr & ~uint64_t{ 4'095 }) + 4'096);
        }
        else assert(completed.size == size);
        assert(size == (1u << qemu_plugin_mem_size_shift(meminfo)));
        if (is_store) { completed.written_value_valid = true; }
        else { completed.value_valid = true; }
    }
    else {
        // Each ordinary transaction occupies one record; retirement arranges the logical access layout by path.
        auto & memory = accesses.emplace_back();
        memory.va = vaddr;
        memory.pa = physical_address(vaddr);
        memory.type = is_store ? decoder::x86_64::MEMORY_WRITE : decoder::x86_64::MEMORY_READ;
        memory.size = copy_transaction_value(qemu_plugin_mem_get_value(meminfo), memory.value);
        // Copy both mappings inside the callback; QEMU reuses the returned address handle.
        if ((vaddr & 4'095) + memory.size > 4'096) memory.next_page_pa = physical_address((vaddr & ~uint64_t{ 4'095 }) + 4'096);
        assert(memory.size == (1u << qemu_plugin_mem_size_shift(meminfo)));
        memory.value_valid = true;
    }
}

template void vcpu_memory<false>(unsigned, qemu_plugin_meminfo_t, uint64_t, void *);
template void vcpu_memory<true>(unsigned, qemu_plugin_meminfo_t, uint64_t, void *);

} // namespace tracer::x86_64
