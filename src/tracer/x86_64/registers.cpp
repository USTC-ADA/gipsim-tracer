/* x86 register handle binding and architectural snapshots before/after execution. */
#include "tracer/x86_64/registers.hpp"
#include <algorithm>

namespace tracer::x86_64 {

void init_registers(CPUState * cpu) {
    static const char * x86_gpr_names[] = {
        "rax", "rcx", "rdx", "rbx", "rsp", "rbp", "rsi", "rdi", "r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15",
    };
    static const char * x86_segment_names[] = {
        "es", "cs", "ss", "ds", "fs", "gs",
    };
    cpu->pc_register = qemu_plugin_find_register("rip");
    cpu->efer_register = qemu_plugin_find_register("efer");
    for (unsigned reg = 0; reg < std::size(x86_gpr_names); ++reg) {
        cpu->gpr_registers[reg] = qemu_plugin_find_register(x86_gpr_names[reg]);
        if (!cpu->gpr_registers[reg]) common::Logger::get("tracer.x86_64").fatal("x86 target does not expose all GPRs");
    }
    if (!cpu->efer_register) { common::Logger::get("tracer.x86_64").fatal("x86 target does not expose EFER"); }
    for (unsigned reg = 0; reg < std::size(x86_segment_names); ++reg) {
        cpu->segment_registers[reg] = qemu_plugin_find_register(x86_segment_names[reg]);
        if (!cpu->segment_registers[reg]) common::Logger::get("tracer.x86_64").fatal("x86 target does not expose all segments");
    }
}

/* Store results in this core's fixed array; the returned span does not own the data.
 * Do not call this core's read helper again while using the view, or the array contents will be overwritten. */
std::span<const uint8_t> read_register_bytes(CPUState * cpu, struct qemu_plugin_register * reg) {
    if (!reg) { common::Logger::get("tracer.x86_64").fatal("target does not expose the required register"); }
    const int size = qemu_plugin_read_register_bytes(reg, cpu->register_bytes.data(), cpu->register_bytes.size());
    if (size == -ENOSPC) { common::Logger::get("tracer.x86_64").fatal("register value exceeds the caller buffer capacity"); }
    if (size <= 0) { common::Logger::get("tracer.x86_64").fatal("cannot read the retired architectural register"); }
    return { cpu->register_bytes.data(), static_cast<size_t>(size) };
}

// Scalar read wrapper: assemble values in target little-endian order; wide registers should use the byte-view interface below.
uint64_t read_register(CPUState * cpu, struct qemu_plugin_register * reg) {
    uint64_t value = 0;
    const auto bytes = read_register_bytes(cpu, reg);

    if (bytes.size() > 8) { common::Logger::get("tracer.x86_64").fatal("cannot read the retired architectural PC"); }
    for (unsigned i = 0; i < bytes.size(); ++i) { value |= static_cast<uint64_t>(bytes[i]) << (i * 8); }
    return value;
}

// Save inputs that writeback will overwrite before execution; static register indices were resolved during decoding.
void capture_before(CPUState * cpu, decoder::x86_64::InstrDynamicInfo * pending) {
    const auto & info = pending->info->static_info;
    if (info.special().xstate != decoder::x86_64::XStateOperation::None) {
        if (!cpu->xcr0) common::Logger::get("tracer.x86_64").fatal("XSAVE/XRSTOR requires an observed XSETBV or XGETBV(0) before execution");
        const uint64_t low = static_cast<uint32_t>(read_register(cpu, cpu->gpr_registers[0]));
        const uint64_t high = static_cast<uint32_t>(read_register(cpu, cpu->gpr_registers[2]));
        pending->xstate_mask = ((high << 32) | low) & *cpu->xcr0;
    }
    if (info.special().bit_scan && info.special().bit_scan_register_source)
        pending->bit_scan_input = read_register(cpu, cpu->gpr_registers[info.special().bit_scan_register]);
    if (info.special().monitor
        || (info.special().x86_dynamic >= decoder::x86_64::X86_DYNAMIC_CMPXCHG8B
            && info.special().x86_dynamic <= decoder::x86_64::X86_DYNAMIC_CMPXCHG16B_LOCKED))
        pending->pre_rax = read_register(cpu, cpu->gpr_registers[0]);
    if (info.special().iret_width) {
        pending->pre_cs = read_register(cpu, cpu->segment_registers[1]);
        pending->pre_efer = read_register(cpu, cpu->efer_register);
    }
}

// Read segment selectors and REP PC/count conditions after retirement, and latch whether this is the first iteration.
void capture_after(CPUState * cpu, decoder::x86_64::InstrDynamicInfo * pending) {
    const auto & info = pending->info->static_info;
    if (info.special().selector_register >= 0) {
        const auto reg = info.special().selector_register;
        auto * handle = info.special().selector_register_is_segment ? cpu->segment_registers[reg] : cpu->gpr_registers[reg];
        pending->post_selector = read_register(cpu, handle);
    }
    if (info.special().repeat_string) {
        pending->repeat_at_same_pc = read_register(cpu, cpu->pc_register) == pending->pc;
        pending->repeat_has_remaining = read_register(cpu, cpu->gpr_registers[1]) != 0;
        pending->repeat_first = !cpu->repeat_continuing;
    }
}

} // namespace tracer::x86_64
