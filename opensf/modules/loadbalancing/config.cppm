module;

#include "Common/ComponentConfig.h"
#include "Common/VariableArgument.h"
#include "Common/Global.h"
#include "Reliability/LoadBalancing/Constants.h"
#include "Reliability/LoadBalancing/PLBConfig.h"

export module opensf.loadbalancing.config;

export namespace Reliability::LoadBalancingComponent
{
    using ::Reliability::LoadBalancingComponent::Constants;
    using ::Reliability::LoadBalancingComponent::PLBConfig;
}
