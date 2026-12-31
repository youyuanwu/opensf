module;

#include "Reliability/Failover/common/ReplicaTypes.h"
#include "Reliability/Failover/common/FailoverUnitFlags.h"
#include "Reliability/Failover/common/PlbMovementIgnoredReasons.h"

export module opensf.failover.replicas;
import std;

// Parse the delayed writer overloads with the argument conversions visible.
template void Common::TextWriter::WriteLine<Reliability::FailoverUnitId const &>(
    Common::StringLiteral, Reliability::FailoverUnitId const &);
template std::wstring Common::detail::wformat_handler::operator()(Reliability::ReplicaRole::Enum const &) const;

export namespace Reliability
{
    using ::Reliability::ConsistencyUnitDescription;
    using ::Reliability::ConsistencyUnitId;
    using ::Reliability::Epoch;
    using ::Reliability::FailoverUnitDescription;
    using ::Reliability::FailoverUnitId;
    using ::Reliability::FailoverUnitInfo;
    using ::Reliability::PlbMovementIgnoredReasons;
    using ::Reliability::ReplicaDeactivationInfo;
    using ::Reliability::ReplicaDescription;
    using ::Reliability::ReplicaInfo;
    using ::Reliability::ReplicaUpMessageBody;
    using ::Reliability::ServiceDescription;
}

export namespace Reliability::FailoverUnitFlags { using ::Reliability::FailoverUnitFlags::Flags; }
