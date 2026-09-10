#ifndef TRACER_RECORDING_MMU_HPP
#define TRACER_RECORDING_MMU_HPP

#include "trace/mmu.hpp"
#include <span>
#include <vector>
extern "C" {
#include "qemu/qemu-plugin.h"
}

namespace tracer {

// Publish local invalidations only after retirement; remote notifications already occur at the target core's execution boundary.
class MmuEvents {
    std::vector<trace::MMUEvent> pending_, committed_;

public:
    void notify(uint32_t flags, uint64_t va, uint64_t position) {
        trace::MMUEvent event{ position,
                               (flags & QEMU_PLUGIN_TLB_PAGE) ? va & ~uint64_t{ 4'095 } : 0,
                               !(flags & QEMU_PLUGIN_TLB_PAGE),
                               bool(flags & QEMU_PLUGIN_TLB_GLOBAL) };
        if (flags & QEMU_PLUGIN_TLB_REMOTE) committed_.push_back(event);
        else pending_.push_back(event);
    }
    bool commit(uint64_t next_instruction) {
        const bool changed = !pending_.empty();
        for (const auto & event : pending_) committed_.emplace_back(next_instruction, event.v_page_base(), event.clear_all(), event.include_global());
        pending_.clear();
        return changed;
    }
    void cancel_pending() { pending_.clear(); }
    std::span<const trace::MMUEvent> committed() const { return committed_; }
    void clear_committed() { committed_.clear(); }
};

} // namespace tracer
#endif
