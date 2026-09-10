#ifndef TRACER_AARCH64_SESSION_HPP
#define TRACER_AARCH64_SESSION_HPP

#include "tracer/aarch64/state.hpp"
#include "tracer/session.hpp"

namespace tracer::aarch64 {

using Session = SessionState<CPUState, Instruction, DependencyValue>;
extern Session * state;
extern Lifecycle lifecycle;

CPUState & get_cpu(unsigned index);
void initialize();
void finalize();
void finish_roi();

} // namespace tracer::aarch64

#endif // TRACER_AARCH64_SESSION_HPP
