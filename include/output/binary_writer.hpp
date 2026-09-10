#ifndef OUTPUT_BINARY_WRITER_HPP
#define OUTPUT_BINARY_WRITER_HPP

#include "common/file.hpp"
#include "output/trace_writer.hpp"
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace output {

class BinaryWriter {
    struct alignas(256) CoreFiles {
        common::FileWriter<trace::Instr> instr;
        common::FileWriter<trace::InstrVPageUpdate> instr_v_page_update;
        common::FileWriter<trace::InstrPTWUpdate> instr_ptw_update;
        common::FileWriter<trace::InstrCrossExtraPTW> instr_cross_extra_ptw;
        common::FileWriter<trace::AccessInfo> access_info;
        common::FileWriter<trace::PTW> ptw;
        common::FileWriter<trace::CrossExtraPTW> cross_extra_ptw;
        common::FileWriter<trace::MMUEvent> mmu_event;
        common::FileWriter<trace::BrTarget> br_target;
        common::FileWriter<trace::PeriodicCheckpoint> periodic_checkpoint;

        explicit CoreFiles(const std::filesystem::path & path)
            : instr((path / "instr").string()),
              instr_v_page_update((path / "instr_vpage_update").string()),
              instr_ptw_update((path / "instr_ptw_update").string()),
              instr_cross_extra_ptw((path / "instr_cross_extra_ptw").string()),
              access_info((path / "access_info").string()),
              ptw((path / "ptw").string()),
              cross_extra_ptw((path / "cross_extra_ptw").string()),
              mmu_event((path / "mmu_event").string()),
              br_target((path / "br_target").string()),
              periodic_checkpoint((path / "periodic_checkpoint").string()) {}
    };

    struct State {
        std::filesystem::path directory;
        std::vector<CoreFiles> cores;

        State(std::string_view path, size_t num_cores) : directory(path) {
            if (!std::filesystem::create_directories(directory)) LOG_FATAL("Cannot create trace directory: {}", path);
            cores.reserve(num_cores);
            for (size_t core = 0; core < num_cores; ++core) {
                auto core_path = directory / std::to_string(core);
                std::filesystem::create_directory(core_path);
                cores.emplace_back(core_path);
            }
        }
    };
    inline static std::unique_ptr<State> state_;

public:
    static void initialize(std::string_view path, size_t num_cores) { state_ = std::make_unique<State>(path, num_cores); }

    static void append(size_t core_idx, const TraceBatch & batch) {
        auto & files = state_->cores[core_idx];
        files.instr.append(batch.instr);
        files.instr_v_page_update.append(batch.instr_v_page_update);
        files.instr_ptw_update.append(batch.instr_ptw_update);
        files.instr_cross_extra_ptw.append(batch.instr_cross_extra_ptw);
        files.access_info.append(batch.access_info);
        files.ptw.append(batch.ptw);
        files.cross_extra_ptw.append(batch.cross_extra_ptw);
        files.mmu_event.append(batch.mmu_event);
        files.br_target.append(batch.br_target);
        files.periodic_checkpoint.append(batch.periodic_checkpoint);
    }

    static void dump_ir(std::span<const trace::MicroOp * const> ir) {
        common::FileWriter<std::byte> file((state_->directory / "ir").string());
        const uint64_t count = ir.size();
        file.append(std::as_bytes(std::span(&count, 1)));
        std::vector<uint64_t> offsets;
        offsets.reserve(count);
        uint64_t offset = 0;
        for (auto * chain : ir) {
            offsets.push_back(offset);
            for (auto * op = chain; op; op = op->next()) offset += op->storage_size();
        }
        file.append(std::as_bytes(std::span(offsets)));
        for (auto * chain : ir) {
            size_t bytes = 0;
            for (auto * op = chain; op; op = op->next()) bytes += op->storage_size();
            file.append({ reinterpret_cast<const std::byte *>(chain), bytes });
        }
    }

    static void dump_ptw_path(size_t core_idx, std::span<const trace::PTWPath> paths) {
        common::FileWriter<trace::PTWPath> file((state_->directory / std::to_string(core_idx) / "ptw_path").string());
        file.append(paths);
    }

    static void dump_dependency_checkpoint(size_t core_idx, std::span<const trace::DependencyCheckpoint> checkpoints) {
        common::FileWriter<trace::DependencyCheckpoint> file((state_->directory / std::to_string(core_idx) / "dependency_checkpoint").string());
        file.append(checkpoints);
    }

    static void finalize() { state_.reset(); }
};
static_assert(trace_writer<BinaryWriter>);

} // namespace output

#endif // OUTPUT_BINARY_WRITER_HPP
