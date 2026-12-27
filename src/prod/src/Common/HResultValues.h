#pragma once

#include <winerror.h>

namespace Common
{
    // Keep the platform values available to module importers without exporting macros.
    struct HResultValues
    {
        static constexpr int Success = S_OK;
        static constexpr int InvalidArgument = E_INVALIDARG;
        static constexpr int AccessDenied = E_ACCESSDENIED;
        static constexpr int ArgumentNull = E_POINTER;
        static constexpr int OperationCanceled = E_ABORT;
        static constexpr int OperationFailed = E_FAIL;
        static constexpr int OutOfMemory = E_OUTOFMEMORY;
        static constexpr int NotImplemented = E_NOTIMPL;
    };
}
