#ifndef TRACER_AARCH64_MEMORY_HPP
#define TRACER_AARCH64_MEMORY_HPP

#include "tracer/aarch64/state.hpp"

namespace tracer::aarch64 {

void prepare_instruction(unsigned index, CPUState & cpu);
template <bool Atomic, bool Conditional> void vcpu_memory(unsigned index, qemu_plugin_meminfo_t info, uint64_t va, void * userdata);

} // namespace tracer::aarch64

#endif // TRACER_AARCH64_MEMORY_HPP
