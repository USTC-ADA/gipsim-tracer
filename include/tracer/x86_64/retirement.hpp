#ifndef TRACER_X86_64_RETIREMENT_HPP
#define TRACER_X86_64_RETIREMENT_HPP

namespace tracer::x86_64 {

void vcpu_instruction_retire(unsigned index, void * userdata);
void vcpu_simple_retire(unsigned index, void * userdata);
void vcpu_xcr0_retire(unsigned index, void * userdata);

} // namespace tracer::x86_64

#endif // TRACER_X86_64_RETIREMENT_HPP
