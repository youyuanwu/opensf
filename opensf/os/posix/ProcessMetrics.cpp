module;

#include <cerrno>
#include <fcntl.h>
#include <unistd.h>

module opensf.os.process_metrics;
import std;
import opensf.os.error;
import opensf.os.system;

namespace opensf::os
{
    namespace
    {
        bool read_number(std::string_view & fields, auto & value) noexcept
        {
            auto first = fields.find_first_not_of(" \t");
            if (first == std::string_view::npos) { return false; }
            auto [end, error] = std::from_chars(fields.data() + first, fields.data() + fields.size(), value);
            if (error != std::errc{}) { return false; }
            fields.remove_prefix(end - fields.data());
            return true;
        }

        std::expected<process_metrics, std::error_code> read_memory(int fd) noexcept
        {
            char buffer[256];
            ssize_t count;
            do { count = ::pread(fd, buffer, sizeof(buffer), 0); } while (count < 0 && errno == EINTR);
            if (count < 0) { return std::unexpected(errno_code()); }
            std::string_view fields(buffer, static_cast<std::size_t>(count));
            // statm: size resident shared text lib data dt (in pages).
            std::size_t pages[6];
            for (auto & value : pages)
            {
                if (!read_number(fields, value)) { return std::unexpected(std::make_error_code(std::errc::io_error)); }
            }
            static auto const page = page_size();
            return process_metrics{pages[0] * page, pages[1] * page, pages[5] * page, 0, 0, 0};
        }
    }

    process_metrics_reader::process_metrics_reader() noexcept : handle_(-1) {}

    std::error_code process_metrics_reader::open() noexcept
    {
        if (handle_ >= 0) { return {}; }
        do { handle_ = ::open("/proc/self/statm", O_RDONLY | O_CLOEXEC); } while (handle_ < 0 && errno == EINTR);
        if (handle_ < 0) { return errno_code(); }
        return {};
    }

    process_metrics_reader::~process_metrics_reader()
    {
        if (handle_ >= 0) { ::close(static_cast<int>(handle_)); }
    }

    std::expected<std::size_t, std::error_code> process_metrics_reader::data_size() const noexcept
    {
        auto memory = read_memory(static_cast<int>(handle_));
        if (!memory) { return std::unexpected(memory.error()); }
        return memory->data_size;
    }

    std::expected<process_metrics, std::error_code> process_metrics_reader::read() const
    {
        auto metrics = read_memory(static_cast<int>(handle_));
        if (!metrics) { return metrics; }
        std::ifstream status("/proc/self/status");
        if (!status) { return std::unexpected(errno_code()); }

        bool have_virtual = false, have_resident = false, have_threads = false;
        for (std::string line; std::getline(status, line);)
        {
            std::string_view fields(line);
            auto colon = fields.find(':');
            if (colon == std::string_view::npos) { continue; }
            auto key = fields.substr(0, colon);
            fields.remove_prefix(colon + 1);
            if (key == "VmPeak") { have_virtual = read_number(fields, metrics->peak_virtual_size); }
            else if (key == "VmHWM") { have_resident = read_number(fields, metrics->peak_resident_size); }
            else if (key == "Threads") { have_threads = read_number(fields, metrics->thread_count); }
            if (have_virtual && have_resident && have_threads)
            {
                metrics->peak_virtual_size *= 1024;
                metrics->peak_resident_size *= 1024;
                return metrics;
            }
        }
        return std::unexpected(std::make_error_code(std::errc::io_error));
    }
}
