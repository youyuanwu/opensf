module;

#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/ParameterValidator.h"
#include "Common/Result.h"

export module opensf.common.error;

export namespace Common
{
    using ::Common::ErrorCode;
    using ::Common::FirstErrorTracker;
    using ::Common::ParameterValidator;
    using ::Common::Result;
    using ::Common::SfResult;
    using ::Common::SfStatus;
}

export namespace Common::ErrorCodeValue
{
    using ::Common::ErrorCodeValue::Enum;
    using enum ::Common::ErrorCodeValue::Enum;
    using ::Common::ErrorCodeValue::WriteToTextWriter;
}
