/* x86 static decoding: encoding parsing, rule matching, register binding, and IR construction.
 * Implementation classes and read-only encoding tables are private to this translation unit; only Decoder::decode is exposed.
 */
#include "decoder/x86_64/decoder.hpp"
#include "trace/ir.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstring>
#include <iterator>
#include <memory>
#include <span>
#include <utility>

namespace decoder::x86_64 {

namespace {

namespace detail {

// Snapshot helpers extract stack slots or memory operands in target little-endian format for dynamic selectors.
uint16_t load_u16(const uint8_t * b) { return b[0] | (static_cast<uint16_t>(b[1]) << 8); }

// Derive IRET slot addresses from the first stack access and element width; require a valid read covering the slot.
uint64_t x86_iret_stack_value(const InstrDynamicInfo * pending, unsigned slot) {
    const unsigned element_size = pending->info->static_info.special().iret_width;

    if (!element_size || pending->memory.empty()) { logger().fatal("retired IRET has no stack memory record"); }
    const uint64_t stack_base = pending->memory[0].va;
    const uint64_t address = stack_base + static_cast<uint64_t>(slot) * element_size;
    for (size_t index = 0; index < pending->memory.size(); ++index) {
        const MemoryAccess * access = &pending->memory[index];
        if (access->type != MEMORY_READ || access->va != address || access->size < element_size || !access->value_valid) { continue; }
        uint64_t value = 0;
        for (unsigned byte = 0; byte < element_size; ++byte) { value |= static_cast<uint64_t>(access->value[byte]) << (byte * 8); }
        return value;
    }
    logger().fatal("retired IRET stack frame is incomplete");
}

/* IRET combines three conditions for mode/privilege, return CS, and stack switching, then maps them to normal return paths.
 * Inputs are pre-execution CS/EFER and actual stack reads; output indices follow the declared path order for each width. */
unsigned x86_iret_selector(const InstrDynamicInfo * pending) {
    const uint64_t return_rip = x86_iret_stack_value(pending, 0);
    const uint16_t return_cs = x86_iret_stack_value(pending, 1);
    const uint64_t return_flags = x86_iret_stack_value(pending, 2);
    const unsigned old_cpl = pending->pre_cs & 3;
    const unsigned new_cpl = return_cs & 3;
    unsigned prefix;
    unsigned cs_path;
    unsigned suffix;

    // Mode prefix: use EFER.LMA, returned RFLAGS.VM, and the original CPL to select gem5's return branch.
    if (pending->pre_efer & (1ull << 10)) {
        // Restoring VM in long mode does not enter virtual-8086 mode.
        prefix = 60;
    }
    else if (!(return_flags & (1ull << 18))) { prefix = 60; }
    else if (old_cpl != 0) { prefix = 30; }
    else if (!(pending->pre_efer & (1ull << 10))) {
        // gem5's virtual-mode path does not retire normally and is not a selectable trace path.
        logger().fatal("retired IRET took gem5's non-retiring virtual-mode path");
    }
    else { prefix = 0; }

    // Encode the returned CS's null/LDT/GDT branch into an intermediate path number.
    if ((return_cs & 0xfffc) == 0) { cs_path = 20; /* Null CS selector */ }
    else if (return_cs & 4) { cs_path = 0; /* LDT */ }
    else { cs_path = 10; /* GDT */ }

    const unsigned element_size = pending->info->static_info.special().iret_width;
    const bool long64 = element_size == 8;
    if (!long64 && old_cpl == new_cpl) { suffix = 0; /* Do not pop a new RSP/SS */ }
    else {
        const uint16_t return_ss = x86_iret_stack_value(pending, 4);
        unsigned ss_path;
        if ((return_ss & 0xfffc) == 0) { ss_path = 3; /* Null SS selector */ }
        else if (return_ss & 4) { ss_path = 1; /* LDT */ }
        else { ss_path = 2; /* GDT */ }
        if (long64) {
            /* gem5 uses different check paths for positive and negative canonical RIPs. */
            suffix = (static_cast<int64_t>(return_rip) < 0 ? 3 : 6) + ss_path;
        }
        else { suffix = ss_path; }
    }
    // Map the combined condition number to a normal return path index for the corresponding width.
    const unsigned old_selector = prefix + cs_path + suffix;
    static constexpr uint8_t normal_16[] = {
        60, 61, 62, 70, 71, 72,
    };
    static constexpr uint8_t normal_32[] = {
        60, 61, 62, 70, 71, 72,
    };
    static constexpr uint8_t normal_64[] = {
        64, 65, 66, 67, 68, 69, 74, 75, 76, 77, 78, 79,
    };
    const uint8_t * normal = long64 ? normal_64 : element_size == 2 ? normal_16 : normal_32;
    const size_t count = long64 ? std::size(normal_64) : element_size == 2 ? std::size(normal_16) : std::size(normal_32);
    for (size_t selector = 0; selector < count; ++selector) {
        if (normal[selector] == old_selector) return selector;
    }
    logger().fatal("retired IRET selected a non-normal-return state");
}

// LLDT reads the first operand's low 16 bits; far jumps read the segment selector at the end of the last operand.
uint16_t x86_memory_u16(const InstrDynamicInfo * pending) {
    if (pending->memory.empty()) { logger().fatal("retired x86 dynamic instruction has no operand memory"); }
    const MemoryAccess * memory = &pending->memory.front();
    if (!memory->value_valid || memory->size < 2) { logger().fatal("x86 dynamic selector operand value is unavailable"); }
    return load_u16(memory->value);
}

uint16_t x86_memory_tail_u16(const InstrDynamicInfo * pending) {
    if (pending->memory.empty()) { logger().fatal("retired x86 dynamic instruction has no operand memory"); }
    const MemoryAccess * memory = &pending->memory.back();
    if (!memory->value_valid || memory->size < 2) { logger().fatal("x86 dynamic selector operand value is unavailable"); }
    return load_u16(memory->value + memory->size - 2);
}

// Bit scans select by whether the source is zero; truncate both register and memory sources to the effective operand width.
bool x86_bit_scan_source_zero(const InstrDynamicInfo * pending) {
    uint64_t value = pending->bit_scan_input;
    if (!pending->info->static_info.special().bit_scan_register_source) {
        if (pending->memory.empty()) logger().fatal("retired memory BSF/BSR has no memory record");
        const MemoryAccess * memory = &pending->memory.front();
        if (!memory->value_valid || memory->size > sizeof(value)) logger().fatal("BSF/BSR requires its actual load value");
        for (unsigned index = 0; index < memory->size; ++index) value |= static_cast<uint64_t>(memory->value[index]) << (index * 8);
    }
    if (pending->info->static_info.special().bit_scan_width == 16) value &= 0xffff;
    else if (pending->info->static_info.special().bit_scan_width == 32) value &= 0xffff'ffffu;
    return value == 0;
}

} // namespace detail

/* Basic selectors directly map semantic conditions to static path indices: single path, memory presence, bit scans, and IRET.
 * Segment selectors use null values and the TI bit to distinguish null segments, LDT, and GDT. */
ptrdiff_t select_default(const InstrDynamicInfo &) { return 0; }

ptrdiff_t select_memory_taken(const InstrDynamicInfo & info) { return info.memory.empty() ? 0 : 1; }

ptrdiff_t select_bit_scan(const InstrDynamicInfo & info) { return detail::x86_bit_scan_source_zero(&info) ? 1 : 0; }

ptrdiff_t select_iret(const InstrDynamicInfo & info) { return detail::x86_iret_selector(&info); }

ptrdiff_t select_lldt_register(const InstrDynamicInfo & info) { return (info.post_selector & 0xfffc) == 0 ? 1 : 0; }

ptrdiff_t select_lldt_memory(const InstrDynamicInfo & info) { return (detail::x86_memory_u16(&info) & 0xfffc) == 0 ? 1 : 0; }

ptrdiff_t select_segment(const InstrDynamicInfo & info) {
    if ((info.post_selector & 0xfffc) == 0) return 2;
    return info.post_selector & 4 ? 0 : 1;
}

ptrdiff_t select_far_jump(const InstrDynamicInfo & info) { return detail::x86_memory_tail_u16(&info) & 4 ? 0 : 1; }

// REP path indices are fixed: empty, first-and-final, first-and-continuing, subsequent-and-continuing, subsequent-and-final.
ptrdiff_t select_repeat(const InstrDynamicInfo & info) {
    if (info.memory.empty()) return 0;
    const bool continuing = info.repeat_at_same_pc && info.repeat_has_remaining;
    return continuing ? (info.repeat_first ? 2 : 3) : (info.repeat_first ? 1 : 4);
}

/* CMPXCHG8B/16B paths distinguish short-circuiting: compare the high half only if the low half matches; otherwise stop early.
 * Use pre-execution RAX and the low half actually read; this is distinct from whether the final write succeeds. */
ptrdiff_t select_cmpxchg(const InstrDynamicInfo & dynamic) {
    const auto * pending = &dynamic;
    const auto * info = pending->info;
    if (pending->memory.empty()) { logger().fatal("retired CMPXCHG8B/16B has no memory read"); }
    const MemoryAccess * memory = &pending->memory.front();
    if (!memory->value_valid) { logger().fatal("CMPXCHG8B/16B old memory value is unavailable"); }
    uint64_t low = 0;
    const unsigned width =
        info->static_info.special().x86_dynamic == X86_DYNAMIC_CMPXCHG16B || info->static_info.special().x86_dynamic == X86_DYNAMIC_CMPXCHG16B_LOCKED ? 8 : 4;
    if (memory->size < width) { logger().fatal("CMPXCHG8B/16B memory read is too small"); }
    for (unsigned index = 0; index < width; ++index) { low |= static_cast<uint64_t>(memory->value[index]) << (index * 8); }
    const uint64_t mask = width == 8 ? UINT64_MAX : UINT32_MAX;
    return (pending->pre_rax & mask) == low ? 0 : 1;
}

/* Prefer exact access-count matches; fragmented transactions use the largest nonzero layout not exceeding the actual count.
 * Tracer combines fragments for the selected layout after path selection. */
ptrdiff_t select_memory_count(const InstrDynamicInfo & dynamic) {
    const auto & paths = dynamic.info->static_info.paths;
    const size_t actual = dynamic.memory.size();
    size_t best_count = 0;
    ptrdiff_t selected = -1;
    for (size_t i = 0; i < paths.size(); ++i) {
        const size_t count = paths[i].memory_types.size();
        if (count == actual) return static_cast<ptrdiff_t>(i);
        if (count != 0 && count <= actual && count >= best_count) {
            best_count = count;
            selected = static_cast<ptrdiff_t>(i);
        }
    }
    if (selected < 0) logger().fatal("instruction at 0x{:x} has no matching memory-count path", dynamic.ppc);
    return selected;
}


class DecoderImpl {
public:
    /* Decoding: save encoding -> parse fields -> match rules and static variants -> construct IR -> build the capture plan.
     * The caller owns the returned object; unsupported encodings retain their bytes and length with a null selector. */
    static DecodeResult * decode(std::span<const std::byte> insn_data) {
        auto result = std::make_unique<DecodeResult>();
        result->static_info.size = insn_data.size();
        if (insn_data.empty() || insn_data.size() > 15) logger().fatal("invalid x86 encoding length");

        const auto fields = parse_encoding(insn_data);
        if (populate_paths(fields, *result)) classify(fields, *result);
        else std::memcpy(result->static_info.ensure_special().bytes, insn_data.data(), insn_data.size());
        return result.release();
    }

private:
    /* Register bindings map uop operands from encoding roles to actual architectural registers.
     * Fixed lists implicit registers directly; other roles use lookup tables; 255 denotes no register for that input. */
    enum class RegisterRole : uint8_t { Fixed, ModrmReg, ModrmRm, OpcodeReg, AddressBase, AddressIndex };

