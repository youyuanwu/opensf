#pragma once

#include "MetadataTypes.h"
#include "data/utilities/CollectionTypes.h"
#include "data/utilities/StatusConverter.h"
#include "../common/TransactionCore.h"
#include "FactoryArguments.h"
#include "IStateProvider2Factory.h"
#include "TracingHeaders.h"
#include "Helper.h"

namespace Data::StateManager
{
    class MetadataManager;
    class StateManagerTransactionContext;
}

#include "StateManagerLockMode.h"
#include "OperationType.h"
#include "StateManagerLockContext.h"
#include "StateManagerTransactionContext.h"
#include "ApiDispatcher.h"
#include "MetadataManager.h"
