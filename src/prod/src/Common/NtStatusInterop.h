#pragma once

#include "Common/Win32Types.h"

namespace Common
{
    class ErrorCode;

    namespace NtStatusInterop
    {
        using Status = SfStatus;

        ErrorCode ToErrorCode(Status status);
        Status FromErrorCode(ErrorCode const & error);
        bool Matches(ErrorCode const & error, Status status);
    }
}
