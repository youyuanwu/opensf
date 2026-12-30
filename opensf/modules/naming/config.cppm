module;

import opensf.fabrictypes;
#include "Common/VariableArgument.h"
#include "ServiceModel/ReplicationConfigTypes.h"
#include "Naming/Constants.h"
#include "Naming/NamingConfig.h"

export module opensf.naming.config;

export namespace Naming
{
    using ::Naming::Constants;
    using ::Naming::NamingConfig;
    using ::Naming::NamingConfigSPtr;
}
