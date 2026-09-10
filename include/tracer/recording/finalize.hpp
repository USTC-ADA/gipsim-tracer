#ifndef TRACER_RECORDING_FINALIZE_HPP
#define TRACER_RECORDING_FINALIZE_HPP

#include "tracer/recording/buffer.hpp"
#include "tracer/recording/page_walks.hpp"
#include <limits>

namespace tracer {

struct CoreOutput {
    RecordBuffer * records;
    const PageWalkRecorder * paths;
};

// Preserve start/end positions and both cross-core dependency endpoints, compact checkpoints, and adjust from references.
inline void finalize_dependencies(std::span<const CoreOutput> cores) {
    constexpr size_t removed = std::numeric_limits<size_t>::max();
    std::vector<std::vector<size_t>> mappings(cores.size());
    for (size_t core = 0; core < cores.size(); ++core) {
        auto & records = *cores[core].records;
        if (records.pending_branch) LOG_FATAL("Trace ended without a retired branch next fetch");
        const auto end = records.position();
        if (end.idx.instr % 1'000) records.periods.push_back(end);
        records.dependencies.push_back({
            { end.idx.instr, end.idx.mem_acc, end.idx.br_target },
            {}
        });
        mappings[core].assign(records.dependencies.size(), removed);
        mappings[core].front() = mappings[core].back() = 0;
    }
    for (size_t core = 0; core < cores.size(); ++core) {
        auto & checkpoints = cores[core].records->dependencies;
        for (size_t index = 0; index < checkpoints.size(); ++index) {
            auto & from = checkpoints[index].from;
            if (from.valid && from.core_idx == core) from = {};
            if (from.valid) {
                mappings[core][index] = 0;
                mappings[from.core_idx][from.checkpoint_idx] = 0;
            }
        }
    }
    for (auto & mapping : mappings) {
        size_t next = 0;
        for (auto & index : mapping)
            if (index != removed) index = next++;
    }
    for (size_t core = 0; core < cores.size(); ++core) {
        auto & checkpoints = cores[core].records->dependencies;
        size_t next = 0;
        for (size_t index = 0; index < checkpoints.size(); ++index) {
            if (mappings[core][index] == removed) continue;
            auto checkpoint = checkpoints[index];
            if (checkpoint.from.valid) checkpoint.from.checkpoint_idx = mappings[checkpoint.from.core_idx][checkpoint.from.checkpoint_idx];
            checkpoints[next++] = checkpoint;
        }
        checkpoints.resize(next);
    }
}

inline void finalize_trace(std::span<const CoreOutput> cores) {
    finalize_dependencies(cores);
    output::BinaryWriter::dump_ir(trace::IrBuilder::instr_list());
    for (size_t core = 0; core < cores.size(); ++core) {
        cores[core].records->flush(core);
        output::BinaryWriter::dump_dependency_checkpoint(core, cores[core].records->dependencies);
        output::BinaryWriter::dump_ptw_path(core, cores[core].paths->paths());
    }
    output::BinaryWriter::finalize();
}

} // namespace tracer
#endif
