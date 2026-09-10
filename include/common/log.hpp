#ifndef COMMON_LOG_HPP
#define COMMON_LOG_HPP

#include <concepts>
#include <cstdint>
#include <cstdlib>
#include <format>
#include <iostream>
#include <map>
#include <mutex>
#include <ostream>
#include <print>
#include <source_location>
#include <type_traits>
#include <utility>

namespace common {

namespace ansi {

namespace fg {

constexpr auto red = "\033[31m";
constexpr auto green = "\033[32m";
constexpr auto yellow = "\033[33m";
constexpr auto blue = "\033[34m";
constexpr auto magenta = "\033[35m";
constexpr auto cyan = "\033[36m";

inline std::string rgb(uint8_t r, uint8_t g, uint8_t b) {
    return std::format("\033[38;2;{};{};{}m", static_cast<uint32_t>(r), static_cast<uint32_t>(g), static_cast<uint32_t>(b));
}

} // namespace fg

namespace bg {}

namespace style {

constexpr auto reset = "\033[0m";
constexpr auto bold = "\033[1m";
constexpr auto dim = "\033[2m";
constexpr auto italic = "\033[3m";
constexpr auto underline = "\033[4m";
constexpr auto blink = "\033[5m";
constexpr auto reverse = "\033[7m";
constexpr auto hidden = "\033[8m";
constexpr auto strike = "\033[9m";

} // namespace style

namespace cursor {}

namespace clear {}

} // namespace ansi

class Logger {
public:
    enum class LogLevel { DBG, INFO, WARNING, ERROR, FATAL };
#ifndef NDEBUG
    constexpr static LogLevel default_log_level = LogLevel::DBG;
#else
    constexpr static LogLevel default_log_level = LogLevel::INFO;
#endif

    template <LogLevel threshold> class Instance {
    private:
        const std::string name_;

        std::ostream * os_ = &std::clog;

        template <typename... Args> struct located_format_string {
            std::format_string<Args...> fmt;
            std::source_location loc;

            template <typename T>
            requires std::constructible_from<std::format_string<Args...>, T>
            consteval located_format_string(T && fmt, std::source_location loc = std::source_location::current()) : fmt(std::forward<T>(fmt)),
                                                                                                                    loc(loc) {}
        };

    public:
        Instance(std::string_view name) : name_(name) {}
        void rebind_stream(std::ostream & os) { os_ = &os; }

        template <typename... Args> void debug(located_format_string<std::type_identity_t<Args>...> fmt, Args &&... args) const {
            return log<LogLevel::DBG>(fmt, std::forward<Args>(args)...);
        }
        template <typename... Args> void info(located_format_string<std::type_identity_t<Args>...> fmt, Args &&... args) const {
            return log<LogLevel::INFO>(fmt, std::forward<Args>(args)...);
        }
        template <typename... Args> void warning(located_format_string<std::type_identity_t<Args>...> fmt, Args &&... args) const {
            return log<LogLevel::WARNING>(fmt, std::forward<Args>(args)...);
        }
        template <typename... Args> void error(located_format_string<std::type_identity_t<Args>...> fmt, Args &&... args) const {
            return log<LogLevel::ERROR>(fmt, std::forward<Args>(args)...);
        }
        template <typename... Args> [[noreturn]] void fatal(located_format_string<std::type_identity_t<Args>...> fmt, Args &&... args) const {
            log<LogLevel::FATAL>(fmt, std::forward<Args>(args)...);
            os_->flush();

            std::abort();
        }

        template <LogLevel level, typename... Args> void log(located_format_string<std::type_identity_t<Args>...> loc_fmt, Args &&... args) const {
            using namespace ansi::fg;
            using namespace ansi::style;

            if constexpr (level < threshold) return;

            // clang-format off
            auto [fmt, loc] = loc_fmt;
            if constexpr (level == LogLevel::DBG) {
                std::println(*os_,
                             "[{}{}{:^7}{}] {}{}{}{}{} {}{}{} {}",
                             blue, bold, "DEBUG", reset,
                             green, loc.file_name(), ":", loc.line(), reset,
                             magenta, name_, reset,
                             std::format(fmt, std::forward<Args>(args)...));
            }
            else if constexpr (level == LogLevel::INFO) {
                std::println(*os_,
                             "[{}{}{:^7}{}] {}{}{}{}{} {}{}{} {}",
                             cyan, bold, "INFO", reset,
                             green, loc.file_name(), ":", loc.line(), reset,
                             magenta, name_, reset,
                             std::format(fmt, std::forward<Args>(args)...));
            }
            else if constexpr (level == LogLevel::WARNING) {
                std::println(*os_,
                             "[{}{}{:^7}{}] {}{}{}{}{} {}{}{} {}",
                             yellow, bold, "WARNING", reset,
                             green, loc.file_name(), ":", loc.line(), reset,
                             magenta, name_, reset,
                             std::format(fmt, std::forward<Args>(args)...));
            }
            else if constexpr (level == LogLevel::ERROR) {
                std::println(*os_,
                             "[{}{}{:^7}{}] {}{}{}{}{} {}{}{} {}",
                             red, bold, "ERROR", reset,
                             green, loc.file_name(), ":", loc.line(), reset,
                             magenta, name_, reset,
                             std::format(fmt, std::forward<Args>(args)...));
            }
            else if constexpr (level == LogLevel::FATAL) {
                std::println(*os_,
                             "[{}{}{:^7}{}] {}{}{}{}{} {}{}{} {}",
                             red, bold, "FATAL", reset,
                             green, loc.file_name(), ":", loc.line(), reset,
                             magenta, name_, reset,
                             std::format(fmt, std::forward<Args>(args)...));
            }
            else { std::unreachable(); }
            // clang-format on
        }
    };

private:
    template <LogLevel level> inline static std::map<std::string, Instance<level>, std::less<>> * instance_map_ptr_ = nullptr;
    template <LogLevel level> inline static std::mutex * instance_mutex_ptr_ = nullptr;

public:
    inline static void initialize() {
        auto initialize_ptr = []<typename T>(T *& ptr) {
            if (ptr) return;
            ptr = new T();
        };
        initialize_ptr(instance_map_ptr_<LogLevel::DBG>);
        initialize_ptr(instance_mutex_ptr_<LogLevel::DBG>);
        initialize_ptr(instance_map_ptr_<LogLevel::INFO>);
        initialize_ptr(instance_mutex_ptr_<LogLevel::INFO>);
        initialize_ptr(instance_map_ptr_<LogLevel::WARNING>);
        initialize_ptr(instance_mutex_ptr_<LogLevel::WARNING>);
        initialize_ptr(instance_map_ptr_<LogLevel::ERROR>);
        initialize_ptr(instance_mutex_ptr_<LogLevel::ERROR>);
        initialize_ptr(instance_map_ptr_<LogLevel::FATAL>);
        initialize_ptr(instance_mutex_ptr_<LogLevel::FATAL>);
    }

