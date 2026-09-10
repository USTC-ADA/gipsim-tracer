#ifndef TRACER_X86_64_SESSION_HPP
#define TRACER_X86_64_SESSION_HPP

#include "tracer/session.hpp"
#include "tracer/x86_64/state.hpp"

namespace tracer::x86_64 {

using Session = SessionState<CPUState, Instruction, DependencyValue>;
extern Session * state;
extern Lifecycle lifecycle;
extern bool installed;

CPUState & get_cpu(unsigned index);
void initialize();
void finalize();
void finish_roi();

} // namespace tracer::x86_64

#endif // TRACER_X86_64_SESSION_HPP
