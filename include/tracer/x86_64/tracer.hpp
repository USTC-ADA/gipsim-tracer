#ifndef TRACER_X86_64_TRACER_HPP
#define TRACER_X86_64_TRACER_HPP

extern "C" {
#include "qemu/qemu-plugin.h"
}

namespace tracer::x86_64 {

int qemu_plugin_install(qemu_plugin_id_t id, const qemu_info_t * info, int argc, char ** argv);

} // namespace tracer::x86_64

#endif // TRACER_X86_64_TRACER_HPP
