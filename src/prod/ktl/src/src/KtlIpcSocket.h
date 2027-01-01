#pragma once

#include "Common/Global.h"
#include <KtlFileStatus.h>

import std;
import opensf.os.ipc_socket;

namespace ktl::ipc
{
    inline opensf::os::ipc_socket::service& sockets()
    {
        static auto service = Common::make_global<opensf::os::ipc_socket::service>();
        return *service;
    }

    inline StatusCode to_status(std::error_code error)
    {
        if (error == std::errc::operation_canceled) { return status::cancelled; }
        if (error == std::errc::timed_out) { return status::io_timeout; }
        if (error == std::errc::address_in_use) { return status::object_name_collision; }
        if (error == std::errc::message_size) { return status::buffer_too_small; }
        return file::to_status(error);
    }

    inline StatusCode submit(auto start)
    {
        try { return to_status(start(sockets())); }
        catch (std::bad_alloc const&) { return status::insufficient_resources; }
        catch (std::system_error const& error) { return to_status(error.code()); }
    }
}