    struct RegisterBinding {
        RegisterRole role;
        std::span<const uint8_t> values;
    };

    // Uop templates contain execution classes, architectural register bindings, and relative internal dependency distances to later uops.
    struct UopTemplate {
        uint8_t op_class;
        std::span<const RegisterBinding> srcs;
        std::span<const RegisterBinding> dsts;
        std::span<const uint8_t> successors;
        trace::MicroOp::Flags flags;
        trace::MicroOp::Type type;
        trace::MicroOp::CacheOperation operation;
    };

    enum class Selection { Fixed, Conditional, MemoryCount, Mask };

    struct PathTemplate {
        Selection selection;
        bool branch, atomic;
        std::span<const UopTemplate> uops;

        std::span<const int32_t> memory_offsets;
        std::span<const uint8_t> memory_widths;
        std::span<const uint8_t> address_check_sources;
    };

    // Decision trees select static variants at translation; each set retains all dynamic paths selectable at retirement.
    struct PathSet {
        std::span<const PathTemplate> paths;
        bool acquire;
        bool release;
    };

    struct EncodingRule {
        PathSet default_paths;
    };

    // The opcode map identifies the encoding space; each space has its own opcode decision entry.
    enum class OpcodeMap : uint8_t { Legacy, Escape0F, Escape0F38, Escape0F3A, Invalid };

