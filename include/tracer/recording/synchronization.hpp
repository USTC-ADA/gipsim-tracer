#ifndef TRACER_RECORDING_SYNCHRONIZATION_HPP
#define TRACER_RECORDING_SYNCHRONIZATION_HPP

#include "common/circular_queue.hpp"
#include "tracer/recording/buffer.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstring>
#include <mutex>
#include <optional>
#include <unordered_map>

namespace tracer {

// Retain only transaction snapshots needed for synchronization matching; RV64 uses an 8B value window, while other ISAs support 64B masks.
template <size_t Capacity> struct DependencyValue {
    uint64_t pa = 0;
    unsigned size = 0;
    uint64_t mask = 0;
    std::array<uint8_t, Capacity> bytes{};

    template <class Access> static DependencyValue capture(const Access & access, bool written) {
        assert(access.size <= Capacity && (written ? access.written_value_valid : access.value_valid));
        DependencyValue value;
        value.pa = access.pa;
        value.size = access.size;
        const uint64_t full = access.size == 64 ? UINT64_MAX : (uint64_t{ 1 } << access.size) - 1;
        value.mask = access.byte_enable_valid ? access.byte_enable & full : full;
        std::memcpy(value.bytes.data(), written ? access.written_value : access.value, access.size);
        return value;
    }

    bool matches(const DependencyValue & acquire) const {
        if (pa != acquire.pa) return false;
        const auto overlap = mask & acquire.mask;
        if (!overlap) return false;
        for (unsigned i = 0; i < std::min(size, acquire.size); ++i)
            if ((overlap & (uint64_t{ 1 } << i)) && bytes[i] != acquire.bytes[i]) return false;
        return true;
    }
};

// Contiguous 8B windows need no mask, preserving the original copy and comparison cost for small accesses.
template <> struct DependencyValue<8> {
    uint64_t pa = 0;
    unsigned size = 0;
    std::array<uint8_t, 8> bytes{};

    template <class Access> static DependencyValue capture(const Access & access, bool written) {
        assert(access.size <= 8 && (written ? access.written_value_valid : access.value_valid));
        DependencyValue value;
        value.pa = access.pa;
        value.size = access.size;
        std::memcpy(value.bytes.data(), written ? access.written_value : access.value, access.size);
        return value;
    }
    bool matches(const DependencyValue & acquire) const {
        return pa == acquire.pa && std::memcmp(bytes.data(), acquire.bytes.data(), std::min(size, acquire.size)) == 0;
    }
};

// A pending load survives ordinary computation/writes; acquire consumes it, and the next ordinary load replaces it.
template <class Value> struct SynchronizationState {
    bool release_barrier = false;
    std::optional<Value> pending_load;
};

// The session shares retired releases. Hold one lock across matching and publication so neither crosses the other's retirement boundary.
template <class Value> class SynchronizationTracker {
    struct Release {
        Value value;
        unsigned core;
        size_t checkpoint;
    };
    static constexpr size_t HistorySize = 4;
    std::unordered_map<uint64_t, common::CircularQueue<Release>> releases_;
    std::mutex mutex_;

    void match(RecordBuffer & flow, const Value & acquire) {
        const auto found = releases_.find(acquire.pa);
        if (found == releases_.end()) return;
        for (auto it = found->second.rbegin(); it != found->second.rend(); ++it) {
            if (!it->value.matches(acquire)) continue;
            const auto before = flow.position();
            // A standalone acquire barrier constrains only following instructions; do not insert it retroactively before the old load.
            flow.dependencies.push_back({
                { before.idx.instr, before.idx.mem_acc, before.idx.br_target },
                { true, 0, static_cast<uint16_t>(it->core), static_cast<uint32_t>(it->checkpoint) }
            });
            break;
        }
    }

public:
    // The caller holds the returned lock through finish_retirement; ordinary instructions do not acquire the global lock.
    template <class Access>
    std::unique_lock<std::mutex> begin_retirement(bool acquire, bool release, const SynchronizationState<Value> & state, RecordBuffer & flow,
                                                  const Access * load) {
        std::unique_lock<std::mutex> guard(mutex_, std::defer_lock);
        if (acquire || release || state.release_barrier) guard.lock();
        if (acquire) {
            if (load) match(flow, Value::capture(*load, false));
            else if (state.pending_load) match(flow, *state.pending_load);
        }
        return guard;
    }

    // The instruction and its address streams are fully appended before this call; release references the post-store checkpoint, and atomics publish write values.
    template <class Access>
    void finish_retirement(unsigned core, bool acquire, bool release, SynchronizationState<Value> & state, RecordBuffer & flow, const Access * load,
                           const Access * store, bool atomic_store) {
        if (release && !store) state.release_barrier = true;
        if (store && (release || state.release_barrier)) {
            const auto value = Value::capture(*store, atomic_store);
            const auto after = flow.position();
            const auto checkpoint = flow.dependencies.size();
            flow.dependencies.push_back({
                { after.idx.instr, after.idx.mem_acc, after.idx.br_target },
                {}
            });
            auto & history = releases_.try_emplace(value.pa, HistorySize).first->second;
            history.push(Release{ value, core, checkpoint });
            state.release_barrier = false;
        }
        if (acquire) state.pending_load.reset();
        else if (load) state.pending_load = Value::capture(*load, false);
    }
};

} // namespace tracer

#endif // TRACER_RECORDING_SYNCHRONIZATION_HPP
