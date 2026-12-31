#pragma once

#include "Common/ErrorCode.h"
#include <expected>

namespace Common
{
    template<class T>
    using Result = std::expected<T, ErrorCode>;
}
