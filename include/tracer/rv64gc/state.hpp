#ifndef TRACER_RV64GC_STATE_HPP
#define TRACER_RV64GC_STATE_HPP

#include "decoder/rv64gc/decoder.hpp"
#include "tracer/instruction_site.hpp"
#include "tracer/recording/core.hpp"
#include "tracer/recording/page_walks.hpp"
#include <cstdint>

extern "C" {
#include "qemu/qemu-plugin.h"
}

namespace tracer::rv64gc {

using Instruction = InstructionSite<decoder::rv64gc::DecodeResult>;
using DependencyValue = tracer::DependencyValue<8>;

// 256-byte alignment isolates execution and recording state between cores.
struct alignas(256) CPUState : CoreState<DependencyValue> {
    PageWalkRecorder page_walks;
    uint32_t fetch_page_walk = 0, next_fetch_page_walk = 0;
    decoder::rv64gc::InstrDynamicInfo dynamic;
    qemu_plugin_register * pc = nullptr;
    uint64_t tb_vaddr = 0;
    // Cache the actual translation granularity of this TB's current base page; 0 denotes unpaged accesses such as M-mode.
    uint64_t fetch_page = 0;
    uint8_t fetch_page_size = 0;
    bool fetch_page_valid = false;
    uint8_t next_fetch_page_size = 0;
    uint64_t next_fetch_page_pa = 0;

    // Cancel unretired execution and local MMU notifications together; retain container capacity for the next execution.
    void cancel_pending() {
        mmu_events.cancel_pending();
        dynamic.info = nullptr;
        dynamic.memory.clear();
    }
};

} // namespace tracer::rv64gc

#endif // TRACER_RV64GC_STATE_HPP
