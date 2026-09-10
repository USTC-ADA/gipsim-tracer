#ifndef DECODER_X86_64_DECODER_HPP
#define DECODER_X86_64_DECODER_HPP

#include "common/log.hpp"
#include "trace/instr.hpp"
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

/* Static decoding and dynamic path selection for x86 traces.
 * Decoder resolves encodings into candidate IR chains, operand bindings, and callback capture plans; selector uses
 * the execution snapshot supplied by tracer to return a path index. Decoder interprets encodings; selector only reads semantic data.
 * The decode result owns semantics and path layouts; tracer owns location bindings. Shared IR chains are deduplicated by content.
 */
namespace decoder::x86_64 {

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
    // Physical base of the next 4 KiB page, valid only when this access crosses a page.
    uint64_t next_page_pa;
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

// Access the initialized registry only during decoding/path selection; do not bind a logger when the shared library loads.
inline auto & logger() { return common::Logger::get("decoder.x86_64"); }

// ROI pseudo-instructions and dynamic semantics requiring specialized capture or evaluation.
enum class Marker { None, WorkBegin, WorkEnd };
enum class XStateOperation { None, Save, SaveOptimized, Restore };
enum X86DynamicKind {
    X86_DYNAMIC_NONE,
    X86_DYNAMIC_CMPXCHG8B,
    X86_DYNAMIC_CMPXCHG8B_LOCKED,
    X86_DYNAMIC_CMPXCHG16B,
    X86_DYNAMIC_CMPXCHG16B_LOCKED,
    X86_DYNAMIC_JMP_FAR,
    X86_DYNAMIC_LLDT_REG,
    X86_DYNAMIC_LLDT_MEM,
    X86_DYNAMIC_MOV_SEG_REG,
    X86_DYNAMIC_MOV_SEG_MEM,
    X86_DYNAMIC_RET_FAR,
};

// IR location and logical memory access plan for a candidate path; access layouts are independent of shared IR content identity.
struct PathInfo {
    // Add to DecodeResult::instr_idx to obtain this path's IR index; negative offsets are allowed.
    ptrdiff_t instr_offset = 0;

    // Direction order of memory uops and applicable RMW/floating-point layout normalization.
    std::vector<MemoryType> memory_types;
    bool read_modify_write = false;
    bool float_memory = false;
    // Each uop stores 0 or the actual transaction source index + 1; read-only address checks reuse captured mappings without fabricating values.
    std::span<const uint8_t> address_check_sources{};

    // Offsets from the operand base and byte widths of explicit accesses; an empty offset list denotes contiguous accesses by width.
    std::vector<int32_t> memory_offsets;
    std::vector<uint8_t> memory_widths;
};

struct DecodeResult;

// Address expressions for cache maintenance and prefetching; tracer substitutes dynamic register values at retirement.
struct MetaAddress {
    // Whether the operation is address-only and whether translation faults may be suppressed.
    bool enabled = false;
    bool suppress_fault = false;

    // address32 truncates the effective address to 32 bits; rip_relative uses the VA immediately after this instruction as its base.
    bool address32 = false;
    bool rip_relative = false;

    // A base/index register of -1 omits that term; scale is the index's left shift, and displacement is signed.
    int base_register = -1;
    int index_register = -1;
    unsigned scale = 0;

    int64_t displacement = 0;
};

/* Selector inputs for one execution: bind the static result at start, then collect dynamic evidence in memory and retirement callbacks.
 * info borrows a stable session-owned result; this core owns the remaining fields until retirement or cancellation. */
struct InstrDynamicInfo {
    // Execution identity; info borrows the read-only translation result, and pc is the actual execution VA.
    const DecodeResult * info = nullptr;
    uint64_t pc = 0;
    uint64_t ppc = 0;

    // Value snapshots from memory callbacks and address metadata added at retirement, consumed after normalization to the selected path.
    std::vector<MemoryAccess> memory;

    // Low-half comparison input for CMPXCHG; MONITOR also saves RAX before writeback.
    uint64_t pre_rax = 0;

