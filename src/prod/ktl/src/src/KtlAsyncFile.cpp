#include "Common/Global.h"
#include "KtlAsyncFile.h"

namespace ktl
{
    opensf::os::async_file_service& GetAsyncFileService()
    {
        static auto service = Common::make_global<opensf::os::async_file_service>();
        return *service;
    }
}
