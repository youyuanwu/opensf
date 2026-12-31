// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <map>
#include <string>
#include "Common/RwLock.h"

namespace Common
{
    class ThreadErrorMessages
    {
    public:
        ThreadErrorMessages();

        std::uint32_t SetMessage(std::wstring const &);
        std::wstring GetMessage();
        void ClearMessage(std::uint32_t tid);

    private:
        std::map<std::uint32_t, std::wstring> tidMessages_;
        RwLock lock_;
    };
}
