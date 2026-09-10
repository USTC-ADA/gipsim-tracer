#ifndef TRACER_AARCH64_TRACER_HPP
#define TRACER_AARCH64_TRACER_HPP

extern "C" {
#include "qemu/qemu-plugin.h"
}

namespace tracer::aarch64 {

int qemu_plugin_install(qemu_plugin_id_t id, const qemu_info_t * info, int argc, char ** argv);

} // namespace tracer::aarch64

#endif // TRACER_AARCH64_TRACER_HPP
