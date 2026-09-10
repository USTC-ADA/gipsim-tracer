#ifndef TRACER_AARCH64_REGISTERS_HPP
#define TRACER_AARCH64_REGISTERS_HPP

#include "tracer/aarch64/state.hpp"
#include <span>

namespace tracer::aarch64 {

void initialize_registers(CPUState & cpu);
void capture_tb_pc(CPUState & cpu);
std::span<const uint8_t> read_bytes(CPUState & cpu, qemu_plugin_register * handle);
uint64_t read_scalar(CPUState & cpu, qemu_plugin_register * handle);
} // namespace tracer::aarch64

#endif // TRACER_AARCH64_REGISTERS_HPP
