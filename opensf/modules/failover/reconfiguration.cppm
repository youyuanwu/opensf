module;

#include "Reliability/Failover/common/ReplicaTypes.h"
#include "Reliability/Failover/FailoverPointers.h"
#include "Reliability/Failover/common/FailoverUnitMessageBody.h"
#include "Reliability/Failover/common/FailoverUnitReplyMessageBody.h"
#include "Reliability/Failover/common/ConfigurationMessageBody.h"
#include "Reliability/Failover/common/ConfigurationReplyMessageBody.h"
#include "Reliability/Failover/common/DoReconfigurationMessageBody.h"
#include "Reliability/Failover/common/DeactivateMessageBody.h"
#include "Reliability/Failover/common/ActivateMessageBody.h"
#include "Reliability/Failover/common/ReplicaListMessageBody.h"
#include "Reliability/Failover/common/ReplicaMessageBody.h"
#include "Reliability/Failover/common/DeleteReplicaMessageBody.h"
#include "Reliability/Failover/common/RAReplicaMessageBody.h"
#include "Reliability/Failover/common/ReplicaReplyMessageBody.h"
#include "Reliability/Failover/common/GetLSNReplyMessageBody.h"

export module opensf.failover.reconfiguration;
import std;

template void Common::TextWriter::WriteLine<Reliability::FailoverUnitDescription const &>(
    Common::StringLiteral, Reliability::FailoverUnitDescription const &);
template std::wstring Common::detail::wformat_handler::operator()(Reliability::ReplicaListMessageBody const &) const;

export namespace Federation { using ::Federation::NodeId; }

export namespace Reliability
{
    using ::Reliability::ActivateMessageBody;
    using ::Reliability::ConfigurationMessageBody;
    using ::Reliability::ConfigurationReplyMessageBody;
    using ::Reliability::DeactivateMessageBody;
    using ::Reliability::DeleteReplicaMessageBody;
    using ::Reliability::DoReconfigurationMessageBody;
    using ::Reliability::FailoverUnitMessageBody;
    using ::Reliability::FailoverUnitReplyMessageBody;
    using ::Reliability::GetLSNReplyMessageBody;
    using ::Reliability::RAReplicaMessageBody;
    using ::Reliability::ReplicaDescription;
    using ::Reliability::ReplicaListMessageBody;
    using ::Reliability::ReplicaMessageBody;
    using ::Reliability::ReplicaReplyMessageBody;
}
