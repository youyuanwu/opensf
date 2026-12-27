module;

#include <windows.h>
#include "Common/TextWriter.h"
#include "data/logicallog/KtlLoggerMode.h"
#include "data/logicallog/LogCreationFlags.h"

export module opensf.data.log;

export namespace Data::Log
{
    using ::Data::Log::KtlLoggerMode;
    using ::Data::Log::IsValidKtlLoggerMode;
    using ::Data::Log::LogCreationFlags;
    using ::Data::Log::WriteToTextWriter;
}
