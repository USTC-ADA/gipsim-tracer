#ifndef TRACER_RECORDING_PAGE_WALKS_HPP
#define TRACER_RECORDING_PAGE_WALKS_HPP
#include "common/log.hpp"
#include "trace/mmu.hpp"
#include <algorithm>
#include <array>
#include <unordered_map>
#include <vector>
extern "C" {
#include "qemu/qemu-plugin.h"
}
namespace tracer {
// Each core owns a read-only translation metadata dictionary. A small direct-mapped cache uses QEMU installation generations
// to avoid hashing five PTE addresses per access; reused TLB slots cannot hit an older generation.
class PageWalkRecorder {
    struct CacheEntry {
        uint64_t serial = 0;
        uint32_t path = 0;
    };
    struct Hash {
        size_t operator()(const trace::PTWPath & p) const {
            uint64_t hash = p.depth;
            for (unsigned i = 0; i < p.depth; ++i) hash = (hash ^ (p.path[i] + 0x9e37'79b9'7f4a'7c15ULL + (hash << 6) + (hash >> 2)));
            return hash;
        }
    };
    std::array<CacheEntry, 1'024> cache_{};
    struct Equal {
        bool operator()(const trace::PTWPath & a, const trace::PTWPath & b) const { return a.depth == b.depth && a.path == b.path; }
    };
    std::unordered_map<trace::PTWPath, uint32_t, Hash, Equal> ids_;
    std::vector<trace::PTWPath> paths_{ 1 }; // 0 is reserved for addresses without translation.
    // Dictionary keys retain actual root-to-leaf physical paths, keeping different address spaces distinct even with identical VAs/PAs.
    uint32_t intern_(const qemu_plugin_page_walk & raw) {
        if (!raw.depth) return 0;
        if (raw.depth > 5) LOG_FATAL("Invalid captured page walk depth {}", raw.depth);
        trace::PTWPath path{};
        path.depth = raw.depth;
        std::copy_n(raw.addresses, raw.depth, path.path.begin());
        const auto found = ids_.find(path);
        if (found != ids_.end()) return found->second;
        if (paths_.size() >= UINT32_MAX) LOG_FATAL("Page walk dictionary exceeds 32-bit identifiers");
        const auto id = uint32_t(paths_.size());
        ids_.emplace(path, id);
        paths_.push_back(path);
        return id;
    }

public:
    uint32_t memory(const qemu_plugin_hwaddr * address) {
        const auto serial = qemu_plugin_hwaddr_translation_id(address);
        if (!serial) return 0; // Port I/O has no address translation; MMIO still has its own valid translation.
        auto & cached = cache_[serial & (cache_.size() - 1)];
        if (cached.serial == serial) return cached.path;
        qemu_plugin_page_walk raw{};
        qemu_plugin_hwaddr_page_walk(address, &raw);
        if (qemu_plugin_hwaddr_page_shift(address) && !raw.depth) LOG_FATAL("Translated access lacks a supported stage-1 page walk");
        cached = { serial, intern_(raw) };
        return cached.path;
    }
    uint32_t fetch(unsigned cpu, uint64_t va, unsigned shift) {
        uint64_t serial;
        qemu_plugin_page_walk raw{};
        if (!qemu_plugin_vcpu_fetch_page_walk(cpu, va, &serial, &raw)) LOG_FATAL("Cannot capture fetch page walk at {:#x}", va);
        if (shift && !raw.depth) LOG_FATAL("Translated fetch lacks a supported stage-1 page walk");
        auto & cached = cache_[serial & (cache_.size() - 1)];
        if (cached.serial == serial) return cached.path;
        cached = { serial, intern_(raw) };
        return cached.path;
    }
    const auto & paths() const { return paths_; }
};
} // namespace tracer
#endif
