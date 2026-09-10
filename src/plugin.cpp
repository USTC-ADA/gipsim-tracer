/* Shared C ABI for all three ISAs; dispatch to the backend by QEMU target_name. */

#include "tracer/aarch64/tracer.hpp"
#include "tracer/rv64gc/tracer.hpp"
#include "tracer/x86_64/tracer.hpp"
#include <print>
#include <string_view>

extern "C" {

#include "qemu/qemu-plugin.h"

    QEMU_PLUGIN_EXPORT int qemu_plugin_version = QEMU_PLUGIN_VERSION;
    QEMU_PLUGIN_EXPORT int qemu_plugin_install(qemu_plugin_id_t id, const qemu_info_t * info, int argc, char ** argv) {
        const std::string_view target(info->target_name);
        if (target == "x86_64") { return tracer::x86_64::qemu_plugin_install(id, info, argc, argv); }
        else if (target == "aarch64") { return tracer::aarch64::qemu_plugin_install(id, info, argc, argv); }
        else if (target == "riscv64") { return tracer::rv64gc::qemu_plugin_install(id, info, argc, argv); }
        else {
            std::println(stderr, "gipsim plugin: unsupported target '{}'", target);
            return -1;
        }
    }
}
