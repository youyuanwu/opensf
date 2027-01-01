#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <system_error>

namespace opensf::os
{
    class descriptor_loop
    {
    public:
        static constexpr unsigned readable = 0x01;
        static constexpr unsigned writable = 0x04;
        static constexpr unsigned error = 0x08;
        static constexpr unsigned hangup = 0x10;

        // A wait failure ends the loop. Descriptor errors are reported as readiness flags.
        using callback = std::function<void(std::error_code, std::uint64_t, unsigned)>;
        explicit descriptor_loop(callback dispatch);
        ~descriptor_loop();

        // Descriptors are borrowed. Use a fresh nonzero token for each registration:
        // a batch already returned by the kernel can outlive remove().
        std::error_code add(int fd, std::uint64_t token) noexcept;
        std::error_code arm(int fd, std::uint64_t token, unsigned events) noexcept;
        std::error_code remove(int fd) noexcept;
        std::error_code set_schedule(int policy, int priority) noexcept;

    private:
        struct impl;
        std::unique_ptr<impl> impl_;
    };
}
