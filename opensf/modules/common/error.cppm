module;

#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"

export module opensf.common.error;

export namespace Common
{
    using ::Common::ErrorCode;
    using ::Common::FirstErrorTracker;
}

export namespace Common::ErrorCodeValue
{
    using ::Common::ErrorCodeValue::Enum;
    using enum ::Common::ErrorCodeValue::Enum;
    using ::Common::ErrorCodeValue::WriteToTextWriter;
}
