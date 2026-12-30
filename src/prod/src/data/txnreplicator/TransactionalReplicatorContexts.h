#pragma once

#include "TransactionalReplicator.h"
#include <FabricAsyncContextBase.h>

namespace TxnReplicator
{
    class TransactionalReplicator::AsyncOpenContext : public Ktl::Com::FabricAsyncContextBase
    {
        K_FORCE_SHARED(AsyncOpenContext)

    public:
        ktl::StatusCode StartOpen(
            /* [in][optional] */ KAsyncContextBase * const parentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback callback);
    };

    class TransactionalReplicator::AsyncChangeRoleContext : public Ktl::Com::FabricAsyncContextBase
    {
        K_FORCE_SHARED(AsyncChangeRoleContext)

    public:
        ktl::StatusCode StartChangeRole(
            /* [in] */ FABRIC_EPOCH const & epoch,
            /* [in] */ FABRIC_REPLICA_ROLE role,
            /* [in][optional] */ KAsyncContextBase * const parentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback callback);
    };

    class TransactionalReplicator::AsyncCloseContext : public Ktl::Com::FabricAsyncContextBase
    {
        K_FORCE_SHARED(AsyncCloseContext)

    public:
        ktl::StatusCode StartClose(
            /* [in][optional] */ KAsyncContextBase * const parentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback callback);
    };
}
