module;

#include "../../common/AsyncCallback.h"
#include "Reliability/Failover/fm/UpgradeContextTypes.h"

export module opensf.failover.fm.upgrades;

export namespace Reliability
{
    using ::Reliability::NodeUpgradeProgress;
    namespace FailoverManagerComponent
    {
        using ::Reliability::FailoverManagerComponent::ApplicationInfo;
        using ::Reliability::FailoverManagerComponent::ApplicationUpgrade;
        using ::Reliability::FailoverManagerComponent::ApplicationUpgradeContext;
        using ::Reliability::FailoverManagerComponent::BackgroundThreadContextUPtr;
        using ::Reliability::FailoverManagerComponent::DeactivateNodesContext;
        using ::Reliability::FailoverManagerComponent::FabricUpgrade;
        using ::Reliability::FailoverManagerComponent::FabricUpgradeContext;
        using ::Reliability::FailoverManagerComponent::FabricUpgradeManager;
        using ::Reliability::FailoverManagerComponent::UpgradeContext;
    }
}
