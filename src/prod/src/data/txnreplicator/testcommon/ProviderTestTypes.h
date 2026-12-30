#pragma once

#include "data/txnreplicator/common/TransactionTypes.h"
#include "Common/AsyncOperation.h"
#include "Common/Directory.h"
#include "Common/Path.h"
#include "api/definitions/InterfacePointers.h"
#include "data/utilities/AsyncLock.h"
#include "data/txnreplicator/statemanager/StateManager.Public.h"
#include "data/utilities/FileTypes.h"

namespace TxnReplicator::TestCommon { using ::_delete; }

#include "VersionedState.h"
#include "TestBackupAsyncOperation.h"
#include "TestRestoreAsyncOperation.h"
#include "TestBackupCallbackHandler.h"
#include "TestOperationDataStream.h"
#include "TestStateProviderProperties.h"
#include "TestLockContext.h"
#include "TestStateProvider.h"
#include "TestStateProvider.UndoOperationData.h"
#include "TestStateProviderFactory.h"
#include "NoopStateProvider.h"
#include "NoopStateProviderFactory.h"
#include "TestDataLossHandler.h"
