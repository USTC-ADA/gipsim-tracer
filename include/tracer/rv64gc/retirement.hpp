#ifndef TRACER_RV64GC_RETIREMENT_HPP
#define TRACER_RV64GC_RETIREMENT_HPP

namespace tracer::rv64gc {

void vcpu_instruction_retire(unsigned index, void * userdata);

} // namespace tracer::rv64gc

#endif // TRACER_RV64GC_RETIREMENT_HPP
