#pragma once

#include "FailoverUnitTypes.h"
#include "Transport/TransportFwd.h"
#include "Reliability/Failover/common/FailoverUnitMessageBody.h"
#include "Reliability/Failover/common/FailoverUnitReplyMessageBody.h"
#include "Reliability/Failover/common/ConfigurationMessageBody.h"
#include "Reliability/Failover/common/ConfigurationReplyMessageBody.h"
#include "Reliability/Failover/common/DoReconfigurationMessageBody.h"
#include "Reliability/Failover/common/ReplicaReplyMessageBody.h"
#include "Reliability/Failover/common/ReplicaListMessageBody.h"

namespace Reliability { class RSMessage; }

#include "SendMessageAction.h"
#include "FailoverUnitMessageProcessor.h"
#include "FailoverUnitMessageTask.h"
