#pragma once

#include "data/txnreplicator/common/TransactionTypes.h"
#include "Common/Random.h"
#include "Common/Directory.h"

namespace Data
{
    namespace TestCommon
    {
        using ::_delete;
    }

    using ::_delete;
}

#include "ComAsyncOperationCallbackTestHelper.h"
#include "TestComStatefulServicePartition.h"
#include "TestComCodePackageActivationContext.h"
#include "TestStatefulServicePartition.h"
#include "TestRuntimeFolders.h"
#include "FileFormatTestHelper.h"

#define TEST_COMMIT_ASYNC(txnSPtr) \
    VERIFY_IS_TRUE(NT_SUCCESS(co_await txnSPtr->CommitAsync())) \

#define TEST_COMMIT_ASYNC_STATUS(txnSPtr, status) \
    VERIFY_ARE_EQUAL(co_await txnSPtr->CommitAsync(), status)
