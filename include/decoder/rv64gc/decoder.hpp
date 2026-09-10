#ifndef DECODER_RV64GC_DECODER_HPP
#define DECODER_RV64GC_DECODER_HPP

#include "trace/instr.hpp"
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace decoder::rv64gc {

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
    uint8_t page_size = 0;
    uint8_t next_page_size = 0;
    uint64_t next_page_pa = 0;
    uint32_t page_walk = 0, next_page_walk = 0;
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
};

enum class Marker { None, WorkBegin, WorkEnd };

// Each candidate path directly references shared IR; SC selects its path from a successful explicit write.
struct PathInfo {
    ptrdiff_t instr_offset = 0;
    size_t memory_count = 0;
};

struct DecodeResult;

// RV64GC path selection needs only this execution's explicit accesses, without register snapshots or cross-instruction state.
struct InstrDynamicInfo {
    const DecodeResult * info = nullptr;
    uint64_t pc = 0, ppc = 0;
    std::vector<MemoryAccess> memory;
};

struct InstrStaticInfo {
    size_t size = 0;

    // Decoding determines candidate paths and callback types; aq/rl are represented in paths and ordering attributes.
    std::vector<PathInfo> paths;
    Marker marker = Marker::None;
    bool memory = false;
    bool branch = false;
    BranchKind branch_kind = BranchKind::CONDITIONAL_BRANCH;
    bool acquire = false;
    bool release = false;
    bool atomic_memory = false;
    bool store_conditional = false;
};

// Uses the same three-member contract as the other ISAs; each decode call returns a separately allocated object.
struct DecodeResult {
    ptrdiff_t instr_idx = 0;
    ptrdiff_t (*selector)(const InstrDynamicInfo &) = nullptr;
    InstrStaticInfo static_info;
};

class Decoder {
public:
    static DecodeResult * decode(std::span<const std::byte> insn_data);
};

} // namespace decoder::rv64gc

#endif // DECODER_RV64GC_DECODER_HPP
