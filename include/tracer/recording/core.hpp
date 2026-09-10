#ifndef TRACER_RECORDING_CORE_HPP
#define TRACER_RECORDING_CORE_HPP

#include "tracer/recording/buffer.hpp"
#include "tracer/recording/synchronization.hpp"
#include <mutex>

namespace tracer {

// One lock protects each core's recording and synchronization state; ISA-specific state adds execution snapshots.
template <class Value> struct CoreState : RecordBuffer {
    std::mutex mutex;
    SynchronizationState<Value> synchronization;
};

} // namespace tracer

#endif // TRACER_RECORDING_CORE_HPP
