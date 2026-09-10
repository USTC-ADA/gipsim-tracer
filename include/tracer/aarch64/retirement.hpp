#ifndef TRACER_AARCH64_RETIREMENT_HPP
#define TRACER_AARCH64_RETIREMENT_HPP

namespace tracer::aarch64 {

void vcpu_instruction_retire(unsigned index, void * userdata);

} // namespace tracer::aarch64

#endif // TRACER_AARCH64_RETIREMENT_HPP
