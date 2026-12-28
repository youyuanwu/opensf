#pragma once

#include "Common/Win32Types.h"

namespace Common
{
    class ErrorCode;

    namespace NtStatusInterop
    {
        ErrorCode ToErrorCode(NtStatus status);
        NtStatus FromErrorCode(ErrorCode const & error);
        bool Matches(ErrorCode const & error, NtStatus status);
    }
}
