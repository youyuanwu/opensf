module;

#include "Common/AssertWF.h"
#include "Common/EnumTrace.h"
#include "Common/FormatHandler.h"
#include "ServiceModel/reliability/failover/FailoverUnitIdTypes.h"
#include "ServiceModel/reliability/failover/ServiceDescriptionTypes.h"
#include "Reliability/Failover/common/PersistenceState.h"
#include "Reliability/Failover/fm/StoreData.h"
#include "Reliability/Failover/fm/RepartitionType.h"
#include "Reliability/Failover/fm/RepartitionInfo.h"

export module opensf.failover.fm.records;

export namespace Reliability
{
    using ::Reliability::ConsistencyUnitDescription;
    using ::Reliability::FailoverUnitId;
    namespace PersistenceState
    {
        using ::Reliability::PersistenceState::Enum;
        using ::Reliability::PersistenceState::NoChange;
    }
    namespace FailoverManagerComponent
    {
        using ::Reliability::FailoverManagerComponent::RepartitionInfo;
        using ::Reliability::FailoverManagerComponent::StoreData;
        namespace RepartitionType { using ::Reliability::FailoverManagerComponent::RepartitionType::Enum; }
    }
}
