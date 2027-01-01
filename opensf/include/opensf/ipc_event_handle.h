#pragma once

namespace opensf::os::ipc_event
{
#if defined(_WIN32)
    using handle = void *;
    inline constexpr handle invalid_handle = nullptr;
#else
    using handle = int;
    inline constexpr handle invalid_handle = -1;
#endif
}
