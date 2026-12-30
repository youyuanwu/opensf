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
    class JobHandle;
    typedef std::unique_ptr<JobHandle> JobHandleUPtr;
    typedef std::shared_ptr<JobHandle> JobHandleSPtr;

    class JobHandle : public HandleBase<NativeHandle>
    {
        DENY_COPY(JobHandle)

    public:
        explicit JobHandle(NativeHandle hValue, bool autoTerminate);
        virtual ~JobHandle();

        __declspec(property(get=get_AutoTerminate)) bool const & AutoTerminate;
        bool const & get_AutoTerminate() const { return this->autoTerminate_; }

        static JobHandleSPtr CreateSPtr(NativeHandle hValue, bool autoTerminate = false);
        static JobHandleUPtr CreateUPtr(NativeHandle hValue, bool autoTerminate = false);
        static void Cleanup(NativeHandle hValue, bool autoTerminate);

    private:
        bool autoTerminate_;
    };
}
