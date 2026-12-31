// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/KtlProxyAsyncOperation.h"
#include <cstdint>
#include "Common/ErrorCode.h"
#include "Common/KtlSF.Common.h"
#include "Common/NtStatusInterop.h"
#include "Common/WaitHandle.h"

import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

using namespace std;

namespace Common
{
    class FabricKtlServerWrapper;

    class KtlProxyTest
    {
    };

    class KtlTestServer 
        : public KAsyncContextBase // KTL Async Operation
    {
        friend FabricKtlServerWrapper;
        K_FORCE_SHARED(KtlTestServer)

    public:
        SfStatus KtlStartServer(
        /* [in] */ KAsyncContextBase* const ParentAsync,
        /* [in] */ KAsyncContextBase::CompletionCallback Completion)
        {
            Start(ParentAsync, Completion);
            return STATUS_SUCCESS;
        }

    private:
        void OnStart()
        {
            Complete(STATUS_INTERNAL_ERROR);
        }

        void OnReuse()
        {
        }
    };

    KtlTestServer::KtlTestServer() {}
    KtlTestServer::~KtlTestServer() {}

    class FabricKtlServerWrapper  // Fabric operation corresponding to the KTL operation
    {
    public:
        FabricKtlServerWrapper(KAllocator &allocator)
        {
            ktlServer_ = _new(0, allocator) KtlTestServer();
        }

        AsyncOperationSPtr BeginStart(
            /* [in] */ Common::AsyncCallback const& callback,
            /* [in] */ Common::AsyncOperationSPtr const& parent)
        {
            return AllocableAsyncOperation::CreateAndStart<FabricKtlServerOp>(
                ktlServer_->GetThisAllocator(),
                ktlServer_,
                callback,
                parent);
        }

        ErrorCode EndStart(
            /* [in] */ Common::AsyncOperationSPtr const& operation)
        {
            return FabricKtlServerOp::End(operation);
        }

    private:
        KtlTestServer::SPtr ktlServer_;

        class FabricKtlServerOp : public KtlProxyAsyncOperation
        {
        public:
            FabricKtlServerOp(
                KtlTestServer::SPtr server,
                AsyncCallback const& callback,
                AsyncOperationSPtr const& parent,
                KAsyncContextBase * const ParentAsyncContext = nullptr)
                : KtlProxyAsyncOperation(server.RawPtr(), ParentAsyncContext, callback, parent)
            {
            }

            static ErrorCode End(AsyncOperationSPtr const& operation)
            {
                auto op = AsyncOperation::End<FabricKtlServerOp>(operation);
                return op->Error;
            }

            SfStatus StartKtlAsyncOperation(
                /* [in] */ KAsyncContextBase* const parentAsyncContext,
                /* [in] */ KAsyncContextBase::CompletionCallback callback)
            {
                KtlTestServer* server = thisKtlOperation_.DownCast<KtlTestServer>();
                return server->KtlStartServer(
                    parentAsyncContext,
                    callback);
            }
        };
    };

    namespace KtlProxyTestSuite
    {
    struct Cases : KtlProxyTest
    {
        void ProxyAllocationAlignment();
        void TestOperation();
    };

    void Cases::ProxyAllocationAlignment()
    {
        auto & allocator = GetSFDefaultNonPagedKAllocator();
        auto storage = KtlProxyAsyncOperation::operator new(sizeof(KtlProxyAsyncOperation), allocator);
        auto address = reinterpret_cast<std::uintptr_t>(storage);
        KtlProxyAsyncOperation::operator delete(storage);
        expect(address % alignof(KtlProxyAsyncOperation) == 0u);
    }

    void Cases::TestOperation()
    {
        ManualResetEvent event;
        ErrorCode err;
        shared_ptr<FabricKtlServerWrapper> fabricServerSPtr = 
            make_shared<FabricKtlServerWrapper>(Common::GetSFDefaultKtlSystem().PagedAllocator());

        expect(fabricServerSPtr) << fatal;

        //
        // Not storing the AsyncOperationSPtr on stack, this makes sure that the fabric async operation manages
        // its own reference till the internal KTL async operation completes.
        //
        fabricServerSPtr->BeginStart
            ([&fabricServerSPtr, &event, &err](AsyncOperationSPtr const& operation)
            {
                err = fabricServerSPtr->EndStart(operation);
                event.Set();
            },
            AsyncOperationSPtr());

        event.WaitOne();

        expect(NtStatusInterop::Matches(err, STATUS_INTERNAL_ERROR)) << fatal;
    }

    static const boost::ut::suite<"KtlProxyTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "KtlProxyTestSuite/ProxyAllocationAlignment"_test = [] { Cases().ProxyAllocationAlignment(); };
        "KtlProxyTestSuite/TestOperation"_test = [] { Cases().TestOperation(); };
    };
    }

}