    inline static void finalize() {
        auto finalize_ptr = []<typename T>(T *& ptr) {
            if (!ptr) return;
            delete ptr;
            ptr = nullptr;
        };
        finalize_ptr(instance_map_ptr_<LogLevel::DBG>);
        finalize_ptr(instance_mutex_ptr_<LogLevel::DBG>);
        finalize_ptr(instance_map_ptr_<LogLevel::INFO>);
        finalize_ptr(instance_mutex_ptr_<LogLevel::INFO>);
        finalize_ptr(instance_map_ptr_<LogLevel::WARNING>);
        finalize_ptr(instance_mutex_ptr_<LogLevel::WARNING>);
        finalize_ptr(instance_map_ptr_<LogLevel::ERROR>);
        finalize_ptr(instance_mutex_ptr_<LogLevel::ERROR>);
        finalize_ptr(instance_map_ptr_<LogLevel::FATAL>);
        finalize_ptr(instance_mutex_ptr_<LogLevel::FATAL>);
    }

#ifndef NDEBUG

    template <LogLevel level = LogLevel::DBG> static Instance<level> & get(std::string_view name = "default") {
        std::lock_guard lock(*instance_mutex_ptr_<level>);
        auto it = instance_map_ptr_<level>->try_emplace(std::string(name), name).first;
        return it->second;
    }

#else

    template <LogLevel level = LogLevel::INFO> static Instance<level> & get(std::string_view name = "default") {
        std::lock_guard lock(*instance_mutex_ptr_<level>);
        auto it = instance_map_ptr_<level>->try_emplace(std::string(name), name).first;
        return it->second;
    }

#endif
};

} // namespace common

#define LOG_DEBUG(fmt, ...) ::common::Logger::get().debug(fmt, ##__VA_ARGS__)
#define LOG_INFO(fmt, ...) ::common::Logger::get().info(fmt, ##__VA_ARGS__)
#define LOG_WARNING(fmt, ...) ::common::Logger::get().warning(fmt, ##__VA_ARGS__)
#define LOG_ERROR(fmt, ...) ::common::Logger::get().error(fmt, ##__VA_ARGS__)
#define LOG_FATAL(fmt, ...) ::common::Logger::get().fatal(fmt, ##__VA_ARGS__)

#endif // COMMON_LOG_HPP