    // XSAVE/XRSTOR: requested components already intersected with observed XCR0.
    uint64_t xstate_mask = 0;

    // IRET: privilege/mode before return, combined with this execution's stack reads to select the normal return path.
    uint64_t pre_cs = 0;
    uint64_t pre_efer = 0;

    // BSF/BSR: save register sources before writeback; memory sources use the access values above.
    uint64_t bit_scan_input = 0;

    // Post-execution selector for register LLDT and segment operations, used to distinguish null selectors and LDT/GDT.
    uint64_t post_selector = 0;

    // REP: whether the retired PC stays in place, the count remains nonzero, and this is the first iteration.
    bool repeat_at_same_pc = false;
    bool repeat_has_remaining = false;
    bool repeat_first = false;
};

// Read-only semantics and capture plan for special instructions; ordinary instructions do not allocate this object.
struct SpecialInfo {
    // ---- String instructions ----
    // repeat_string commits each iteration; repeat_cmps selects output address order; io_string identifies string port-I/O callbacks.
    bool repeat_string = false;
    bool repeat_cmps = false;
    bool io_string = false;

    // ---- Static source operands for BSF/BSR ----
    bool bit_scan = false;
    bool bit_scan_register_source = false;
    unsigned bit_scan_width = 0;
    unsigned bit_scan_register = 0;

    // ---- Segment operations, compare-and-exchange, and IRET ----
    X86DynamicKind x86_dynamic = X86_DYNAMIC_NONE;
    unsigned iret_width = 0;

    // Extended-state instructions need a pre-execution mask. XCR0 observations
    // also run outside the ROI, without emitting instruction records.
    XStateOperation xstate = XStateOperation::None;
    bool observes_xcr0 = false;

    // Register index for the post-execution selector; -1 requires no capture, and is_segment distinguishes segment registers from GPRs.
    int selector_register = -1;
    bool selector_register_is_segment = false;

    // ---- Address-only operations without ordinary data callbacks ----
    bool monitor = false;
    bool mwait = false;
    unsigned maskmov_width = 0;
    MetaAddress metadata_address;
    uint8_t bytes[15]{};

    bool needed() const noexcept {
        return repeat_string || io_string || bit_scan || iret_width || x86_dynamic != X86_DYNAMIC_NONE || xstate != XStateOperation::None || observes_xcr0
               || selector_register >= 0 || monitor || mwait || maskmov_width || metadata_address.enabled;
    }
};

struct InstrStaticInfo {
    size_t size = 0;

    // ---- Path layout ----
    std::vector<PathInfo> paths;

    // ---- Callback registration plan and ROI markers ----
    // memory/branch determine address stream requirements, *_reads_regs determine capture permissions, and simple selects direct retirement.
    bool memory = false;
    bool branch = false;
    BranchKind branch_kind = BranchKind::CONDITIONAL_BRANCH;
    bool start_reads_regs = false;
    bool retire_reads_regs = false;
    bool simple = false;
    Marker marker = Marker::None;

    // ---- Memory access and synchronization semantics ----
    bool acquire = false;
    bool release = false;
    bool atomic_memory = false;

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

/* Each decode call returns a separate caller-owned object, read-only during execution.
 * A null selector denotes an unsupported encoding; otherwise it returns an index into static_info.paths.
 * instr_idx is path 0's IR index; the actual index is instr_idx + paths[selector(...)].instr_offset. */
struct DecodeResult {
    ptrdiff_t instr_idx = 0;
    ptrdiff_t (*selector)(const InstrDynamicInfo &) = nullptr;
    InstrStaticInfo static_info;
};

// ============================================================================
// Static decoding interface: implementation and encoding tables reside in src/x86_64/decoder.cpp.
// ============================================================================

class Decoder {
public:
    /* Return a separate caller-owned decode result; a null selector denotes an unsupported encoding. */
    static DecodeResult * decode(std::span<const std::byte> insn_data);
};

} // namespace decoder::x86_64

#endif // DECODER_X86_64_DECODER_HPP
