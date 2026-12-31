#pragma once

#include <asio/windows/object_handle.hpp>
#include <windows.h>

namespace opensf::os::ipc_event::native
{
    inline HANDLE create(wchar_t const * name) { return ::CreateEventW(nullptr, FALSE, FALSE, name); }
    inline bool valid(HANDLE event) { return event && event != INVALID_HANDLE_VALUE; }
    inline bool close(HANDLE event) { return ::CloseHandle(event) != 0; }
    inline bool signal(HANDLE event) { return ::SetEvent(event) != 0; }

    inline HANDLE duplicate(HANDLE event)
    {
        HANDLE copy;
        if (!::DuplicateHandle(::GetCurrentProcess(), event, ::GetCurrentProcess(), &copy, 0, FALSE,
                DUPLICATE_SAME_ACCESS)) return nullptr;
        return copy;
    }

    struct waitable
    {
        explicit waitable(asio::thread_pool & pool) : object(pool) {}
        asio::windows::object_handle object;

        void wait(auto done) { object.async_wait(std::move(done)); }
    };
}
