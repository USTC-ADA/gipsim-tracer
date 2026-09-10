#ifndef TRACER_INSTRUCTION_SITE_HPP
#define TRACER_INSTRUCTION_SITE_HPP

#include <cstdint>
#include <memory>

namespace tracer {

// Tracer owns positions within a TB; decode results describe encoding semantics without execution locations.
// The session stores location objects in a deque, keeping callback-borrowed addresses stable across later TB translations.
template <class Result> struct InstructionSite {
    std::unique_ptr<Result> decoded;
    uint64_t offset = 0;
    uint64_t p_addr = 0;
    bool fetch_valid = false;
};

} // namespace tracer

#endif // TRACER_INSTRUCTION_SITE_HPP
