/* RV64 register handles and actual TB PC reads. */
#include "tracer/rv64gc/registers.hpp"

namespace tracer::rv64gc {

void initialize_registers(CPUState & core) {
    core.pc = qemu_plugin_find_register("pc");
    if (!core.pc) common::Logger::get("tracer.rv64gc").fatal("RISC-V PC register is not exposed");
}

void capture_tb_pc(CPUState & core) {
    uint8_t bytes[8]{};
    const int size = qemu_plugin_read_register_bytes(core.pc, bytes, sizeof(bytes));
    if (size != 8) common::Logger::get("tracer.rv64gc").fatal("cannot read RISC-V PC register");
    core.tb_vaddr = 0;
    for (unsigned i = 0; i < 8; ++i) core.tb_vaddr |= uint64_t(bytes[i]) << (8 * i);
}

} // namespace tracer::rv64gc
