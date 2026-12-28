module;

#include <string>
#include "Common/GlobalFwd.h"
namespace Common { class ErrorCode; }
#include "ServiceModel/federation/NodeIdGenerator.h"

export module opensf.servicemodel.federation;
import opensf.servicemodel.configstores;

export namespace Federation
{
    using ::Federation::NodeIdGenerator;
}

export namespace ServiceModel
{
    using ::ServiceModel::ServiceModelConfig;
}
