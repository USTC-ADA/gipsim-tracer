#ifndef OUTPUT_TRACE_WRITER_HPP
#define OUTPUT_TRACE_WRITER_HPP

#include "trace/branch.hpp"
#include "trace/checkpoint.hpp"
#include "trace/instr.hpp"
#include "trace/ir.hpp"
#include "trace/memory_access.hpp"
#include "trace/mmu.hpp"
#include <concepts>
#include <cstddef>
#include <span>
#include <string_view>

namespace output {

struct TraceBatch {
    // instr
    std::span<const trace::Instr> instr;
    std::span<const trace::InstrVPageUpdate> instr_v_page_update;
    std::span<const trace::InstrPTWUpdate> instr_ptw_update;
    std::span<const trace::InstrCrossExtraPTW> instr_cross_extra_ptw;

    // memory access
    std::span<const trace::AccessInfo> access_info;
    std::span<const trace::PTW> ptw;
    std::span<const trace::CrossExtraPTW> cross_extra_ptw;

    // mmu event
    std::span<const trace::MMUEvent> mmu_event;

    // branch
    std::span<const trace::BrTarget> br_target;

    // checkpoint
    std::span<const trace::PeriodicCheckpoint> periodic_checkpoint;
};

template <typename T>
concept trace_writer =
    requires (T & trace_writer, std::string_view path, size_t num_cores, size_t core_idx, TraceBatch trace_batch, std::span<const trace::MicroOp * const> ir,
              std::span<const trace::PTWPath> ptw_path, std::span<const trace::DependencyCheckpoint> dependency_checkpoint) {
        { T::initialize(path, num_cores) } -> std::same_as<void>;
        { T::finalize() } -> std::same_as<void>;

        { T::append(core_idx, trace_batch) } -> std::same_as<void>;
        // dump_* must be called manually before finalize
        { T::dump_ir(ir) } -> std::same_as<void>;
        { T::dump_ptw_path(core_idx, ptw_path) } -> std::same_as<void>;
        { T::dump_dependency_checkpoint(core_idx, dependency_checkpoint) } -> std::same_as<void>;
    };

} // namespace output

#endif // OUTPUT_TRACE_WRITER_HPP
