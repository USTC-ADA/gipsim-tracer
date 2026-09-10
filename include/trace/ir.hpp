#ifndef TRACE_IR_HPP
#define TRACE_IR_HPP

#include "common/enum.hpp"
#include "common/pointer.hpp"
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <memory>
#include <ranges>
#include <span>
#include <vector>

namespace trace {

/**
 * @brief A micro-op description with trailing info.
 *
 * | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | A | B | C | D | E | F | (bit)
 * |           op class            | type      | cache maint flags |
 * |IF |SB |SA |RB |WB |NS |SQ |__R|        src end offset         |
 * |        dest end offset        |        succ end offset        |
 * |      source register idx      | ...
 * |   destination register idx    | ...
 * |       successor offset        | ...
 */
class MicroOp {
    friend class IrBuilder;

public:
    struct Type : common::EnumBase<uint8_t> {
        INIT_ENUM;

        ADD_ENUM_VALUE(TRIVIAL, 0);
        ADD_ENUM_VALUE(BRANCH, 1);
        ADD_ENUM_VALUE(LOAD, 2);
        ADD_ENUM_VALUE(STORE, 3);
        ADD_ENUM_VALUE(TRANSLATE, 4);
        ADD_ENUM_VALUE(CACHE_MAINTAIN, 5);
        ADD_ENUM_VALUE(_COUNT, 6);
    };

    struct CacheMaintFlags : common::EnumBase<uint8_t> {
        INIT_ENUM;

        ADD_ENUM_VALUE(NONE, 0);

        ADD_ENUM_VALUE(CLEAN, 1);
        ADD_ENUM_VALUE(INVALIDATE, 2);
        ADD_ENUM_VALUE(STOP_AT_POU, 4);
    };

    struct Flags {
        uint8_t is_final : 1;
        uint8_t serialize_before : 1;
        uint8_t serialize_after : 1;
        uint8_t read_barrier : 1;
        uint8_t write_barrier : 1;
        uint8_t non_speculative : 1;
        uint8_t squash_after : 1;
        uint8_t __reserved : 1 = 0;
    };

private:
    // corresponding to gem5 OpClass, determining execution port using
    uint8_t op_class_;

    // uop type, determining simulation control flow
    Type::underlying_t type_ : 3;
    // cache maintenance flags
    CacheMaintFlags::underlying_t cache_maint_flags_ : 5;

    // flags
    Flags flags_;

    // trailing info layout
    // <micro-op> [<source-register> ...] [<destination-register> ...] [<successor-register> ...]
    uint8_t src_end_offset_;
    uint8_t dest_end_offset_;
    uint8_t succ_end_offset_;

private:
    MicroOp(uint8_t op_class, Type type, CacheMaintFlags cache_maint_flags, Flags flags, std::span<const uint8_t> src_span, std::span<const uint8_t> dest_span,
            std::span<const uint8_t> succ_span)
        : op_class_(op_class),
          type_(type),
          cache_maint_flags_(cache_maint_flags),
          flags_(flags),
          src_end_offset_(sizeof(MicroOp) + std::ranges::size(src_span)),
          dest_end_offset_(src_end_offset_ + std::ranges::size(dest_span)),
          succ_end_offset_(dest_end_offset_ + std::ranges::size(succ_span)) {
        std::ranges::copy(src_span, common::offset_as<uint8_t>(this, sizeof(MicroOp)));
        std::ranges::copy(dest_span, common::offset_as<uint8_t>(this, src_end_offset_));
        std::ranges::copy(succ_span, common::offset_as<uint8_t>(this, dest_end_offset_));
    }
    MicroOp(const MicroOp &) = delete;
    MicroOp(MicroOp &&) = delete;
    MicroOp & operator=(const MicroOp &) = delete;
    MicroOp & operator=(MicroOp &&) = delete;
    ~MicroOp() = default;

    static size_t precompute_size(std::span<const uint8_t> src_span, std::span<const uint8_t> dest_span, std::span<const uint8_t> succ_span) {
        return
            // not aligned in fact
            common::alignup_to<alignof(MicroOp)>(
                // size of structure itself
                sizeof(MicroOp) +
                // source register number
                std::ranges::size(src_span) +
                // destination register number
                std::ranges::size(dest_span) +
                // dependent micro op number
                std::ranges::size(succ_span));
    }

public:
    uint8_t op_class() const noexcept { return op_class_; }

    std::span<const uint8_t> src_regs() const noexcept {
        return { common::offset_as<uint8_t>(this, sizeof(MicroOp)), common::offset_as<uint8_t>(this, src_end_offset_) };
    }
    std::span<const uint8_t> dest_regs() const noexcept {
        return { common::offset_as<uint8_t>(this, src_end_offset_), common::offset_as<uint8_t>(this, dest_end_offset_) };
    }
    std::span<const uint8_t> successors() const noexcept {
        return { common::offset_as<uint8_t>(this, dest_end_offset_), common::offset_as<uint8_t>(this, succ_end_offset_) };
    }