    /* A field view shared throughout one decode for rule selection, operand binding, and classification.
     * modrm preloads the candidate byte after the opcode; the selected rule determines whether it is interpreted as ModRM. */
    struct EncodingFields {
        std::span<const std::byte> bytes;
        size_t operand_offset = 0;
        OpcodeMap map = OpcodeMap::Invalid;
        uint8_t opcode = 0;
        uint8_t rex = 0;
        uint8_t rep = 0;
        uint8_t modrm = 0;
        bool operand16 = false;
        bool address32 = false;
        bool locked = false;
        bool operands_ready = false;
    };

    // The selected rule and operand role values used for static variant selection and register binding.
    struct EncodingMatch {
        const EncodingRule * rule = nullptr;
        bool rip_relative = false;
        uint8_t operand_width = 0;
        uint8_t immediate = 0;
        std::array<uint8_t, 5> registers{};
    };

    // Consume valid prefixes and opcodes to locate operand bytes; truncated opcodes remain Invalid.
    static EncodingFields parse_encoding(std::span<const std::byte> bytes) {
        EncodingFields fields;
        fields.bytes = bytes;
        size_t cursor = 0;
        while (cursor < bytes.size()) {
            const uint8_t byte = std::to_integer<uint8_t>(bytes[cursor]);
            bool legacy_prefix = true;
            switch (byte) {
            case 0xf0:
                fields.locked = true;
                break;
            case 0xf2:
                fields.rep = 2;
                break;
            case 0xf3:
                fields.rep = 3;
                break;
            case 0x66:
                fields.operand16 = true;
                break;
            case 0x67:
                fields.address32 = true;
                break;
            case 0x26:
            case 0x2e:
            case 0x36:
            case 0x3e:
            case 0x64:
            case 0x65:
                break;
            default:
                legacy_prefix = false;
                break;
            }
            if (legacy_prefix) fields.rex = 0; // A subsequent legacy prefix invalidates the preceding REX.
            else if (byte >= 0x40 && byte <= 0x4f) fields.rex = byte;
            else break;
            ++cursor;
        }
        if (cursor == bytes.size()) return fields;
        fields.map = OpcodeMap::Legacy;
        fields.opcode = std::to_integer<uint8_t>(bytes[cursor++]);
        if (fields.opcode == 0x0f) {
            if (cursor == bytes.size()) {
                fields.map = OpcodeMap::Invalid;
                return fields;
            }
            fields.map = OpcodeMap::Escape0F;
            fields.opcode = std::to_integer<uint8_t>(bytes[cursor++]);
            if (fields.opcode == 0x38 || fields.opcode == 0x3a) {
                fields.map = fields.opcode == 0x38 ? OpcodeMap::Escape0F38 : OpcodeMap::Escape0F3A;
                if (cursor == bytes.size()) {
                    fields.map = OpcodeMap::Invalid;
                    return fields;
                }
                fields.opcode = std::to_integer<uint8_t>(bytes[cursor++]);
            }
        }
        fields.operand_offset = cursor;
        if (cursor < bytes.size()) {
            fields.modrm = std::to_integer<uint8_t>(bytes[cursor]);
            const bool needs_sib = (fields.modrm >> 6) != 3 && (fields.modrm & 7) == 4;
            fields.operands_ready = !needs_sib || cursor + 1 < bytes.size();
        }
        return fields;
    }

    // Decision-tree leaves bind rules and ModRM/SIB/REX roles to form register mapping table inputs.
    static EncodingMatch bind_encoding(const EncodingFields & fields, const EncodingRule & rule, bool has_modrm, bool default64) {
        const int mod = has_modrm ? fields.modrm >> 6 : -1;
        const int reg = has_modrm ? (fields.modrm >> 3) & 7 : -1;
        const int rm = has_modrm ? fields.modrm & 7 : -1;
        const uint8_t rex = fields.rex;
        uint8_t base = 16;
        uint8_t index = 16;
        if (has_modrm && mod != 3) {
            if (rm == 4) {
                const uint8_t sib = std::to_integer<uint8_t>(fields.bytes[fields.operand_offset + 1]);
                if (mod != 0 || (sib & 7) != 5) base = (sib & 7) | ((rex & 1) << 3);
                if (((sib >> 3) & 7) != 4 || (rex & 2)) index = ((sib >> 3) & 7) | ((rex & 2) << 2);
            }
            else if (mod != 0 || rm != 5) base = rm | ((rex & 1) << 3);
        }
        // High bits mark REX presence so binding tables can distinguish high-byte registers from REX byte registers.
        const uint8_t rex_present = rex ? 16 : 0;
        return {
            .rule = &rule,
            .rip_relative = has_modrm && !fields.address32 && mod == 0 && rm == 5,
            .operand_width = static_cast<uint8_t>((rex & 8) ? 64 : (fields.operand16 ? 16 : (default64 ? 64 : 32))),
            .immediate = std::to_integer<uint8_t>(fields.bytes.back()),
            .registers = {
                static_cast<uint8_t>((reg < 0 ? 0 : reg | ((rex & 4) << 1)) | rex_present),
                static_cast<uint8_t>((rm < 0 ? 0 : rm | ((rex & 1) << 3)) | rex_present),
                static_cast<uint8_t>(((fields.opcode & 7) | ((rex & 1) << 3)) | rex_present), base, index,
            },
        };
    }

    static EncodingMatch match_encoding(const EncodingFields & fields) {
        switch (fields.map) {
        case OpcodeMap::Legacy:
            return decode_legacy(fields);
        case OpcodeMap::Escape0F:
            return decode_0f(fields);
        case OpcodeMap::Escape0F38:
            return decode_0f38(fields);
        case OpcodeMap::Escape0F3A:
            return decode_0f3a(fields);
        case OpcodeMap::Invalid:
            return {};
        }
        return {};
    }

