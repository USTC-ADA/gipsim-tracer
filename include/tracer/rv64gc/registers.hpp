#ifndef TRACER_RV64GC_REGISTERS_HPP
#define TRACER_RV64GC_REGISTERS_HPP

#include "tracer/rv64gc/state.hpp"

namespace tracer::rv64gc {

void initialize_registers(CPUState & cpu);
void capture_tb_pc(CPUState & cpu);

} // namespace tracer::rv64gc

#endif // TRACER_RV64GC_REGISTERS_HPP
