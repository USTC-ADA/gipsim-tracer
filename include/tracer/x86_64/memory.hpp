#ifndef TRACER_X86_64_MEMORY_HPP
#define TRACER_X86_64_MEMORY_HPP

#include "tracer/x86_64/state.hpp"

namespace tracer::x86_64 {

unsigned prepare_memory(unsigned index, CPUState * cpu, decoder::x86_64::InstrDynamicInfo * pending);
void normalize_x86_iret_memory(decoder::x86_64::InstrDynamicInfo * pending);
template <bool Atomic> void vcpu_memory(unsigned index, qemu_plugin_meminfo_t info, uint64_t va, void * userdata);

} // namespace tracer::x86_64

#endif // TRACER_X86_64_MEMORY_HPP
