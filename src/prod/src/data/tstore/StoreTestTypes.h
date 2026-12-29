#pragma once

#include "data/txnreplicator/FactoryTypes.h"
#include "Common/File.h"
#include "StoreTypes.h"
#include "Common/CommonConfig.h"
#include "data/testcommon/TestPartitionTypes.h"
#include "../txnreplicator/loggingreplicator/VersionManager.Public.h"

namespace TStoreTests
{
    using ::_delete;
}
#include "MockStateManager.h"
#include "TestTransactionContext.h"
#include "MockTransactionalReplicator.h"
#include "WriteTransaction.h"
#include "TStoreTestBase.h"
#include "TestStateSerializer.h"
#include "TestDictionaryChangeHandler.h"