    /* Cache maintenance/prefetching may need only address metadata; convert address encodings to static expressions for substitution.
     * Parse SIB, RIP-relative terms, and signed displacements, and record whether prefetch translation faults may be suppressed. */
    static MetaAddress decode_metadata_address(const EncodingFields & fields) {
        if (fields.map != OpcodeMap::Escape0F || !fields.operands_ready || (fields.modrm >> 6) == 3) return {};
        const unsigned operation = (fields.modrm >> 3) & 7;
        const bool cache_line = fields.opcode == 0xae && ((operation == 6 && fields.operand16) || operation == 7);
        const bool prefetch = fields.opcode == 0x0d || (fields.opcode == 0x18 && operation <= 3);
        if (!cache_line && !prefetch) return {};

        MetaAddress address;
        address.suppress_fault = !cache_line;
        address.address32 = fields.address32;
        const unsigned mod = fields.modrm >> 6;
        const unsigned rm = fields.modrm & 7;
        size_t cursor = fields.operand_offset + 1;
        bool has_base = true;
        if (rm == 4) {
            const uint8_t sib = std::to_integer<uint8_t>(fields.bytes[cursor++]);
            const unsigned index = (sib >> 3) & 7;
            const unsigned base = sib & 7;
            if (index != 4 || (fields.rex & 2)) {
                address.index_register = index | ((fields.rex & 2) << 2);
                address.scale = sib >> 6;
            }
            if (mod == 0 && base == 5) has_base = false;
            else address.base_register = base | ((fields.rex & 1) << 3);
        }
        else if (mod == 0 && rm == 5) {
            has_base = false;
            address.rip_relative = !fields.address32;
        }
        else address.base_register = rm | ((fields.rex & 1) << 3);

        const unsigned displacement_bytes = mod == 1 ? 1 : (mod == 2 || (mod == 0 && !has_base)) ? 4 : 0;
        if (cursor + displacement_bytes != fields.bytes.size()) return {};
        if (displacement_bytes) {
            uint64_t value = 0;
            for (unsigned byte = 0; byte < displacement_bytes; ++byte) value |= std::to_integer<uint64_t>(fields.bytes[cursor + byte]) << (8 * byte);
            const uint64_t sign = uint64_t{ 1 } << (8 * displacement_bytes - 1);
            address.displacement = static_cast<int64_t>((value ^ sign) - sign);
        }
        address.enabled = true;
        return address;
    }

    // Identify segment operations, compare-and-exchange, and far control transfers needing specialized selectors from parsed fields.
    static X86DynamicKind dynamic_kind(const EncodingFields & fields) {
        const unsigned reg = (fields.modrm >> 3) & 7;
        const bool register_operand = (fields.modrm >> 6) == 3;
        if (fields.map == OpcodeMap::Legacy) {
            switch (fields.opcode) {
            case 0xca:
            case 0xcb:
                return X86_DYNAMIC_RET_FAR;
            case 0x8e:
                return register_operand ? X86_DYNAMIC_MOV_SEG_REG : X86_DYNAMIC_MOV_SEG_MEM;
            case 0xff:
                return reg == 5 && !register_operand ? X86_DYNAMIC_JMP_FAR : X86_DYNAMIC_NONE;
            default:
                return X86_DYNAMIC_NONE;
            }
        }
        if (fields.map != OpcodeMap::Escape0F) return X86_DYNAMIC_NONE;
        if (fields.opcode == 0x00 && reg == 2) return register_operand ? X86_DYNAMIC_LLDT_REG : X86_DYNAMIC_LLDT_MEM;
        if (fields.opcode == 0xc7 && reg == 1 && !register_operand) {
            if (fields.rex & 8) return fields.locked ? X86_DYNAMIC_CMPXCHG16B_LOCKED : X86_DYNAMIC_CMPXCHG16B;
            return fields.locked ? X86_DYNAMIC_CMPXCHG8B_LOCKED : X86_DYNAMIC_CMPXCHG8B;
        }
        return X86_DYNAMIC_NONE;
    }

