#ifndef TRACER_X86_64_STATE_HPP
#define TRACER_X86_64_STATE_HPP

#include "decoder/x86_64/decoder.hpp"
#include "tracer/instruction_site.hpp"
#include "tracer/recording/core.hpp"
#include "tracer/recording/page_walks.hpp"
#include <array>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

extern "C" {
#include "qemu/qemu-plugin.h"
}

namespace tracer::x86_64 {

using Instruction = InstructionSite<decoder::x86_64::DecodeResult>;
using DependencyValue = tracer::DependencyValue<64>;

struct PageAccess {
    uint64_t vaddr, paddr;
    unsigned page_shift, kind;
    bool global = false;
    uint32_t page_walk = 0;
};

// 256-byte alignment isolates execution and recording state between cores.
struct alignas(256) CPUState : CoreState<DependencyValue> {
    // ---- Per-core lifecycle and current execution ----
    // mutex coordinates only this core's callbacks and ROI finalization; null dynamic.info means no execution awaits retirement.
    bool initialized = false;

    decoder::x86_64::InstrDynamicInfo dynamic{};

    // Return the execution snapshot awaiting retirement; null info denotes no valid current execution.
    decoder::x86_64::InstrDynamicInfo * pending() { return dynamic.info ? &dynamic : nullptr; }

    // Dynamic entry VA of the current TB; combined with the instruction's TB offset, it determines the execution PC.
    uint64_t tb_vaddr = 0;

    // Commit translation metadata with this execution; exceptions discard unretired capture results.
    PageWalkRecorder page_walks;
    uint32_t fetch_page_walk = 0;
    std::vector<PageAccess> pending_page_accesses;
    bool fetch_page_valid = false;
    uint64_t fetch_vpage = 0;
    uint64_t fetch_ppage = 0;
    unsigned fetch_page_shift = 0;
    bool fetch_page_global = false;

    // ---- QEMU register access ----
    // Resolve handles during initialization; at execution, read only registers required by the capture plan.
    struct qemu_plugin_register * pc_register = nullptr;
    struct qemu_plugin_register * gpr_registers[16]{};
    struct qemu_plugin_register * segment_registers[6]{};
    struct qemu_plugin_register * efer_register = nullptr;

    // Fixed caller-owned buffer; each read's span remains valid until the next read.
    std::array<uint8_t, 256> register_bytes{};

    // ---- Cross-iteration/cross-instruction x86 state ----
    // continuing distinguishes first/subsequent iterations; suppress_* marks empty completion callbacks after the final REP iteration.
    bool repeat_continuing = false;
    bool suppress_repeat_empty = false;
    uint64_t suppress_repeat_pc = 0;

    // Address of the most recently retired MONITOR, used as the access location for subsequent MWAIT.
    uint64_t x86_monitor_vaddr = 0;
    bool x86_monitor_valid = false;

    // Last XCR0 value observed at successful XSETBV/XGETBV retirement.
    std::optional<uint64_t> xcr0;

    void cancel_iteration() {
        repeat_continuing = false;
        suppress_repeat_empty = false;
    }
    void begin_execution(const decoder::x86_64::DecodeResult * info, uint64_t ppc) {
        if (suppress_repeat_empty && (!info->static_info.special().repeat_string || ppc != suppress_repeat_pc)) cancel_iteration();
        if (const auto * current = pending(); current && current->info->static_info.special().repeat_string) cancel_iteration();
    }
    void cancel_pending() {
        mmu_events.cancel_pending();
        if (pending()) {
            auto memory = std::move(dynamic.memory);
            memory.clear();
            pending_page_accesses.clear();
            dynamic = {};
            dynamic.memory = std::move(memory);
        }
    }
};

} // namespace tracer::x86_64

#endif // TRACER_X86_64_STATE_HPP
