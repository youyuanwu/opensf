// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <map>
#include <string>
#include <windef.h>
#include "Common/RwLock.h"

namespace Common
{
    class ThreadErrorMessages
    {
    public:
        ThreadErrorMessages();

        DWORD SetMessage(std::wstring const &);
        std::wstring GetMessage();
        void ClearMessage(DWORD tid);

    private:
        std::map<DWORD, std::wstring> tidMessages_;
        RwLock lock_;
    };
}
