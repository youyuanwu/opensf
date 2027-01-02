export module opensf.ktl.diagnostics;
import std;

export using KInvariantCalloutType = std::uint8_t (*)(char const* condition, char const* file, std::uint32_t line);

extern "C++" {
    constinit std::atomic<KInvariantCalloutType> KInvariantCallout{
        [](char const*, char const*, std::uint32_t) -> std::uint8_t { return true; }};
}

export extern "C++" KInvariantCalloutType SetKInvariantCallout(KInvariantCalloutType callout)
{
    return KInvariantCallout.exchange(callout);
}

export namespace ktl
{
    // The predicate must not run in Release, even when it has side effects.
    template<class Predicate>
    [[clang::always_inline]] inline void DebugAssert([[maybe_unused]] Predicate&& check)
    {
#if DBG
        if (!check()) { __builtin_debugtrap(); }
#endif
    }

    // A hook can decline the break. Keep the legacy return value when a debugger resumes.
    [[clang::always_inline]] inline bool Invariant(
        bool condition, char const* expression, std::source_location where = std::source_location::current())
    {
        if (condition || !KInvariantCallout.load()(expression, where.file_name(), where.line())) { return true; }
        __builtin_debugtrap();
        return false;
    }
}
