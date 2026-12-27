// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/WinErrorCategory.h"

#include <string>
#include <system_error>
#include <winbase.h>

namespace microsoft
{
    namespace detail
    {
        class winerror_category_impl : public std::error_category
        {
        public:
            winerror_category_impl() {}

            virtual std::string message(int value) const  
            {
#if defined(PLATFORM_UNIX)
                return "Windows error " + std::to_string(value);
#else
                std::string result;
                result.resize(255);
                auto ret = FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM + 255,
                    nullptr, value, 0, &result[0], 255, nullptr);

                if (ret == 0)
                {
                    return "unknown error";
                }
                else
                {
                    result.resize(ret);

                    return result;
                }
#endif
            }

            virtual const char* name() const noexcept { return "windows_error"; }
        };

        winerror_category_impl winerror_category_var;
    }

    std::error_category& windows_error_category = detail::winerror_category_var;
}

