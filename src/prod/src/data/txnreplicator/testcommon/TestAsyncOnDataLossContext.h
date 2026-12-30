// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TxnReplicator
{
    namespace TestCommon
    {
        class TestAsyncOnDataLossContext
            : public Ktl::Com::FabricAsyncContextBase
        {
            K_FORCE_SHARED(TestAsyncOnDataLossContext)

        public:
            static TestAsyncOnDataLossContext::SPtr Create(
                /* [in] */ KAllocator & allocator,
                /* [in][optional] */ TxnReplicator::IDataLossHandler * const dataLossHandler);

        public:
            HRESULT StartOnDataLoss(
                /* [in][optional] */ KAsyncContextBase * const parentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback callback);

            HRESULT GetResult(/* [out] */ BOOLEAN & isStateChanged);

        private:
            TestAsyncOnDataLossContext(
                /* [in][optional] */ TxnReplicator::IDataLossHandler * const dataLossHandler);

        protected:
            void OnStart();

        private:
            ktl::Task DoWorkAsync() noexcept;

        private:
            // Parent. Note that this can be pointing at nullptr.
            TxnReplicator::IDataLossHandler::SPtr dataLossHandlerSPtr_ = nullptr;

            // Result
            BOOLEAN isStateChanged_ = false;
        };
    }
}
