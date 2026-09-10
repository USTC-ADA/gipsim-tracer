#ifndef TRACER_AARCH64_STATE_HPP
#define TRACER_AARCH64_STATE_HPP

#include "decoder/aarch64/decoder.hpp"
#include "tracer/instruction_site.hpp"
#include "tracer/recording/core.hpp"
#include "tracer/recording/page_walks.hpp"
#include <array>
#include <cstdint>

extern "C" {
#include "qemu/qemu-plugin.h"
}

namespace tracer::aarch64 {

using Instruction = InstructionSite<decoder::aarch64::DecodeResult>;
using DependencyValue = tracer::DependencyValue<64>;

// 256-byte alignment isolates execution and recording state between cores.
struct alignas(256) CPUState : CoreState<DependencyValue> {
    bool initialized = false;
    PageWalkRecorder page_walks;
    uint32_t fetch_page_walk = 0;
    decoder::aarch64::InstrDynamicInfo dynamic;

    // The TB's actual VA is used only for PC-relative prefetching; output fetch addresses still use QEMU-provided PAs.
    uint64_t tb_vaddr = 0;
    uint64_t fetch_page = 0;
    uint8_t fetch_page_size = 0;
    bool fetch_page_valid = false;
    qemu_plugin_register * pc = nullptr;
    std::array<qemu_plugin_register *, 32> gprs{};

    // Not all valid ARM configurations support SVE/SME; require these handles only when the corresponding instructions execute.
    qemu_plugin_register * vector_granules = nullptr;
    std::array<qemu_plugin_register *, 16> predicates{};
    std::array<uint8_t, 256> register_bytes{};

    // Cancel unretired execution and local MMU notifications together; retain container capacity for the next execution.
    void cancel_pending() {
        mmu_events.cancel_pending();
        dynamic.info = nullptr;
        dynamic.memory.clear();
    }
};

} // namespace tracer::aarch64

#endif // TRACER_AARCH64_STATE_HPP
