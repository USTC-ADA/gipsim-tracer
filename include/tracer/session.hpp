#ifndef TRACER_SESSION_HPP
#define TRACER_SESSION_HPP

#include "common/log.hpp"
#include "tracer/recording/finalize.hpp"
#include "tracer/recording/synchronization.hpp"
#include <atomic>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace tracer {

inline constexpr uint64_t InstructionBatchSize = 1'000;
enum class Lifecycle { Uninitialized, Ready, Finalized };

// The session owns per-core state and stable translation locations, managing ROI, batch counts, and final output.
// Each ISA wires callbacks and cancels its own execution snapshots; record formats and commit boundaries are not reinterpreted here.
template <class Core, class Instruction, class Value> struct SessionState {
    std::remove_reference_t<decltype(common::Logger::get())> logger;
    std::vector<std::unique_ptr<Core>> cpus;
    std::deque<Instruction> instructions;
    std::mutex decoder_mutex;
    std::atomic<bool> started{ false }, active{ false }, closing{ false }, finalized{ false };
    std::mutex finish_mutex, batch_mutex;
    std::string trace_path;
    uint64_t max_instructions = 0, sequence = 0;
    SynchronizationTracker<Value> synchronization;

    explicit SessionState(std::string_view name) : logger(name) {}

    void start() {
        std::lock_guard<std::mutex> guard(batch_mutex);
        if (started) return;
        output::BinaryWriter::initialize(trace_path, cpus.size());
        started = true;
        active = true;
    }

    void close() {
        closing = true;
        active = false;
    }

    // The caller holds this core's lock; file writes occur outside the global counter lock.
    void publish(unsigned index, Core & core) {
        {
            std::lock_guard<std::mutex> guard(batch_mutex);
            sequence += core.instructions.size();
            if (max_instructions && sequence >= max_instructions) close();
        }
        core.flush(index);
    }

    // The caller has stopped appending and protected the IR dictionary; dump dictionaries only after dependency endpoints are finalized.
    void output() {
        if (!started || finalized) return;
        std::vector<CoreOutput> cores;
        cores.reserve(cpus.size());
        for (const auto & cpu : cpus) cores.push_back({ cpu.get(), &cpu->page_walks });
        finalize_trace(cores);
        finalized = true;
    }
};

} // namespace tracer

#endif // TRACER_SESSION_HPP
