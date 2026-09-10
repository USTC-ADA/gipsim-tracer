/* AArch64 static decoding: Decoder interprets encoding fields, static variants, predicates, and access layouts. */
#include "decoder/aarch64/decoder.hpp"
#include "common/log.hpp"
#include "trace/ir.hpp"
#include <algorithm>
#include <memory>
#include <span>
#include <string_view>

namespace decoder::aarch64 {

namespace {

class DecoderImpl {
    struct RegisterBinding {
        unsigned lsb, width;
        std::span<const uint8_t> values;
    };

    struct UopTemplate {
        trace::MicroOp::Type type;
        uint8_t op_class;
        std::span<const RegisterBinding> srcs, dsts;
        std::span<const uint8_t> successors;
        trace::MicroOp::Flags flags;
        trace::MicroOp::CacheMaintFlags cache_maint_flags;
    };

    enum class Selection { Fixed, Conditional, MemoryCount, Mask };

    struct PathTemplate {
        Selection selection;
        bool branch, atomic;
        std::span<const UopTemplate> uops;
        unsigned memory_mask;
    };

    struct PathSet {
        std::span<const PathTemplate> paths;
        bool acquire, release;
    };

    struct Variant {
        unsigned kind, value;
        PathSet paths;
    };

    struct EncodingRule {
        PathSet paths;
        std::span<const Variant> variants;
        int predicate_lsb;
        unsigned predicate_width, predicate_count, predicate_element_bytes;
        bool predicate_structure;
    };

    static auto & logger() { return common::Logger::get("decoder.aarch64"); }

    // Evaluate each original register slot independently, then deduplicate the final set; do not infer roles from witness indices.
    static void bind(uint32_t word, std::span<const RegisterBinding> refs, std::vector<uint8_t> & result) {
        result.clear();
        for (const auto & ref : refs) {
            if (ref.width) {
                const auto reg = ref.values[(word >> ref.lsb) & ((1u << ref.width) - 1)];
                if (reg != 255) result.push_back(reg);
            }
            else { result.insert(result.end(), ref.values.begin(), ref.values.end()); }
        }
        std::ranges::sort(result);
        const auto duplicate = std::ranges::unique(result);
        result.erase(duplicate.begin(), duplicate.end());
    }

    static ptrdiff_t fixed_path(const InstrDynamicInfo &) { return 0; }

    static ptrdiff_t conditional_path(const InstrDynamicInfo & dynamic) { return dynamic.memory.empty() ? 0 : 1; }

    static ptrdiff_t masked_path(const InstrDynamicInfo & dynamic) {
        const auto & paths = dynamic.info->static_info.paths;
        for (size_t i = 0; i < paths.size(); ++i) {
            if (paths[i].memory_mask != dynamic.memory_mask) continue;
            return i;
        }
        logger().fatal("undeclared predicate memory mask {:#x}", dynamic.memory_mask);
    }

