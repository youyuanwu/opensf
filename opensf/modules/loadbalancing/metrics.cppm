module;

#include <functional>
#include "Common/AssertWF.h"
#include "Common/Global.h"
#include "Common/VariableArgument.h"
#include "Reliability/LoadBalancing/LoadEntry.h"
#include "Reliability/LoadBalancing/Metric.h"

export module opensf.loadbalancing.metrics;

export namespace Reliability::LoadBalancingComponent
{
    using ::Reliability::LoadBalancingComponent::DynamicBitSet;
    using ::Reliability::LoadBalancingComponent::LoadEntry;
    using ::Reliability::LoadBalancingComponent::Metric;
    using ::Reliability::LoadBalancingComponent::ServiceMetric;
    using ::Reliability::LoadBalancingComponent::WriteToTextWriter;
}
