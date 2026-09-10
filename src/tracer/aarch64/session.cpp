/* Session lifecycle and ROI finalization preserving the original lock order. */
#include "tracer/aarch64/session.hpp"

namespace tracer::aarch64 {

Session * state = nullptr;
Lifecycle lifecycle = Lifecycle::Uninitialized;

CPUState & get_cpu(unsigned index) {
    if (index >= state->cpus.size()) state->logger.fatal("callback for an uninitialized vCPU");
    return *state->cpus[index];
}

// The selected ISA entry invokes lifecycle operations; repeated initialization and cleanup are idempotent.
void initialize() {
    if (lifecycle != Lifecycle::Uninitialized) return;
    common::Logger::initialize();
    trace::IrBuilder::initialize();
    state = new Session("tracer.aarch64");
    lifecycle = Lifecycle::Ready;
}

void finish_roi() {
    if (!state->closing || state->finalized) return;
    std::lock_guard<std::mutex> guard(state->finish_mutex);
    if (state->finalized) return;
    std::vector<std::unique_lock<std::mutex>> owners;
    for (auto & core : state->cpus) owners.emplace_back(core->mutex);
    for (auto & core : state->cpus) {
        core->cancel_pending();
        if (core->pending_branch) return;
    }
    for (size_t i = 0; i < state->cpus.size(); ++i) state->publish(i, *state->cpus[i]);
    {
        std::lock_guard<std::mutex> decoder_guard(state->decoder_mutex);
        state->output();
    }
    owners.clear();
    qemu_plugin_request_shutdown();
}

void finalize() {
    if (!state) return;
    if (state->active) state->logger.fatal("QEMU exited before ROI completed");
    state->output();
    delete state;
    state = nullptr;
    lifecycle = Lifecycle::Finalized;
    trace::IrBuilder::finalize();
    common::Logger::finalize();
}

} // namespace tracer::aarch64
