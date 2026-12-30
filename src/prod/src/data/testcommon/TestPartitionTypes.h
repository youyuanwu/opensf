#pragma once

#include <KComAdapter.h>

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
    boost::ut::expect(ktl::status::succeeded(co_await txnSPtr->CommitAsync())) << boost::ut::fatal \

#define TEST_COMMIT_ASYNC_STATUS(txnSPtr, status) \
    boost::ut::expect((co_await txnSPtr->CommitAsync()) == status) << boost::ut::fatal
