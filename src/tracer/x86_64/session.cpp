/* x86 session lifecycle and ROI finalization coordinated in lock order. */
#include "tracer/x86_64/session.hpp"

namespace tracer::x86_64 {

Session * state = nullptr;
Lifecycle lifecycle = Lifecycle::Uninitialized;
bool installed = false;

// Initialize resources before decoding or callbacks use them; repeated calls retain existing objects.
void initialize() {
    if (lifecycle != Lifecycle::Uninitialized) return;
    common::Logger::initialize();
    trace::IrBuilder::initialize();
    lifecycle = Lifecycle::Ready;
}

CPUState & get_cpu(unsigned index) {
    if (index >= state->cpus.size() || !state->cpus[index]) state->logger.fatal("callback for an uninitialized vCPU");
    return *state->cpus[index];
}

/* Coordinate cross-core finalization: serialize finalization, lock cores by index, then acquire the decoder lock.
 * If any branch awaits its actual successor fetch, release these locks and return; a later fetch callback retries. */
void finish_roi() {
    if (!state->closing.load() || state->finalized.load()) return;
    std::lock_guard<std::mutex> finish_guard(state->finish_mutex);
    if (state->finalized.load()) return;
    std::vector<std::unique_lock<std::mutex>> owners;
    for (size_t core = 0; core < state->cpus.size(); ++core) owners.emplace_back(get_cpu(core).mutex);
    // Recording is closed: discard unretired pending state, but preserve target slots for committed branches awaiting a fetch.
    for (auto & core : state->cpus) {
        core->cancel_pending();
        core->cancel_iteration();
    }
    for (size_t core = 0; core < state->cpus.size(); ++core) {
        CPUState * cpu = &get_cpu(core);
        if (cpu->pending_branch) return; // The successor fetch callback will retry finalization.
    }
    for (size_t core = 0; core < state->cpus.size(); ++core) state->publish(core, get_cpu(core));
    // Pause translation-time dictionary appends while output reads the IR dictionary.
    {
        std::lock_guard<std::mutex> decoder_guard(state->decoder_mutex);
        state->output();
    }
    owners.clear();
    qemu_plugin_request_shutdown();
}

// After callbacks stop, output and destroy the session before releasing IR and logging; repeated calls do not finalize again.
void finalize() {
    if (lifecycle != Lifecycle::Ready) return;
    if (state) {
        std::unique_ptr<Session> session(state);
        std::lock_guard<std::mutex> guard(session->decoder_mutex);
        if (session->active) state->logger.fatal("QEMU exited before workend");
        state->output();
        state = nullptr;
    }
    trace::IrBuilder::finalize();
    common::Logger::finalize();
    lifecycle = Lifecycle::Finalized;
}

} // namespace tracer::x86_64
