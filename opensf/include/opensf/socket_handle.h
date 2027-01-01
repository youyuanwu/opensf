#pragma once

#include <cstdint>
#include <system_error>
#include <utility>

namespace opensf::os
{
    enum class socket_protocol { tcp, udp };

    class socket_handle
    {
    public:
#if defined(_WIN32)
        using handle = std::uintptr_t;
#else
        using handle = int;
#endif
        static constexpr handle invalid = static_cast<handle>(-1);

        socket_handle() noexcept = default;
        explicit socket_handle(handle owned) noexcept : value_(owned) {}
        socket_handle(socket_handle && other) noexcept : value_(other.release()) {}
        socket_handle & operator=(socket_handle && other) noexcept
        {
            socket_handle replacement(std::move(other));
            swap(replacement);
            return *this;
        }
        ~socket_handle() { close(); }

        handle get() const noexcept { return value_; }
        handle release() noexcept { return std::exchange(value_, invalid); }
        void swap(socket_handle & other) noexcept { std::swap(value_, other.value_); }

        static std::error_code startup() noexcept;
        // Family and shutdown direction use the native values from the endpoint adapter.
        std::error_code open(socket_protocol protocol, int family) noexcept;
        std::error_code shutdown(int direction) const noexcept;
        std::error_code close() noexcept;
        std::error_code set_non_blocking() const noexcept;
        std::error_code enable_fast_loopback() const noexcept;

    private:
        handle value_ = invalid;
    };
}
