#include "KtlAsyncFile.h"

namespace ktl
{
    opensf::os::async_file_service& GetAsyncFileService()
    {
        // File completions can outlive static objects during shutdown.
        static auto* const service = new opensf::os::async_file_service();
        return *service;
    }
}
