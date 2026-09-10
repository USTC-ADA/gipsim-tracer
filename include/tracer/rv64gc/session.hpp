#ifndef TRACER_RV64GC_SESSION_HPP
#define TRACER_RV64GC_SESSION_HPP

#include "tracer/rv64gc/state.hpp"
#include "tracer/session.hpp"

namespace tracer::rv64gc {

using Session = SessionState<CPUState, Instruction, DependencyValue>;
extern Session * state;
extern Lifecycle lifecycle;

CPUState & get_cpu(unsigned index);
void initialize();
void finalize();
void finish_roi();

} // namespace tracer::rv64gc

#endif // TRACER_RV64GC_SESSION_HPP
