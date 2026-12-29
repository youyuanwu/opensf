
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
            AsyncValidateLinuxLogForDDContext::SPtr& Context,
            KAllocator& Allocator,
            std::uint32_t AllocationTag
            );
        
        void
        StartValidate(
            const wchar_t* LogFile,
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr);

    protected:
        void
        OnStart(
            ) override ;

        void
        Execute() override ;

    private:
        const wchar_t* _LogFile;
};
