module;

// LLFIO targets Windows 7, but the SDK gates process snapshots on Windows 8.1.
#if defined(_WIN32_WINNT) && _WIN32_WINNT < 0x0603
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0603
#endif
#include <windows.h>
#include <processsnapshot.h>
#include <psapi.h>

module opensf.os.process_metrics;
import std;
import opensf.os.error;

namespace opensf::os
{
    process_metrics_reader::process_metrics_reader() noexcept : handle_(0) {}
    process_metrics_reader::~process_metrics_reader() = default;

    std::error_code process_metrics_reader::open() noexcept
    {
        // GetCurrentProcess returns a borrowed pseudo-handle, not an owned handle.
        handle_ = reinterpret_cast<std::intptr_t>(::GetCurrentProcess());
        return {};
    }

    std::expected<std::size_t, std::error_code> process_metrics_reader::data_size() const noexcept
    {
        if (!handle_) { return std::unexpected(std::make_error_code(std::errc::bad_file_descriptor)); }
        PROCESS_MEMORY_COUNTERS counters{};
        if (!::GetProcessMemoryInfo(reinterpret_cast<HANDLE>(handle_), &counters, sizeof(counters)))
            return std::unexpected(last_error_code());
        return counters.PagefileUsage;
    }

    std::expected<process_metrics, std::error_code> process_metrics_reader::read() const
    {
        if (!handle_) { return std::unexpected(std::make_error_code(std::errc::bad_file_descriptor)); }
        auto process = reinterpret_cast<HANDLE>(handle_);
        HPSS snapshot{};
        // Capture thread metadata only, without cloning the address space or saving contexts.
        auto error = ::PssCaptureSnapshot(process, PSS_CAPTURE_THREADS, 0, &snapshot);
        if (error) { return std::unexpected(native_error_code(error)); }

        PSS_PROCESS_INFORMATION memory{};
        PSS_THREAD_INFORMATION threads{};
        error = ::PssQuerySnapshot(snapshot, PSS_QUERY_PROCESS_INFORMATION, &memory, sizeof(memory));
        if (!error) { error = ::PssQuerySnapshot(snapshot, PSS_QUERY_THREAD_INFORMATION, &threads, sizeof(threads)); }
        auto released = ::PssFreeSnapshot(process, snapshot);
        if (error) { return std::unexpected(native_error_code(error)); }
        if (released) { return std::unexpected(native_error_code(released)); }

        return process_metrics{memory.VirtualSize, memory.WorkingSetSize, memory.PagefileUsage,
            memory.PeakVirtualSize, memory.PeakWorkingSetSize, threads.ThreadsCaptured};
    }
}
