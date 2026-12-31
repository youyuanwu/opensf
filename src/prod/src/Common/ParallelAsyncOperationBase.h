// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <utility>
#include <vector>
#include <stddef.h>
#include "Common/AsyncOperation.h"
#include "Common/AsyncOperationFwd.h"
#include "Common/Atomics.h"
#include "Common/ErrorCode.h"
#include "Common/macro.h"
#include "Common/RwLock.h"

namespace Common
{
    template<class Tin, class Tout>
    class ParallelAsyncOperationBase
        : public AsyncOperation
    {
        DENY_COPY(ParallelAsyncOperationBase)

    public:
        ParallelAsyncOperationBase(
            std::size_t const size,
            AsyncCallback const & callback,
            AsyncOperationSPtr const & parent) :
            AsyncOperation(callback, parent),
            size_(size)
        {
        }

        virtual ~ParallelAsyncOperationBase()
        {
        }

        static ErrorCode End(AsyncOperationSPtr const & operation, /* [out] */ std::vector<Tout> & output)
        {
            auto thisSPtr = AsyncOperation::End<ParallelAsyncOperationBase>(operation);
            output = std::move(thisSPtr->output_);
            return thisSPtr->Error;
        }

        static ErrorCode End(AsyncOperationSPtr const & operation)
        {
            auto thisSPtr = AsyncOperation::End<ParallelAsyncOperationBase>(operation);
            return thisSPtr->Error;
        }

    protected:
        virtual void OnStartInternal(AsyncOperationSPtr const & thisSPtr) = 0;
        void OnStart(AsyncOperationSPtr const & thisSPtr)
        {
            if(size_ == 0)
            {
                TryComplete(thisSPtr);
                return;
            }

            count_.store(size_);

            OnStartInternal(thisSPtr);
        }

        virtual ErrorCode OnEndOperation(AsyncOperationSPtr const & operation, Tin const & input, /* [out] */ Tout & output)=0;

        void OperationCompleted(AsyncOperationSPtr const & operation, Tin const & input, bool expectedCompletedSynchronously)
        {
            if(operation->CompletedSynchronously != expectedCompletedSynchronously)
            {
                return;
            }

            Tout result;
            ErrorCode er = OnEndOperation(operation, input, result);

            if(er.IsSuccess())
            {
                // OperationCompleted is called concurrently
                AcquireWriteLock acquiredLock(lock_);
                output_.push_back(result);
            }
            else
            {
                AcquireWriteLock acquiredLock(lock_);
                lastError_.Overwrite(er);
            }

            std::uint64_t currentCount = --count_;
            if(currentCount != 0){
                return;
            }

            TryComplete(operation->Parent, lastError_);
        }

        std::size_t const size_;

    private:
        atomic_uint64 count_;
        std::vector<Tout> output_;
        RwLock lock_;
        ErrorCode lastError_;
    };
}
