#pragma once

#include "Common/AsyncOperationFwd.h"

// Clang can select any imported global fragment's delayed std::function
// constructor for a client lambda. Parse it while its parameters are visible.
namespace opensf::detail
{
    inline Common::AsyncCallback make_async_callback(void (*callback)(Common::AsyncOperationSPtr const &))
    {
        return callback;
    }
}
