#ifndef TRACER_OPTIONS_HPP
#define TRACER_OPTIONS_HPP

#include <charconv>
#include <cstdint>
#include <string>
#include <string_view>

namespace tracer {

// Capture capabilities and options are consistent across ISAs, including page sizes, Global attributes, and invalidation events by default.
struct Options {
    std::string trace_path;
    uint64_t max_instructions = 0;
};

inline bool parse_arguments(int argc, char ** argv, Options & options) {
    for (int i = 0; i < argc; ++i) {
        const std::string_view argument(argv[i]);
        const auto separator = argument.find('=');
        if (separator == std::string_view::npos) return false;
        const auto key = argument.substr(0, separator), value = argument.substr(separator + 1);
        if (key == "trace_dir") options.trace_path = value;
        else if (key == "max_instr") {
            const auto parsed = std::from_chars(value.data(), value.data() + value.size(), options.max_instructions);
            if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size()) return false;
        }
        else return false;
    }
    return !options.trace_path.empty();
}

inline constexpr const char * option_usage = "expected full-system plugin options: trace_dir=DIR[,max_instr=N]";

} // namespace tracer
#endif
