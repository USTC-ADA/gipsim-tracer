#ifndef TRACER_RV64GC_TRACER_HPP
#define TRACER_RV64GC_TRACER_HPP

extern "C" {
#include "qemu/qemu-plugin.h"
}

namespace tracer::rv64gc {

int qemu_plugin_install(qemu_plugin_id_t id, const qemu_info_t * info, int argc, char ** argv);

} // namespace tracer::rv64gc

#endif // TRACER_RV64GC_TRACER_HPP
