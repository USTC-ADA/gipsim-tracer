#ifndef TRACER_RECORDING_BUFFER_HPP
#define TRACER_RECORDING_BUFFER_HPP

#include "output/binary_writer.hpp"
#include "tracer/recording/mmu.hpp"
#include <bit>
#include <optional>
#include <vector>

namespace tracer {

inline constexpr uint8_t page_attributes(unsigned shift, bool global = false) { return uint8_t(shift) | (global ? 64 : 0); }

// All three ISAs share this retired-record buffer; sparse event state and branches awaiting targets persist across batches.
struct RecordBuffer {
    std::vector<trace::Instr> instructions;
    std::vector<trace::InstrVPageUpdate> instruction_pages;
    std::vector<trace::InstrPTWUpdate> instruction_paths;
    std::vector<trace::InstrCrossExtraPTW> instruction_crossings;
    std::vector<trace::AccessInfo> accesses;
    std::vector<trace::PTW> memory_paths;
    std::vector<trace::CrossExtraPTW> memory_crossings;
    std::vector<trace::BrTarget> branches;
    std::vector<trace::PeriodicCheckpoint> periods{ { { 0, 0, 0 } } };
    std::vector<trace::DependencyCheckpoint> dependencies{
        { { 0, 0, 0 }, {} }
    };
    trace::PeriodicCheckpoint written{};
    std::optional<size_t> pending_branch;
    MmuEvents mmu_events;

    trace::PeriodicCheckpoint position() const {
        return {
            { written.idx.instr + instructions.size(), written.idx.mem_acc + accesses.size(), written.idx.br_target + branches.size() }
        };
    }

    void instruction(uint64_t pa, uint64_t va, uint8_t size, int32_t ir, trace::Instr::BranchKind kind, uint8_t attributes, uint32_t path, uint64_t next_pa = 0,
                     uint8_t next_attributes = 0, uint32_t next_path = 0) {
        const uint64_t index = written.idx.instr + instructions.size();
        const auto shift = attributes & 63;
        const auto page_mask = ~((uint64_t{ 1 } << (shift ? shift : 12)) - 1);
        const auto base = va & page_mask;
        if (!has_page_ || base != last_page_ || attributes != last_attributes_) {
            instruction_pages.push_back({
                index,
                { base, uint64_t(shift), bool(attributes & 64) }
            });
            has_page_ = true;
            last_page_ = base;
            last_attributes_ = attributes;
        }
        if (!has_path_ || path != last_path_) {
            instruction_paths.push_back({ index, path });
            has_path_ = true;
            last_path_ = path;
        }
        if (shift && size > (uint64_t{ 1 } << shift) - (pa & ~page_mask))
            instruction_crossings.push_back({
                index,
                { next_pa & ~((uint64_t{ 1 } << (next_attributes & 63)) - 1), uint64_t(next_attributes & 63), bool(next_attributes & 64) },
                next_path
            });
        instructions.push_back({ pa, ir, size, kind });
    }

    void memory(uint64_t pa, uint64_t va, unsigned size, uint8_t attributes, uint32_t path, uint64_t next_pa = 0, uint8_t next_attributes = 0,
                uint32_t next_path = 0) {
        const auto shift = attributes & 63;
        const auto page_mask = ~((uint64_t{ 1 } << (shift ? shift : 12)) - 1);
        if (shift && size > (uint64_t{ 1 } << shift) - (pa & ~page_mask))
            memory_crossings.push_back({
                written.idx.mem_acc + accesses.size(),
                { next_pa & ~((uint64_t{ 1 } << (next_attributes & 63)) - 1), uint64_t(next_attributes & 63), bool(next_attributes & 64) },
                next_path
            });
        accesses.emplace_back(pa, va & page_mask, shift, bool(attributes & 64), std::countr_zero(size));
        memory_paths.push_back({ path });
    }

    void flush(size_t core) {
        const size_t count = pending_branch.value_or(branches.size());
        output::BinaryWriter::append(core,
                                     { instructions,
                                       instruction_pages,
                                       instruction_paths,
                                       instruction_crossings,
                                       accesses,
                                       memory_paths,
                                       memory_crossings,
                                       mmu_events.committed(),
                                       std::span(branches).first(count),
                                       periods });
        written.idx.instr += instructions.size();
        written.idx.mem_acc += accesses.size();
        written.idx.br_target += count;
        instructions.clear();
        instruction_pages.clear();
        instruction_paths.clear();
        instruction_crossings.clear();
        accesses.clear();
        memory_paths.clear();
        memory_crossings.clear();
        branches.clear();
        periods.clear();
        mmu_events.clear_committed();
        if (pending_branch) {
            pending_branch = 0;
            branches.push_back({ 0 });
        }
    }

private:
    bool has_page_ = false, has_path_ = false;
    uint64_t last_page_ = 0;
    uint8_t last_attributes_ = 0;
    uint32_t last_path_ = 0;
};

} // namespace tracer
#endif
