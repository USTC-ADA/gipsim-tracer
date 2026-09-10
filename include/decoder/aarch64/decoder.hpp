#ifndef DECODER_AARCH64_DECODER_HPP
#define DECODER_AARCH64_DECODER_HPP

#include "trace/instr.hpp"
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

namespace decoder::aarch64 {

using BranchKind = trace::Instr::BranchKind;

enum MemoryType {
    MEMORY_READ,
    MEMORY_WRITE,
    MEMORY_ATOMIC,
};

/* Memory access for one execution: an actual transaction during capture, an explicit uop access after normalization.
 * VA locates, orders, and splits operands; PA enters the output address stream; values select paths and match cross-core dependencies.
 * Address-only uops are marked metadata_only and carry no data values.
 */
struct MemoryAccess {
    // Identity and direction of the explicit access.
    uint64_t va;
    uint64_t pa;
    unsigned size;
    MemoryType type;

    // Transaction value; atomic accesses store the old value read here.
    uint8_t value[64];
    bool value_valid;

    // The atomic write value matches releases; it is stored separately from the read value used to match acquires.
    uint8_t written_value[64];
    bool written_value_valid;

    // Cache maintenance and similar operations carry address metadata without data values.
    bool metadata_only;

    // Bit i marks byte i of the value buffer as valid; the entire range is valid when byte_enable_valid is false.
    bool byte_enable_valid;
    uint64_t byte_enable;
    // Actual hardware translation granularity and the second page's independent translation when crossing a 4 KiB boundary.
    uint8_t page_size = 0, next_page_size = 0;
    uint64_t next_page_pa = 0;
    uint32_t page_walk = 0, next_page_walk = 0;
};

enum class Marker { None, WorkBegin, WorkEnd };

struct PathInfo {
    // An instr_idx + instr_offset of -1 denotes an empty chain and consumes no IrBuilder index.
    ptrdiff_t instr_offset = 0;
    size_t memory_count = 0;
    unsigned memory_mask = 0;
};

// Address metadata capture plan; Decoder performs all encoding interpretation.
struct MetaAddress {
    enum class Kind { None, Cache, Zero, Prefetch };
    Kind kind = Kind::None;
    int base = -1;
    int index = -1;
    bool pc_relative = false;
    bool index32 = false;
    bool index_signed = false;
    unsigned shift = 0;
    int64_t displacement = 0;
};

// SVE/SME logical window layout; runtime Pg and actual transactions jointly determine valid bytes.
struct VectorLayout {
    bool enabled = false;
    bool predicated = true;
    bool predicate_register_access = false;
    unsigned element_shift = 0;
    unsigned memory_shift = 0;
    unsigned transfers = 1;
    unsigned fixed_stride = 0;
    unsigned predicate_register = 0;
};

struct DecodeResult;

// AArch64 dynamic inputs hold execution addresses, explicit accesses, and captured predicate masks.
struct InstrDynamicInfo {
    const DecodeResult * info = nullptr;
    uint64_t pc = 0, ppc = 0;
    std::vector<MemoryAccess> memory;
    unsigned memory_mask = 0;
};

struct SpecialInfo {
    MetaAddress metadata_address;
    VectorLayout vector_layout;

    // Predicate description for gather/structure path selection; first-fault retains only the successful element prefix.
    bool mask_selector = false;
    unsigned predicate_register = 0;
    unsigned predicate_element_bytes = 0;
    unsigned predicated_memory_count = 0;
    bool predicate_structure = false;
    bool first_fault_gather = false;
    bool needed() const noexcept { return metadata_address.kind != MetaAddress::Kind::None || vector_layout.enabled || mask_selector || first_fault_gather; }
};

struct InstrStaticInfo {
    size_t size = 0;

    // Path and callback registration plan.
    std::vector<PathInfo> paths;
    Marker marker = Marker::None;
    bool memory = false;
    bool branch = false;
    BranchKind branch_kind = BranchKind::CONDITIONAL_BRANCH;
    bool acquire = false;
    bool release = false;
    bool atomic_memory = false;
    bool store_conditional = false;
    bool retire_reads_regs = false;

    // Separate capture requirements for contiguous accesses, address metadata, and vector windows.
    unsigned contiguous_chunk = 0;
    std::unique_ptr<SpecialInfo> details;

    const SpecialInfo & special() const noexcept {
        static const SpecialInfo empty{};
        return details ? *details : empty;
    }
    SpecialInfo & ensure_special() {
        if (!details) details = std::make_unique<SpecialInfo>();
        return *details;
    }
};

struct DecodeResult {
    // IR index of path 0; an empty path uses -1, while other paths still use relative offsets.
    ptrdiff_t instr_idx = 0;
    ptrdiff_t (*selector)(const InstrDynamicInfo &) = nullptr;
    InstrStaticInfo static_info;
};

class Decoder {
public:
    static DecodeResult * decode(std::span<const std::byte> insn_data);
};

} // namespace decoder::aarch64

#endif // DECODER_AARCH64_DECODER_HPP
