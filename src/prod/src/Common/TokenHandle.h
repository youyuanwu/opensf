// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <memory>
#include "Common/HandleBase.h"
#include "Common/NativeHandle.h"
#include "Common/macro.h"

namespace Common
{
    class TokenHandle;
    typedef std::unique_ptr<TokenHandle> TokenHandleUPtr;
    typedef std::shared_ptr<TokenHandle> TokenHandleSPtr;

    class TokenHandle : public HandleBase<NativeHandle>
    {
        DENY_COPY(TokenHandle)

    public:
        explicit TokenHandle(NativeHandle hValue);
        virtual ~TokenHandle();
        static TokenHandleSPtr CreateSPtr(NativeHandle hValue);
        static TokenHandleUPtr CreateUPtr(NativeHandle hValue);
        static void Cleanup(NativeHandle hValue);
    };
}
