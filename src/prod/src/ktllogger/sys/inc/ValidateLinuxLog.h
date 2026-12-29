
// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

class AsyncValidateLinuxLogForDDContext : public KAsyncContextBase, public KThreadPool::WorkItem
{
    K_FORCE_SHARED(AsyncValidateLinuxLogForDDContext);

    public:
        static NTSTATUS Create(
            AsyncValidateLinuxLogForDDContext::SPtr& Context,
            KAllocator& Allocator,
            ULONG AllocationTag
            );
        
        VOID
        StartValidate(
            LPCWSTR LogFile,
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr);

    protected:
        VOID
        OnStart(
            ) override ;

        VOID
        Execute() override ;

    private:
        LPCWSTR _LogFile;
};
