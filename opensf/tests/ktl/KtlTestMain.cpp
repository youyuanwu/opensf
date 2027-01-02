#include <cstdio>
#ifdef OPENSF_KTL_TEST_TRACE
#include <CommandLineParser.h>
#endif

import std;
import boost.ut;
import opensf.ktl.runtime;
import opensf.ktl.scope_exit;

std::span<char const* const> KtlTestArguments;

int main(int argc, char const** argv)
{
    KtlTestArguments = {argv, static_cast<std::size_t>(argc)};
    // On setup failure the runner's destructor would otherwise run the suites without KTL.
#ifdef OPENSF_KTL_TEST_TRACE
    if (!ktl::status::succeeded(KtlTraceRegister()))
    {
        std::fprintf(stderr, "Could not register KTL test tracing\n");
        std::quick_exit(1);
    }
    ktl::ScopeExit unregisterTrace([] { KtlTraceUnregister(); });
#endif
    auto status = KtlSystem::Initialize();
    if (!ktl::status::succeeded(status))
    {
        std::fprintf(stderr, "KtlSystem::Initialize failed: %#x\n", static_cast<std::uint32_t>(status));
#ifdef OPENSF_KTL_TEST_TRACE
        KtlTraceUnregister();
#endif
        std::quick_exit(1);
    }
    ktl::ScopeExit shutdown([] { KtlSystem::Shutdown(); });
#ifdef OPENSF_KTL_TEST_TRACE
    auto const before = KAllocatorSupport::AllocsRemaining();
#endif
    auto failed = boost::ut::cfg<boost::ut::override>.run({.argc = argc, .argv = argv});
#ifdef OPENSF_KTL_TEST_TRACE
    auto const remaining = KAllocatorSupport::AllocsRemaining() - before;
    if (remaining != 0)
    {
        std::fprintf(stderr, "KTL allocation count changed by %lld\n", static_cast<long long>(remaining));
        return 1;
    }
#endif
    return failed;
}