    /* Plan supported encodings: identify special semantics -> select the selector/input registers -> determine callback permissions.
     * populate_paths has set general path selection; add instruction classes depending on dynamic state here. */
    static void classify(const EncodingFields & fields, DecodeResult & result) {
        auto & info = result.static_info;
        SpecialInfo special = info.special();
        const bool legacy = fields.map == OpcodeMap::Legacy;
        const bool escaped = fields.map == OpcodeMap::Escape0F;
        const unsigned reg = (fields.modrm >> 3) & 7;
        const bool register_operand = (fields.modrm >> 6) == 3;

        // Identify string, bit-scan, IRET, and address-only operations and determine required operand widths.
        special.io_string = legacy && fields.opcode >= 0x6c && fields.opcode <= 0x6f;
        special.repeat_string =
            fields.rep
            && (special.io_string || (legacy && ((fields.opcode >= 0xa4 && fields.opcode <= 0xa7) || (fields.opcode >= 0xaa && fields.opcode <= 0xaf))));
        special.repeat_cmps = special.repeat_string && (fields.opcode == 0xa6 || fields.opcode == 0xa7);
        special.bit_scan = escaped && (fields.opcode == 0xbc || fields.opcode == 0xbd);
        special.iret_width = legacy && fields.opcode == 0xcf ? ((fields.rex & 8) ? 8 : fields.operand16 ? 2 : 4) : 0;
        special.x86_dynamic = dynamic_kind(fields);

        const bool exact_modrm = fields.operand_offset + 1 == fields.bytes.size();
        special.monitor = escaped && fields.opcode == 0x01 && exact_modrm && fields.modrm == 0xc8;
        special.mwait = escaped && fields.opcode == 0x01 && exact_modrm && fields.modrm == 0xc9;
        special.maskmov_width = escaped && fields.opcode == 0xf7 && !fields.rep && exact_modrm && register_operand ? (fields.operand16 ? 16 : 8) : 0;
        special.metadata_address = decode_metadata_address(fields);

        // Select dynamic evaluators for special semantics and specify registers to read.
        if (special.repeat_string) result.selector = select_repeat;
        else if (special.bit_scan) {
            special.bit_scan_width = (fields.rex & 8) ? 64 : fields.operand16 ? 16 : 32;
            special.bit_scan_register_source = register_operand;
            if (register_operand) special.bit_scan_register = (fields.modrm & 7) | ((fields.rex & 1) << 3);
            result.selector = select_bit_scan;
        }
        else if (special.iret_width) result.selector = select_iret;
        else {
            switch (special.x86_dynamic) {
            case X86_DYNAMIC_CMPXCHG8B:
            case X86_DYNAMIC_CMPXCHG8B_LOCKED:
            case X86_DYNAMIC_CMPXCHG16B:
            case X86_DYNAMIC_CMPXCHG16B_LOCKED:
                result.selector = select_cmpxchg;
                break;
            case X86_DYNAMIC_LLDT_REG:
                special.selector_register = (fields.modrm & 7) | ((fields.rex & 1) << 3);
                result.selector = select_lldt_register;
                break;
            case X86_DYNAMIC_LLDT_MEM:
                result.selector = select_lldt_memory;
                break;
            case X86_DYNAMIC_MOV_SEG_REG:
            case X86_DYNAMIC_MOV_SEG_MEM:
                if (reg >= 6) logger().fatal("malformed MOV segment encoding");
                special.selector_register = reg;
                special.selector_register_is_segment = true;
                result.selector = select_segment;
                break;
            case X86_DYNAMIC_RET_FAR:
                special.selector_register = 1;
                special.selector_register_is_segment = true;
                result.selector = select_segment;
                break;
            case X86_DYNAMIC_JMP_FAR:
                result.selector = select_far_jump;
                break;
            default:
                break;
            }
        }

        // Collect pre/post-execution register capture requirements and conditions for memory callbacks and direct retirement.
        const bool compare_exchange = special.x86_dynamic >= X86_DYNAMIC_CMPXCHG8B && special.x86_dynamic <= X86_DYNAMIC_CMPXCHG16B_LOCKED;
        info.start_reads_regs = special.monitor || special.iret_width || compare_exchange || (special.bit_scan && special.bit_scan_register_source)
                                || special.xstate != XStateOperation::None;
        info.retire_reads_regs =
            special.repeat_string || special.selector_register >= 0 || special.metadata_address.enabled || special.maskmov_width != 0 || special.observes_xcr0;
        info.memory = std::ranges::any_of(info.paths, [](const PathInfo & path) { return !path.memory_types.empty(); });
        if (info.branch && legacy) {
            switch (fields.opcode) {
            case 0xe8:
            case 0x9a:
                info.branch_kind = BranchKind::DIRECT_CALL; // CALL
                break;
            case 0xc2:
            case 0xc3:
            case 0xca:
            case 0xcb:
                info.branch_kind = BranchKind::RETURN; // RETURN
                break;
            case 0xe9:
            case 0xeb:
            case 0xea:
                info.branch_kind = BranchKind::DIRECT_JUMP; // UNCONDITIONAL
                break;
            case 0xff:
                if (reg == 2 || reg == 3) info.branch_kind = BranchKind::INDIRECT_CALL;
                else if (reg == 4 || reg == 5) info.branch_kind = BranchKind::INDIRECT_JUMP;
                break;
            default:
                break;
            }
        }
        info.simple = !info.memory && !info.branch && !info.acquire && !info.release && result.selector == select_default && !info.start_reads_regs
                      && !info.retire_reads_regs && !special.mwait && info.paths.size() == 1 && info.marker == Marker::None;
        if (special.needed()) info.ensure_special() = special;
    }

    // Evaluate each binding role, then deduplicate actual register indices; different roles may map to the same register.
    static void bind_registers(const EncodingMatch & match, std::span<const RegisterBinding> bindings, std::vector<uint8_t> & registers) {
        registers.clear();
        for (const auto & binding : bindings) {
            if (binding.role == RegisterRole::Fixed) registers.insert(registers.end(), binding.values.begin(), binding.values.end());
            else {
                const uint8_t reg = binding.values[match.registers[std::to_underlying(binding.role) - 1]];
                if (reg != 255) registers.push_back(reg);
            }
        }
        std::ranges::sort(registers);
        const auto duplicates = std::ranges::unique(registers);
        registers.erase(duplicates.begin(), duplicates.end());
    }

    // ============================================================================
    // Build shared IR directly: match -> static variant -> bind -> append -> DecodeResult path offset.
    // ============================================================================

    // Check the complete ModRM operand before accepting a supplemental encoding.
    static bool complete_modrm(const EncodingFields & fields) {
        if (!fields.operands_ready) return false;
        const unsigned mod = fields.modrm >> 6;
        const unsigned rm = fields.modrm & 7;
        size_t end = fields.operand_offset + 1;
        if (mod == 3) return end == fields.bytes.size();

        bool displacement32 = mod == 0 && rm == 5;
        if (rm == 4) {
            const auto sib = std::to_integer<uint8_t>(fields.bytes[end++]);
            displacement32 = mod == 0 && (sib & 7) == 5;
        }
        if (mod == 1) ++end;
        else if (mod == 2 || displacement32) end += 4;
        return end == fields.bytes.size();
    }

