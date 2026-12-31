module;

#include "Reliability/Failover/common/UpgradeTypes.h"
#include "Reliability/Failover/common/NodeDescription.h"
#include "Reliability/Failover/common/NodeActivateRequestMessageBody.h"
#include "Reliability/Failover/common/NodeDeactivateRequestMessageBody.h"
#include "Reliability/Failover/common/NodeActivateReplyMessageBody.h"
#include "Reliability/Failover/common/NodeDeactivateReplyMessageBody.h"
#include "Reliability/Failover/common/NodeFabricUpgradeReplyMessageBody.h"
#include "Reliability/Failover/common/NodeUpgradeReplyMessageBody.h"
#include "Reliability/Failover/common/NodeUpAckMessageBody.h"
#include "Reliability/Failover/common/NodeUpdateServiceReplyMessageBody.h"
#include "Reliability/Failover/common/ServiceTypeNotificationRequestMessageBody.h"
#include "Reliability/Failover/common/ServiceTypeNotificationReplyMessageBody.h"

export module opensf.failover.nodes;
import std;

template std::wstring Common::detail::wformat_handler::operator()(
    Common::StringLiteral, ServiceModel::VersionedServiceTypeIdentifier const &, std::wstring const &) const;

export namespace Common { using ::Common::FabricVersionInstance; }

export namespace ServiceModel
{
    using ::ServiceModel::ApplicationUpgradeSpecification;
    using ::ServiceModel::VersionedServiceTypeIdentifier;
}

export namespace Reliability
{
    using ::Reliability::NodeDescription;
    using ::Reliability::NodeActivateRequestMessageBody;
    using ::Reliability::NodeDeactivateRequestMessageBody;
    using ::Reliability::NodeActivateReplyMessageBody;
    using ::Reliability::NodeDeactivateReplyMessageBody;
    using ::Reliability::NodeFabricUpgradeReplyMessageBody;
    using ::Reliability::NodeUpgradeReplyMessageBody;
    using ::Reliability::NodeUpAckMessageBody;
    using ::Reliability::NodeUpdateServiceReplyMessageBody;
    using ::Reliability::ServiceTypeInfo;
    using ::Reliability::ServiceTypeNotificationRequestMessageBody;
    using ::Reliability::ServiceTypeNotificationReplyMessageBody;
    using ::Reliability::UpgradeDescription;
}