    static bool select_variant(uint32_t word, const Variant & variant) {
        switch (variant.kind) {
        case 7:
            return (((word >> 5) & 0xffff) == ((0xd53b'4200u >> 5) & 0xffff)) == bool(variant.value);
        case 8:
            return ((word >> 5) & 0xffff) == variant.value;
        case 9:
            return (((((word >> 19) & 3) == 1 || ((word >> 19) & 3) == 3) && (((word >> 12) & 15) == 11 || ((word >> 12) & 15) == 15))) == bool(variant.value);
        case 10:
            return ((word >> 5) & 0x3fff) == variant.value;
        case 11:
            return (((word >> 28) & 4) | ((word >> 10) & 3)) == variant.value;
        case 12:
            return (((word >> 28) & 4) | ((word >> 22) & 3)) == variant.value;
        case 15:
            return ((word >> (variant.value >> 1)) & 1) == (variant.value & 1);
        default:
            logger().fatal("unsupported AArch64 static variant");
        }
    }

    static int64_t signed_field(uint32_t word, unsigned bits) {
        const uint32_t sign = 1u << (bits - 1);
        return int64_t(word ^ sign) - sign;
    }

    // Resolve cache-maintenance and prefetch address fields statically; execution only substitutes register values.
    static MetaAddress metadata_address(uint32_t word) {
        MetaAddress address;
        const unsigned selector = (word >> 5) & 0xffff;
        // The selector contains only low operation bits; check for SYS first to avoid treating ordinary instructions such as SMULL as cache maintenance.
        if ((word & 0xffe0'0000u) == 0xd500'0000u
            && (selector == 17'329 || selector == 23'457 || selector == 23'505 || selector == 23'513 || selector == 23'537)) {
            address.kind = selector == 23'457 ? MetaAddress::Kind::Zero : MetaAddress::Kind::Cache;
            address.base = (word & 31) == 31 ? -1 : word & 31;
        }
        else if ((word & 0xffc0'0000u) == 0xf980'0000u) {
            address.kind = MetaAddress::Kind::Prefetch;
            address.base = (word >> 5) & 31;
            address.displacement = uint64_t((word >> 10) & 0xfff) * 8;
        }
        else if ((word & 0xffe0'0c00u) == 0xf880'0000u) {
            address.kind = MetaAddress::Kind::Prefetch;
            address.base = (word >> 5) & 31;
            address.displacement = signed_field((word >> 12) & 0x1ff, 9);
        }
        else if ((word & 0xffe0'4c00u) == 0xf8a0'4800u) {
            address.kind = MetaAddress::Kind::Prefetch;
            address.base = (word >> 5) & 31;
            const unsigned reg = (word >> 16) & 31;
            address.index = reg == 31 ? -1 : reg;
            const unsigned option = (word >> 13) & 7;
            address.index32 = option == 2 || option == 6;
            address.index_signed = option == 6;
            address.shift = (word & (1u << 12)) ? 3 : 0;
        }
        else if ((word & 0xff00'0000u) == 0xd800'0000u) {
            address.kind = MetaAddress::Kind::Prefetch;
            address.pc_relative = true;
            address.displacement = signed_field((word >> 5) & 0x7'ffff, 19) * 4;
        }
        return address;
    }

    // Record SVE/SME accesses by logical window; encodings determine window shape, not active elements.
    static VectorLayout vector_layout(uint32_t word) {
        VectorLayout layout;
        const unsigned group = word >> 25;
        const unsigned op = (word >> 13) & 7;
        layout.predicate_register = (word >> 10) & 7;
        if (group == 0x52 && op <= 1 && !(word & (1 << 22))) {
            layout.element_shift = layout.memory_shift = (word >> 23) & 3;
            layout.fixed_stride = 16u << ((word >> 21) & 1);
        }
        else if ((word & 0xffc0'a000u) == 0x8580'0000u || (word & 0xffc0'a000u) == 0xe580'0000u) {
            if (op != 0 && op != 2) return layout;
            layout.predicated = false;
            layout.predicate_register_access = op == 0;
        }
        else if (group == 0x70 && (!(word & (1 << 24)) || ((word >> 22) & 7) == 7)) {
            layout.element_shift = layout.memory_shift = (word & (1 << 24)) ? 4 : (word >> 22) & 3;
        }
        else if ((word & 0xffdf'9c10u) == 0xe100'0000u) { layout.predicated = false; }
        else if (group == 0x52 && (op == 2 || op == 3 || op == 5)) {
            constexpr unsigned element[] = { 0, 1, 2, 3, 3, 1, 2, 3, 3, 2, 2, 3, 3, 2, 1, 3 };
            constexpr unsigned memory[] = { 0, 0, 0, 0, 2, 1, 1, 1, 1, 1, 2, 2, 0, 0, 0, 3 };
            layout.element_shift = element[(word >> 21) & 15];
            layout.memory_shift = memory[(word >> 21) & 15];
        }
        else if (group == 0x52 && (op == 6 || (op == 7 && !(word & (1 << 20))))) {
            layout.element_shift = layout.memory_shift = (word >> 23) & 3;
            layout.transfers = ((word >> 21) & 3) + 1;
        }
        else if (group == 0x72 && (op == 2 || op == 7)) {
            layout.element_shift = (word >> 21) & 3;
            layout.memory_shift = (word >> 23) & 3;
            if (op == 7 && (word & (1 << 20))) {
                layout.transfers = layout.element_shift + 1;
                layout.element_shift = layout.memory_shift;
            }
            if (layout.memory_shift > layout.element_shift) return layout;
        }
        else if (group == 0x72 && op == 3) {
            layout.element_shift = layout.memory_shift = (word >> 23) & 3;
            layout.transfers = ((word >> 21) & 3) + 1;
        }
        else { return layout; }
        layout.enabled = true;
        return layout;
    }

    static void classify(uint32_t word, InstrStaticInfo & info) {
        SpecialInfo special;
        info.store_conditional = (word & 0x3fe0'fc00u) == 0x0800'7c00u || (word & 0x3fe0'fc00u) == 0x0800'fc00u || (word & 0x3fe0'8000u) == 0x0820'0000u
                                 || (word & 0x3fe0'8000u) == 0x0820'8000u;
        special.metadata_address = metadata_address(word);
        special.vector_layout = vector_layout(word);
        special.first_fault_gather = ((word >> 25) == 0x42 || (word >> 25) == 0x62) && (word & (1 << 13));
        if ((word & 0x3e00'0000u) == 0x0c00'0000u) info.contiguous_chunk = 16;
        else if ((word & 0x3a00'0000u) == 0x2800'0000u) info.contiguous_chunk = (word & (1 << 22)) ? 16 : 8;
        else if ((word & 0xfec0'0000u) == 0x3c80'0000u) info.contiguous_chunk = 8;
        else if ((word & ~31u) == 0xd50b'7420u) info.contiguous_chunk = 64;
        if (special.needed()) info.ensure_special() = special;
    }

public:
    static DecodeResult * decode(std::span<const std::byte> bytes) {
        auto result = std::make_unique<DecodeResult>();
        auto & info = result->static_info;
        info.size = bytes.size();
        if (bytes.size() != 4) return result.release();
        uint32_t word = 0;
        for (size_t i = 0; i < bytes.size(); ++i) word |= uint32_t(std::to_integer<uint8_t>(bytes[i])) << (i * 8);
        if ((word & 0xff00'ffffu) == 0xff00'0110u && (((word >> 16) & 255) == 0x5a || ((word >> 16) & 255) == 0x5b)) {
            info.marker = ((word >> 16) & 255) == 0x5a ? Marker::WorkBegin : Marker::WorkEnd;
            const std::vector<uint8_t> outputs{ 0 };
            result->instr_idx =
                trace::IrBuilder::append(8, trace::MicroOp::Type::TRIVIAL, trace::MicroOp::CacheMaintFlags::NONE, { .is_final = true }, {}, outputs, {});
            info.paths.push_back({});
            result->selector = fixed_path;
            return result.release();
        }
        const auto * matched = match(word, bytes.size());
        if (!matched) return result.release();
        auto paths = matched->paths;
        for (const auto & variant : matched->variants) {
            if (select_variant(word, variant)) {
                paths = variant.paths;
                break;
            }
        }
        info.acquire = paths.acquire;
        info.release = paths.release;
        classify(word, info);
        if (paths.paths.front().selection == Selection::Mask) info.ensure_special().mask_selector = true;
        if (info.special().mask_selector) {
            info.ensure_special().predicate_register = (word >> matched->predicate_lsb) & ((1u << matched->predicate_width) - 1);
            info.ensure_special().predicated_memory_count = matched->predicate_count;
            info.ensure_special().predicate_element_bytes = matched->predicate_element_bytes;
            info.ensure_special().predicate_structure = matched->predicate_structure;
        }
        info.retire_reads_regs =
            info.special().mask_selector || info.special().vector_layout.enabled || info.special().metadata_address.kind != MetaAddress::Kind::None;
        result->selector = info.special().mask_selector ? masked_path : paths.paths.front().selection == Selection::Conditional ? conditional_path : fixed_path;
        info.branch = std::ranges::any_of(paths.paths, [](const auto & path) { return path.branch; });
        if (info.branch) {
            if ((word & 0xfc00'0000u) == 0x9400'0000u) info.branch_kind = BranchKind::DIRECT_CALL;        // BL
            else if ((word & 0xffff'fc1fu) == 0xd63f'0000u) info.branch_kind = BranchKind::INDIRECT_CALL; // BLR
            else if ((word & 0xffff'fc1fu) == 0xd65f'0000u) info.branch_kind = BranchKind::RETURN;        // RET
            else if ((word & 0xfc00'0000u) == 0x1400'0000u) info.branch_kind = BranchKind::DIRECT_JUMP;   // B
            else if ((word & 0xffff'fc1fu) == 0xd61f'0000u) info.branch_kind = BranchKind::INDIRECT_JUMP; // BR
        }
        std::vector<uint8_t> srcs, dsts;
        for (const auto & path : paths.paths) {
            PathInfo layout;
            layout.memory_mask = path.memory_mask;
            info.atomic_memory |= path.atomic;
            ptrdiff_t path_index = -1;
            for (size_t i = 0; i < path.uops.size(); ++i) {
                const auto & uop = path.uops[i];
                auto type = uop.type;
                layout.memory_count +=
                    type == trace::MicroOp::Type::LOAD || type == trace::MicroOp::Type::STORE || type == trace::MicroOp::Type::CACHE_MAINTAIN;
                const bool last = i + 1 == path.uops.size();
                if (last && info.branch) type = trace::MicroOp::Type::BRANCH;
                bind(word, uop.srcs, srcs);
                bind(word, uop.dsts, dsts);
                auto flags = uop.flags;
                flags.is_final = last;
                const ptrdiff_t index = trace::IrBuilder::append(uop.op_class, type, uop.cache_maint_flags, flags, srcs, dsts, uop.successors);
                if (last) path_index = index;
            }
            if (info.paths.empty()) result->instr_idx = path_index;
            layout.instr_offset = path_index - result->instr_idx;
            info.memory |= layout.memory_count != 0;
            info.paths.push_back(layout);
        }
        return result.release();
    }

private:
#include "decode_table.inc"
};

} // namespace

DecodeResult * Decoder::decode(std::span<const std::byte> insn_data) { return DecoderImpl::decode(insn_data); }

} // namespace decoder::aarch64