    // These system instructions use the existing trace register and OpClass ABI.
    // Control registers outside that ABI are not assigned new register numbers.
    static bool populate_system_paths(const EncodingFields & fields, DecodeResult & result) {
        if (fields.locked || fields.rep) return false;
        constexpr std::array<uint8_t, 0> empty{};
        constexpr std::array<uint8_t, 1> flags{ 16 };
        auto single = [&](std::span<const uint8_t> srcs, std::span<const uint8_t> dsts, uint8_t op_class = 0) {
            result.instr_idx =
                trace::IrBuilder::append(op_class, trace::MicroOp::Type::TRIVIAL, trace::MicroOp::CacheOperation::None, { .is_final = true }, srcs, dsts, {});
            result.static_info.paths.emplace_back();
            result.selector = select_default;
            return true;
        };

        // FWAIT has no data or register effects on its non-faulting path.
        if (fields.map == OpcodeMap::Legacy && fields.opcode == 0x9b && fields.operand_offset == fields.bytes.size()) { return single(empty, empty, 28); }
        if (fields.map != OpcodeMap::Escape0F || !complete_modrm(fields)) return false;

        const bool register_operand = (fields.modrm >> 6) == 3;
        const unsigned operation = (fields.modrm >> 3) & 7;
        // PREFETCHNTA/T0/T1/T2 are non-faulting hints. QEMU does not report
        // their cache effect through the plugin memory callback.
        if (fields.opcode == 0x18 && !register_operand && operation <= 3) { return single(empty, empty); }
        if (fields.opcode == 0x01 && register_operand && !fields.operand16) {
            switch (fields.modrm) {
            case 0xd0: {
                constexpr std::array<uint8_t, 1> srcs{ 1 };
                constexpr std::array<uint8_t, 2> dsts{ 0, 2 };
                result.static_info.ensure_special().observes_xcr0 = true;
                return single(srcs, dsts);
            }
            case 0xd1: {
                constexpr std::array<uint8_t, 3> srcs{ 0, 1, 2 };
                result.static_info.ensure_special().observes_xcr0 = true;
                return single(srcs, empty);
            }
            case 0xca: // CLAC and STAC change AC while preserving the other flags.
            case 0xcb:
                return single(flags, flags);
            case 0xee: { // RDPKRU checks ECX and writes EAX and EDX.
                constexpr std::array<uint8_t, 1> srcs{ 1 };
                constexpr std::array<uint8_t, 2> dsts{ 0, 2 };
                return single(srcs, dsts);
            }
            case 0xef: { // WRPKRU consumes EAX, ECX and EDX without changing flags.
                constexpr std::array<uint8_t, 3> srcs{ 0, 1, 2 };
                return single(srcs, empty);
            }
            default:
                return false;
            }
        }

        // Both random instructions write their destination and arithmetic flags,
        // including on failure; a 16-bit destination preserves its upper bits.
        if (fields.opcode == 0xc7 && register_operand && (operation == 6 || operation == 7)) {
            const auto reg = static_cast<uint8_t>((fields.modrm & 7) | ((fields.rex & 1) << 3));
            const std::array<uint8_t, 2> dsts{ reg, 16 };
            const std::array<uint8_t, 1> previous{ reg };
            return single(fields.operand16 && !(fields.rex & 8) ? std::span<const uint8_t>{ previous } : empty, dsts);
        }
        if (fields.opcode != 0x00 || operation != 5) return false;

        // VERW reads its selector and updates ZF while preserving other flags.
        // Descriptor-table lookups are internal state accesses, excluded from
        // the trace memory stream by the existing QEMU callback contract.
        constexpr EncodingRule rule{};
        const auto match = bind_encoding(fields, rule, true, false);
        std::vector<uint8_t> operand_srcs;
        if (register_operand) operand_srcs.push_back((fields.modrm & 7) | ((fields.rex & 1) << 3));
        else {
            for (unsigned role : { 3u, 4u }) {
                if (match.registers[role] < 16) operand_srcs.push_back(match.registers[role]);
            }
            std::ranges::sort(operand_srcs);
            const auto duplicates = std::ranges::unique(operand_srcs);
            operand_srcs.erase(duplicates.begin(), duplicates.end());
        }

        if (!register_operand) {
            constexpr std::array<uint8_t, 1> consumer{ 1 };
            trace::IrBuilder::append(24,
                                     trace::MicroOp::Type::LOAD,
                                     trace::MicroOp::CacheOperation::DataAccess,
                                     { .is_final = false },
                                     operand_srcs,
                                     {},
                                     consumer);
        }
        std::vector<uint8_t> srcs;
        if (register_operand) srcs = operand_srcs;
        srcs.push_back(16);
        single(srcs, flags);
        if (!register_operand) {
            result.static_info.paths.front().memory_types.push_back(MEMORY_READ);
            result.static_info.paths.front().memory_widths.push_back(2);
        }
        return true;
    }

    // Fill the register forms absent from the generated SSSE3 table, retaining
    // the correct source/destination dependencies for MMX and XMM registers.
    static bool populate_ssse3_register_path(const EncodingFields & fields, DecodeResult & result) {
        if (fields.locked || fields.rep || (fields.modrm >> 6) != 3) return false;
        bool unary = false;
        if (fields.map == OpcodeMap::Escape0F38 && complete_modrm(fields)) {
            switch (fields.opcode) {
            case 0x1c:
            case 0x1d:
            case 0x1e:
                unary = true;
                break;
            case 0x00:
            case 0x01:
            case 0x02:
            case 0x03:
            case 0x04:
            case 0x05:
            case 0x06:
            case 0x07:
            case 0x08:
            case 0x09:
            case 0x0a:
            case 0x0b:
                break;
            default:
                return false;
            }
        }
        else if (fields.map == OpcodeMap::Escape0F3A && fields.opcode == 0x0f && fields.operand_offset + 2 == fields.bytes.size()) {
            // PALIGNR has one immediate byte after its register operands.
        }
        else return false;

        const uint8_t bank = fields.operand16 ? 25 : 17;
        const uint8_t dst = bank + ((fields.modrm >> 3) & 7) + (fields.operand16 ? ((fields.rex & 4) << 1) : 0);
        const uint8_t src = bank + (fields.modrm & 7) + (fields.operand16 ? ((fields.rex & 1) << 3) : 0);
        const std::array<uint8_t, 1> destinations{ dst };
        const std::array<uint8_t, 1> unary_sources{ src };
        const std::array<uint8_t, 2> binary_sources{ dst, src };
        result.instr_idx = trace::IrBuilder::append(14,
                                                    trace::MicroOp::Type::TRIVIAL,
                                                    trace::MicroOp::CacheOperation::None,
                                                    { .is_final = true },
                                                    unary ? std::span<const uint8_t>{ unary_sources } : std::span<const uint8_t>{ binary_sources },
                                                    destinations,
                                                    {});
        result.static_info.paths.emplace_back();
        result.selector = select_default;
        return true;
    }

    // Standard-format state components implemented by the QEMU TCG helpers.
    inline static constexpr std::array<unsigned, 6> xstate_bits{ 0, 1, 2, 3, 4, 9 };

