/* AArch64 scalar/predicate register reads, handle binding, and predicate inputs for path selection. */
#include "tracer/aarch64/registers.hpp"
#include <algorithm>
#include <format>

namespace tracer::aarch64 {

// QEMU copies registers into this core's reusable buffer; the returned view is valid only until the next read.
std::span<const uint8_t> read_bytes(CPUState & cpu, qemu_plugin_register * handle) {
    if (!handle) common::Logger::get("tracer.aarch64").fatal("required AArch64 register is not exposed");
    const int size = qemu_plugin_read_register_bytes(handle, cpu.register_bytes.data(), cpu.register_bytes.size());
    if (size <= 0 || static_cast<size_t>(size) > cpu.register_bytes.size()) common::Logger::get("tracer.aarch64").fatal("cannot read AArch64 register");
    return { cpu.register_bytes.data(), static_cast<size_t>(size) };
}

uint64_t read_scalar(CPUState & cpu, qemu_plugin_register * handle) {
    const auto bytes = read_bytes(cpu, handle);
    if (bytes.size() > 8) common::Logger::get("tracer.aarch64").fatal("scalar register exceeds 64 bits");
    uint64_t result = 0;
    for (size_t i = 0; i < bytes.size(); ++i) result |= uint64_t(bytes[i]) << (8 * i);
    return result;
}

// Initialize optional architectural register handles; require the registers to exist only when actually used.
void initialize_registers(CPUState & cpu) {
    cpu.pc = qemu_plugin_find_register("pc");
    for (unsigned i = 0; i < 31; ++i) cpu.gprs[i] = qemu_plugin_find_register(std::format("x{}", i).c_str());
    cpu.gprs[31] = qemu_plugin_find_register("sp");
    cpu.vector_granules = qemu_plugin_find_register("vg");
    for (unsigned i = 0; i < 16; ++i) cpu.predicates[i] = qemu_plugin_find_register(std::format("p{}", i).c_str());
}

void capture_tb_pc(CPUState & cpu) { cpu.tb_vaddr = read_scalar(cpu, cpu.pc); }

} // namespace tracer::aarch64
