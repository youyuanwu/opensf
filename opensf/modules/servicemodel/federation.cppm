module;

#include "Common/VariableArgument.h"
#include "Common/CommonConfig.h"
#include "Common/Global.h"
#include "ServiceModel/ServiceModelConfig.h"
#include "ServiceModel/federation/NodeIdGenerator.h"

export module opensf.servicemodel.federation;

export namespace Federation
{
    using ::Federation::NodeIdGenerator;
}

export namespace ServiceModel
{
    using ::ServiceModel::ServiceModelConfig;
}