    static ptrdiff_t select_xstate(const InstrDynamicInfo & dynamic) {
        const auto & info = dynamic.info->static_info;
        const bool restore = info.special().xstate == XStateOperation::Restore;
        if (dynamic.xstate_mask & ~uint64_t{ 0x21f }) logger().fatal("unsupported XSAVE state-component mask 0x{:x}", dynamic.xstate_mask);
        if (dynamic.memory.size() < (restore ? 3u : 2u)) logger().fatal("XSAVE/XRSTOR header access is missing");
        const auto & header = restore ? dynamic.memory.front() : dynamic.memory.back();
        uint64_t present = 0;
        if (restore) {
            if (!header.value_valid || header.size != 8) logger().fatal("XRSTOR header value is unavailable");
            for (unsigned byte = 0; byte < 8; ++byte) present |= uint64_t{ header.value[byte] } << (byte * 8);
        }
        const bool saved_bounds = info.special().xstate == XStateOperation::SaveOptimized && std::ranges::any_of(dynamic.memory, [&](const auto & access) {
                                      return access.type == MEMORY_WRITE && access.va == header.va - 512 + 960;
                                  });

        // Restore digits: 0=untouched, 1=load, 2=initialize. Save digits select
        // written components. XSAVEOPT may omit inactive BNDREGS, but may also
        // save them with XSTATE_BV clear; actual store evidence decides this.
        ptrdiff_t selected = 0;
        ptrdiff_t place = 1;
        for (unsigned bit : xstate_bits) {
            unsigned digit = 0;
            if (dynamic.xstate_mask & (uint64_t{ 1 } << bit)) {
                digit = restore && !(present & (uint64_t{ 1 } << bit)) ? 2 : 1;
                if (info.special().xstate == XStateOperation::SaveOptimized && bit == 3 && !saved_bounds) digit = 0;
            }
            selected += place * digit;
            place *= restore ? 3 : 2;
        }
#ifndef NDEBUG
        const auto & path = info.paths[selected];
        const uint64_t base = header.va - 512;
        assert(path.memory_types.size() == dynamic.memory.size());
        for (size_t i = 0; i < dynamic.memory.size(); ++i) {
            assert(dynamic.memory[i].va == base + path.memory_offsets[i]);
            assert(dynamic.memory[i].size == path.memory_widths[i]);
            assert(dynamic.memory[i].type == path.memory_types[i]);
        }
#endif
        return selected;
    }

    // Each path retains separate active accesses, including the header read and
    // write. Split register loads join through internal edges, not old register
    // values; initializing a component needs no fabricated memory access.
    static bool populate_xstate_paths(const EncodingFields & fields, DecodeResult & result) {
        if (fields.map != OpcodeMap::Escape0F || fields.opcode != 0xae || !(fields.rex & 8) || fields.operand16 || fields.rep || fields.locked
            || !complete_modrm(fields) || (fields.modrm >> 6) == 3)
            return false;
        const unsigned operation = (fields.modrm >> 3) & 7;
        if (operation < 4 || operation > 6) return false;
        auto & info = result.static_info;
        info.ensure_special().xstate = operation == 5 ? XStateOperation::Restore : operation == 6 ? XStateOperation::SaveOptimized : XStateOperation::Save;
        const bool restore = info.special().xstate == XStateOperation::Restore;
        result.selector = select_xstate;

        constexpr EncodingRule rule{};
        const auto match = bind_encoding(fields, rule, true, false);
        std::vector<uint8_t> address{ 0, 2 };
        for (unsigned role : { 3u, 4u }) {
            if (match.registers[role] < 16) address.push_back(match.registers[role]);
        }
        std::ranges::sort(address);
        const auto duplicates = std::ranges::unique(address);
        address.erase(duplicates.begin(), duplicates.end());

        struct StateUop {
            trace::MicroOp::Type type;
            uint8_t op_class;
            trace::MicroOp::CacheOperation operation;
            std::vector<uint8_t> srcs;
            std::vector<uint8_t> dsts;
            std::vector<uint8_t> successors;
        };
        const unsigned path_count = restore ? 729 : 64;
        info.paths.reserve(path_count);
        for (unsigned index = 0; index < path_count; ++index) {
            PathInfo path;
            std::vector<StateUop> uops;
            auto access = [&](unsigned offset, unsigned width, bool read, int reg = -1, bool preserve = false) {
                StateUop uop{ read ? trace::MicroOp::Type::LOAD : trace::MicroOp::Type::STORE,
                              static_cast<uint8_t>(reg < 0 ? (read ? 24 : 25) : (read ? 26 : 27)),
                              trace::MicroOp::CacheOperation::DataAccess,
                              address,
                              {},
                              {} };
                if (reg >= 0) {
                    if (!read || preserve) uop.srcs.push_back(static_cast<uint8_t>(reg));
                    if (read) uop.dsts.push_back(static_cast<uint8_t>(reg));
                }
                uops.push_back(std::move(uop));
                path.memory_types.push_back(read ? MEMORY_READ : MEMORY_WRITE);
                path.memory_offsets.push_back(offset);
                path.memory_widths.push_back(width);
            };
            auto registers = [&](unsigned offset, unsigned count, unsigned first, unsigned last_width, bool preserve) {
                for (unsigned reg = 0; reg < count; ++reg) {
                    access(offset + reg * 16, 8, restore, restore ? -1 : first + reg);
                    if (restore) {
                        uops.back().op_class = 26;
                        uops.back().successors.push_back(1);
                    }
                    access(offset + reg * 16 + 8, last_width, restore, first + reg, preserve);
                }
            };
            auto initialize = [&](unsigned first, unsigned count, uint8_t op_class, bool preserve) {
                StateUop uop{
                    trace::MicroOp::Type::TRIVIAL, op_class, trace::MicroOp::CacheOperation::None, { 0, 2 },
                       {},
                       {}
                };
                for (unsigned reg = 0; reg < count; ++reg) {
                    uop.dsts.push_back(first + reg);
                    if (preserve) uop.srcs.push_back(first + reg);
                }
                uops.push_back(std::move(uop));
            };

            if (restore) {
                access(512, 8, true);
                access(520, 8, true);
                access(528, 8, true);
            }
            unsigned digits = index;
            for (unsigned bit : xstate_bits) {
                const unsigned digit = digits % (restore ? 3 : 2);
                digits /= restore ? 3 : 2;
                if (!digit) continue;
                switch (bit) {
                case 0:
                    if (digit == 2) initialize(17, 8, 7, false);
                    else {
                        access(0, 2, restore);
                        access(2, 2, restore);
                        access(4, 2, restore);
                        if (!restore) {
                            access(8, 8, false);
                            access(16, 8, false);
                        }
                        registers(32, 8, 17, 2, false);
                    }
                    break;
                case 1:
                    // MXCSR is accessed even when XRSTOR initializes SSE.
                    access(24, 4, restore);
                    if (!restore) access(28, 4, false);
                    if (digit == 2) initialize(25, 16, 14, true);
                    else registers(160, 16, 25, 8, true);
                    break;
                case 2:
                    // XMM and its YMM upper half share the existing SIMD ID.
                    if (digit == 2) initialize(25, 16, 14, true);
                    else registers(576, 16, 25, 8, true);
                    break;
                default:
                    // MPX and PKRU are control state outside the register ABI.
                    if (digit == 2) initialize(0, 0, 0, false);
                    else {
                        const unsigned offset = bit == 3 ? 960 : bit == 4 ? 1'024 : 2'688;
                        const unsigned count = bit == 3 ? 8 : bit == 4 ? 2 : 1;
                        for (unsigned entry = 0; entry < count; ++entry) access(offset + entry * 8, 8, restore);
                    }
                    break;
                }
            }
            if (restore) {
                // Component actions depend on the validated restore header.
                for (unsigned header = 0; header < 3; ++header) {
                    for (size_t next = 3; next < uops.size(); ++next) uops[header].successors.push_back(next - header);
                }
            }
            else {
                access(512, 8, true);
                uops.back().successors.push_back(1);
                access(512, 8, false);
            }
            for (size_t i = 0; i < uops.size(); ++i) {
                const auto & uop = uops[i];
                const bool last = i + 1 == uops.size();
                const auto ir = trace::IrBuilder::append(uop.op_class, uop.type, uop.operation, { .is_final = last }, uop.srcs, uop.dsts, uop.successors);
                if (last) {
                    if (info.paths.empty()) result.instr_idx = static_cast<ptrdiff_t>(ir);
                    path.instr_offset = static_cast<ptrdiff_t>(ir) - result.instr_idx;
                }
            }
            info.paths.push_back(std::move(path));
        }
        return true;
    }

