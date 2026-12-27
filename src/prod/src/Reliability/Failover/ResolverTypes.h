#pragma once

#include "Common/Event.h"
#include "Common/VersionRangeCollection.h"
#include "ServiceModel/reliability/failover/ServiceDescriptionTypes.h"
#include "fm/FederationTypes.h"
#include "FailoverPointers.h"
#include "IFederationWrapper.h"
#include "FederationWrapper.h"
#include "CacheMode.h"
#include "common/VersionedCuid.h"
#include "fm/ServiceTableUpdateMessageBody.h"

namespace Reliability { class IServiceTableEntryCache; }

#include "ServiceResolver.h"
