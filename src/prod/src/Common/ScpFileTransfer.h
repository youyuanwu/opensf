#pragma once

#include <string>
#include "Common/ErrorCode.h"

namespace Common::ScpFileTransfer
{
    ErrorCode Copy(std::wstring const & source, std::wstring const & destination,
        std::wstring const & account, std::wstring const & password);
}