    static bool populate_paths(const EncodingFields & fields, DecodeResult & result) {
        auto & info = result.static_info;
        const auto bytes = fields.bytes;
        // ROI pseudo-instructions directly emit one RAX-writing uop corresponding to gem5Op, with a boundary marker.
        if (bytes.size() == 4 && bytes[0] == std::byte{ 0x0f } && bytes[1] == std::byte{ 0x04 }
            && (bytes[2] == std::byte{ 0x5a } || bytes[2] == std::byte{ 0x5b }) && bytes[3] == std::byte{ 0 }) {
            constexpr std::array<uint8_t, 1> rax{ 0 };
            result.instr_idx =
                trace::IrBuilder::append(0, trace::MicroOp::Type::TRIVIAL, trace::MicroOp::CacheOperation::None, { .is_final = true }, {}, rax, {});
            result.selector = select_default;
            info.marker = bytes[2] == std::byte{ 0x5a } ? Marker::WorkBegin : Marker::WorkEnd;
            info.paths.emplace_back();
            return true;
        }

        if (populate_system_paths(fields, result)) return true;
        if (populate_xstate_paths(fields, result)) return true;

        const auto match = match_encoding(fields);
        if (!match.rule) return populate_ssse3_register_path(fields, result);

        const auto & translation = select_paths(match);
        const auto paths = translation.paths;
        // IN/OUT and INS/OUTS port transactions share LOAD/STORE uops and address streams with MMIO.
        const bool port_io = fields.map == OpcodeMap::Legacy
                             && ((fields.opcode >= 0xe4 && fields.opcode <= 0xe7) || (fields.opcode >= 0xec && fields.opcode <= 0xef)
                                 || (fields.opcode >= 0x6c && fields.opcode <= 0x6f));
        const bool io_string = fields.opcode >= 0x6c && fields.opcode <= 0x6f;
        const uint8_t io_width = fields.opcode & 1 ? (fields.operand16 ? 2 : 4) : 1;
        info.acquire = translation.acquire;
        info.release = translation.release;

        bool conditional_memory = false;
        bool memory_count_selector = false;
        // Collect architectural branches and general selection rules across candidate paths, then construct IR for each path.
        if (paths.empty()) return false;
        for (const auto & path : paths) {
            assert(!path.uops.empty());
            info.branch |= path.branch;
            conditional_memory |= path.selection == Selection::Conditional;
            memory_count_selector |= path.selection == Selection::MemoryCount;
        }
        assert(!memory_count_selector || std::ranges::all_of(paths, [](const auto & path) { return path.selection == Selection::MemoryCount; }));

        result.selector = memory_count_selector ? select_memory_count : conditional_memory ? select_memory_taken : select_default;
        std::vector<uint8_t> srcs;
        std::vector<uint8_t> dsts;
        info.paths.reserve(paths.size());
        for (const auto & source : paths) {
            const auto checks = source.address_check_sources;
            PathInfo path;
            path.address_check_sources = checks;
            path.memory_offsets.assign(source.memory_offsets.begin(), source.memory_offsets.end());
            path.memory_widths.assign(source.memory_widths.begin(), source.memory_widths.end());
            if (port_io) path.memory_widths.assign(io_string ? 2 : 1, io_width);
            bool all_float_memory = true;
            info.atomic_memory |= source.atomic;

            for (size_t i = 0; i < source.uops.size(); ++i) {
                const auto & uop = source.uops[i];
                const bool last = i + 1 == source.uops.size();
                auto type = uop.type;


                // The path's last uop carries the architectural branch; other template control steps are emitted as ordinary uops.
                if (last && info.branch) type = trace::MicroOp::Type::BRANCH;

                bind_registers(match, uop.srcs, srcs);
                bind_registers(match, uop.dsts, dsts);
                const bool address_check = !checks.empty() && checks[i];
                auto flags = uop.flags;
                flags.is_final = last;
                const auto index = trace::IrBuilder::append(uop.op_class, type, uop.operation, flags, srcs, dsts, uop.successors);
                if (last) {
                    if (info.paths.empty()) result.instr_idx = static_cast<ptrdiff_t>(index);
                    path.instr_offset = static_cast<ptrdiff_t>(index) - result.instr_idx;
                }

                if (!address_check && (type == trace::MicroOp::Type::LOAD || type == trace::MicroOp::Type::STORE)) {
                    path.memory_types.push_back(type == trace::MicroOp::Type::LOAD ? MEMORY_READ : MEMORY_WRITE);
                    all_float_memory &= uop.op_class == 26 || uop.op_class == 27;
                }
            }

            path.read_modify_write = path.memory_types.size() == 2 && path.memory_types[0] == MEMORY_READ && path.memory_types[1] == MEMORY_WRITE;
            path.float_memory = path.memory_types.size() >= 2 && all_float_memory;
            info.paths.push_back(std::move(path));
        }
        return true;
    }

#include "decode_table.inc"
};

} // namespace

DecodeResult * Decoder::decode(std::span<const std::byte> insn_data) { return DecoderImpl::decode(insn_data); }

} // namespace decoder::x86_64
