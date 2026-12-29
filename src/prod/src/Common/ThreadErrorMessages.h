// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <map>
#include <string>
#include "Common/RwLock.h"
#include "Common/Win32Types.h"

namespace Common
{
    class ThreadErrorMessages
    {
    public:
        ThreadErrorMessages();

        Win32ULong SetMessage(std::wstring const &);
        std::wstring GetMessage();
        void ClearMessage(Win32ULong tid);

    private:
        std::map<Win32ULong, std::wstring> tidMessages_;
        RwLock lock_;
    };
}
