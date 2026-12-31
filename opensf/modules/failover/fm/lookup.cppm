module;

#include "Common/AssertWF.h"
#include "Common/ComponentRoot.h"
#include "Common/RootedObject.h"
#include "Common/RwLock.h"
#include "Common/VersionRangeCollection.h"
#include "Common/FormatHandler.h"
#include "Common/StopwatchTime.h"
#include "Common/TextWriter.h"
#include "Common/Uri.h"
#include "ServiceModel/federation/NodeInstance.h"
#include "Transport/SendTargetTypes.h"
#include "Federation/NodeTypes.h"
#include "ServiceModel/reliability/failover/ServiceDescriptionTypes.h"
#include "Reliability/Failover/fm/ChangeNotificationMessageBody.h"
#include "Reliability/Failover/fm/ServiceLookupTable.h"
#include "Reliability/Failover/fm/ServiceTableUpdateMessageBody.h"

export module opensf.failover.fm.lookup;
import std;

// Parse the table destructor with the delayed libc++ hash requirements visible.
template std::unordered_map<Reliability::ConsistencyUnitId, Reliability::ServiceTableEntrySPtr,
    Reliability::ConsistencyUnitId::Hasher>::~unordered_map();

export namespace Reliability
{
    using ::Reliability::ChangeNotificationMessageBody;
    using ::Reliability::ConsistencyUnitId;
    using ::Reliability::ServiceLookupTable;
    using ::Reliability::ServiceTableEntry;
    using ::Reliability::ServiceTableEntrySPtr;
    using ::Reliability::ServiceTableUpdateMessageBody;
}

export namespace Federation { using ::Federation::NodeInstance; }
