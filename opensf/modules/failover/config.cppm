module;

#include "Common/VariableArgument.h"
#include "Common/ComponentConfig.h"
#include "ServiceModel/reliability/replication/REPointers.h"
#include "ServiceModel/reliability/replication/REConfigMacros.h"
#include "ServiceModel/reliability/replication/REConfigBase.h"
#include "ServiceModel/reliability/replication/REConfigValues.h"
#include "ServiceModel/data/txnreplicator/TRConfigPointers.h"
#include "ServiceModel/data/txnreplicator/TRConfigMacros.h"
#include "ServiceModel/data/txnreplicator/TRConfigBase.h"
#include "ServiceModel/data/txnreplicator/TRConfigValues.h"
#include "ServiceModel/data/txnreplicator/SLConfigPointers.h"
#include "ServiceModel/data/txnreplicator/SLConfigMacros.h"
#include "ServiceModel/data/txnreplicator/SLConfigBase.h"
#include "ServiceModel/data/txnreplicator/SLConfigValues.h"
#include "Reliability/Failover/common/FailoverConfig.h"

export module opensf.failover.config;

export namespace Reliability { using ::Reliability::FailoverConfig; }
