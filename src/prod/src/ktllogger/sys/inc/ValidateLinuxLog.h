
// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

class AsyncValidateLinuxLogForDDContext : public KAsyncContextBase, public KThreadPool::WorkItem
{
    K_FORCE_SHARED(AsyncValidateLinuxLogForDDContext);

    public:
        static ktl::StatusCode Create(
            /* [out] */ AsyncValidateLinuxLogForDDContext::SPtr& Context,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag
            );
        
        void
        StartValidate(
            /* [in] */ const wchar_t* LogFile,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

    protected:
        void
        OnStart(
            ) override ;

        void
        Execute() override ;

    private:
        const wchar_t* _LogFile;
};
