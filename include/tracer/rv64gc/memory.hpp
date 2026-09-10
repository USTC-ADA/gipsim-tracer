#ifndef TRACER_RV64GC_MEMORY_HPP
#define TRACER_RV64GC_MEMORY_HPP

#include <cstdint>
extern "C" {
#include "qemu/qemu-plugin.h"
}

namespace tracer::rv64gc {

template <bool Atomic, bool Conditional> void vcpu_memory(unsigned index, qemu_plugin_meminfo_t info, uint64_t va, void * userdata);

} // namespace tracer::rv64gc

#endif // TRACER_RV64GC_MEMORY_HPP