    Type type() const noexcept { return type_; }
    CacheMaintFlags cache_maint_flags() const noexcept { return cache_maint_flags_; }
    Flags flags() const noexcept { return flags_; }

    const MicroOp * next() const noexcept { return flags_.is_final ? nullptr : common::offset_as<const MicroOp>(this, succ_end_offset_); }

    size_t storage_size() const noexcept { return common::alignup_to<alignof(MicroOp)>(succ_end_offset_); }
};
static_assert(sizeof(MicroOp) == 6);

/**
 * @brief Builder for instruction records. Every instruction is a chain of
 * multiple micro_ops. Appending the final micro-op returns the instruction index.
 *
 */
class IrBuilder {
private:
    struct BuilderState {
        constexpr static size_t buffer_size_ = 65'536;

        struct UsedBuffer {
            std::unique_ptr<std::byte[]> buffer;
            ptrdiff_t used;
        };
        std::vector<UsedBuffer> used_buffer_list = {};

        struct UsingBuffer {
            std::unique_ptr<std::byte[]> buffer = std::make_unique<std::byte[]>(buffer_size_);
            std::byte * begin = buffer.get();
            std::byte * current = begin;
            std::byte * end = begin + buffer_size_;

            operator UsedBuffer() && noexcept { return UsedBuffer{ .buffer = std::move(buffer), .used = current - begin }; }
        };
        UsingBuffer current_buffer = {};
        UsingBuffer temp_buffer = {};

        struct ContentLess {
            bool operator()(std::span<const std::byte> lhs, std::span<const std::byte> rhs) const {
                return std::lexicographical_compare(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
            }
        };
        std::map<std::span<std::byte>, size_t, ContentLess> index_lut = {};
        std::vector<const MicroOp *> instr_list = {};
    };

    inline static BuilderState * state_ptr_ = nullptr;


public:
    inline static void initialize() {
        if (state_ptr_) return;
        state_ptr_ = new BuilderState();
    }

    inline static void finalize() {
        if (!state_ptr_) return;
        delete state_ptr_;
        state_ptr_ = nullptr;
    }

    inline static size_t append(uint8_t op_class, MicroOp::Type type, MicroOp::CacheMaintFlags cache_maint_flags, MicroOp::Flags flags,
                                std::span<const uint8_t> src_span, std::span<const uint8_t> dest_span, std::span<const uint8_t> succ_span) {
        // assert no instruction can fill temporary buffer
        size_t temp_buffer_left = state_ptr_->temp_buffer.end - common::alignup_to<alignof(MicroOp)>(state_ptr_->temp_buffer.current);
        size_t storage_size = MicroOp::precompute_size(src_span, dest_span, succ_span);
        assert(temp_buffer_left >= storage_size);

        state_ptr_->temp_buffer.current = common::alignup_to<alignof(MicroOp)>(state_ptr_->temp_buffer.current);
        auto new_micro_op = new (state_ptr_->temp_buffer.current) MicroOp(op_class, type, cache_maint_flags, flags, src_span, dest_span, succ_span);
        state_ptr_->temp_buffer.current += new_micro_op->storage_size();

        if (!flags.is_final) { return std::numeric_limits<size_t>::max(); }

        // else: need to commit, if same instruction exists
        if (auto it = state_ptr_->index_lut.find(std::span{ state_ptr_->temp_buffer.begin, state_ptr_->temp_buffer.current });
            it != state_ptr_->index_lut.end()) {
            // reusable decode result exists
            state_ptr_->temp_buffer.current = state_ptr_->temp_buffer.begin;
            return it->second;
        }

        // else: need to construct new instruction
        auto instr_size = state_ptr_->temp_buffer.current - state_ptr_->temp_buffer.begin;
        state_ptr_->current_buffer.current = common::alignup_to<alignof(MicroOp)>(state_ptr_->current_buffer.current);
        if (state_ptr_->current_buffer.end - state_ptr_->current_buffer.current < instr_size) {
            state_ptr_->used_buffer_list.emplace_back(std::move(state_ptr_->current_buffer));
            state_ptr_->current_buffer = BuilderState::UsingBuffer();
        }
        std::copy(state_ptr_->temp_buffer.begin, state_ptr_->temp_buffer.current, state_ptr_->current_buffer.current);

        auto index = state_ptr_->index_lut.size();
        state_ptr_->index_lut.insert({ std::span(state_ptr_->current_buffer.current, instr_size), index });
        state_ptr_->instr_list.push_back(common::offset_as<MicroOp>(state_ptr_->current_buffer.current));

        state_ptr_->current_buffer.current += instr_size;

        state_ptr_->temp_buffer.current = state_ptr_->temp_buffer.begin;
        return index;
    }

    inline static const std::vector<const MicroOp *> & instr_list() { return state_ptr_->instr_list; }
};

} // namespace trace

#endif // TRACE_IR_HPP
