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
            KAsyncContextBase * const parentAsyncContext,
            KAsyncContextBase::CompletionCallback callback);
    };

    class TransactionalReplicator::AsyncChangeRoleContext : public Ktl::Com::FabricAsyncContextBase
    {
        K_FORCE_SHARED(AsyncChangeRoleContext)

    public:
        ktl::StatusCode StartChangeRole(
            FABRIC_EPOCH const & epoch,
            FABRIC_REPLICA_ROLE role,
            KAsyncContextBase * const parentAsyncContext,
            KAsyncContextBase::CompletionCallback callback);
    };

    class TransactionalReplicator::AsyncCloseContext : public Ktl::Com::FabricAsyncContextBase
    {
        K_FORCE_SHARED(AsyncCloseContext)

    public:
        ktl::StatusCode StartClose(
            KAsyncContextBase * const parentAsyncContext,
            KAsyncContextBase::CompletionCallback callback);
    };
}
