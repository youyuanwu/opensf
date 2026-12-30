#pragma once

import opensf.fabrictypes.internal;
#include "Common/FabricComponent.h"
#include "Reliability/Replication/ReplicationPointers.h"

class KtlSystem;
namespace Common { class ComponentRoot; }
namespace Data::Log { class LogManager; }

#include "TransactionalReplicatorPointers.h"
#include "ITransactionalReplicatorFactory.h"
