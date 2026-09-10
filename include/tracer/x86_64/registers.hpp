#ifndef TRACER_X86_64_REGISTERS_HPP
#define TRACER_X86_64_REGISTERS_HPP

#include "tracer/x86_64/state.hpp"
#include <span>

namespace tracer::x86_64 {

void init_registers(CPUState * cpu);
std::span<const uint8_t> read_register_bytes(CPUState * cpu, qemu_plugin_register * reg);
uint64_t read_register(CPUState * cpu, qemu_plugin_register * reg);
void capture_before(CPUState * cpu, decoder::x86_64::InstrDynamicInfo * pending);
void capture_after(CPUState * cpu, decoder::x86_64::InstrDynamicInfo * pending);

} // namespace tracer::x86_64

#endif // TRACER_X86_64_REGISTERS_HPP
