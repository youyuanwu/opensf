#pragma once

#include <string>
#include "Common/X509StoreLocation.h"

namespace Common
{
    struct X509Default
    {
        static X509StoreLocation::Enum StoreLocation();
        static enum FABRIC_X509_STORE_LOCATION StoreLocation_Public();
        static std::wstring const & StoreName();
    };
}
