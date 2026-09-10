/* RV64GC static decoding: compressed/standard encodings, aq/rl variants, register fields, and direct IR construction. */
#include "decoder/rv64gc/decoder.hpp"
#include "common/log.hpp"
#include "trace/ir.hpp"
#include <algorithm>
#include <memory>
#include <span>
#include <string_view>

namespace decoder::rv64gc {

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
        trace::MicroOp::CacheOperation operation;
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

    static auto & logger() { return common::Logger::get("decoder.rv64gc"); }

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

public:
    static DecodeResult * decode(std::span<const std::byte> bytes) {
        auto result = std::make_unique<DecodeResult>();
        auto & info = result->static_info;
        info.size = bytes.size();
        if (bytes.size() != 2 && bytes.size() != 4) return result.release();
        uint32_t word = 0;
        for (size_t i = 0; i < bytes.size(); ++i) word |= uint32_t(std::to_integer<uint8_t>(bytes[i])) << (i * 8);
        if (bytes.size() == 4 && (word & 0x01ff'ffffu) == 0x7bu && ((word >> 25) == 0x5a || (word >> 25) == 0x5b)) {
            info.marker = (word >> 25) == 0x5a ? Marker::WorkBegin : Marker::WorkEnd;
            const std::vector<uint8_t> outputs{ 10, 11 };
            result->instr_idx =
                trace::IrBuilder::append(10, trace::MicroOp::Type::TRIVIAL, trace::MicroOp::CacheOperation::None, { .is_final = true }, {}, outputs, {});
            info.paths.push_back({});
            result->selector = fixed_path;
            return result.release();
        }
        const auto * matched = match(word, bytes.size());
        if (!matched) return result.release();
        auto paths = matched->paths;
        for (const auto & variant : matched->variants) {
            if (variant.kind == 6 && ((word >> 25) & 3) == variant.value) {
                paths = variant.paths;
                break;
            }
        }
        info.acquire = paths.acquire;
        info.release = paths.release;
        info.store_conditional = bytes.size() == 4 && (word & 0xf800'007fu) == 0x1800'002fu;
        info.atomic_memory = bytes.size() == 4 && (word & 0x7f) == 0x2f && (word >> 27) != 2 && (word >> 27) != 3;
        result->selector = paths.paths.front().selection == Selection::Conditional ? conditional_path : fixed_path;
        info.branch = std::ranges::any_of(paths.paths, [](const auto & path) { return path.branch; });
        if (info.branch) {
            if (bytes.size() == 4) {
                const auto opcode = word & 0x7f;
                const auto rd = (word >> 7) & 31;
                const auto rs1 = (word >> 15) & 31;
                if (opcode == 0x6f || opcode == 0x67) {
                    if (rd == 1 || rd == 5) info.branch_kind = opcode == 0x67 ? BranchKind::INDIRECT_CALL : BranchKind::DIRECT_CALL;
                    else if (opcode == 0x67 && (rs1 == 1 || rs1 == 5) && (word >> 20) == 0) info.branch_kind = BranchKind::RETURN;
                    else info.branch_kind = opcode == 0x67 ? BranchKind::INDIRECT_JUMP : BranchKind::DIRECT_JUMP;
                }
            }
            else if ((word & 3) == 1 && ((word >> 13) & 7) == 5) info.branch_kind = BranchKind::DIRECT_JUMP; // C.J
            else if ((word & 3) == 2 && ((word >> 13) & 7) == 4 && ((word >> 2) & 31) == 0) {
                const auto rs1 = (word >> 7) & 31;
                if (rs1 != 0) {
                    if (word & (1 << 12)) info.branch_kind = BranchKind::INDIRECT_CALL;                              // C.JALR
                    else info.branch_kind = (rs1 == 1 || rs1 == 5) ? BranchKind::RETURN : BranchKind::INDIRECT_JUMP; // C.JR
                }
            }
        }
        std::vector<uint8_t> srcs, dsts;
        for (const auto & path : paths.paths) {
            PathInfo layout;
            for (size_t i = 0; i < path.uops.size(); ++i) {
                const auto & uop = path.uops[i];
                auto type = uop.type;
                layout.memory_count += type == trace::MicroOp::Type::LOAD || type == trace::MicroOp::Type::STORE;
                const bool last = i + 1 == path.uops.size();
                if (last && info.branch) type = trace::MicroOp::Type::BRANCH;
                bind(word, uop.srcs, srcs);
                bind(word, uop.dsts, dsts);
                auto flags = uop.flags;
                flags.is_final = last;
                const ptrdiff_t index = trace::IrBuilder::append(uop.op_class, type, uop.operation, flags, srcs, dsts, uop.successors);
                if (last) {
                    if (info.paths.empty()) result->instr_idx = index;
                    layout.instr_offset = index - result->instr_idx;
                }
            }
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

} // namespace decoder::rv64gc
