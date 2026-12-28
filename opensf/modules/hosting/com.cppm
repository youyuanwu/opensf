module;

#include "ServiceModel/InternalFabricTypes.h"
#include <FabricRuntime.h>
#include <FabricRuntime_.h>
#include "Common/ComProxyAsyncOperation.h"
#include "Common/ComStringResult.h"
#include "Common/ComponentRoot.h"
#include "Common/Guid.h"
#include "Hosting2/Hosting.RuntimePointers.h"
#include "Hosting2/FabricNodeContextResult.h"
#include "Hosting2/ComFabricNodeContextResult.h"
#include "Hosting2/ComProxyCodePackageHost.h"
#include "Hosting2/ComProxyStatefulServiceFactory.h"
#include "Hosting2/ComProxyStatelessServiceFactory.h"

export module opensf.hosting.com;

export using ::IFabricAsyncOperationCallback;
export using ::IFabricAsyncOperationContext;
export using ::IFabricCodePackageActivationContext;
export using ::IFabricCodePackageHost;
export using ::IFabricNodeContextResult2;
export using ::IFabricRuntime;
export using ::IFabricStatefulServiceReplica;
export using ::IFabricStatelessServiceInstance;
export using ::IFabricStringResult;

export namespace Common
{
    using ::Common::ComPointer;
    using ::Common::ComProxyAsyncOperation;
    using ::Common::ComStringResult;
    using ::Common::ComUnknownBase;
    using ::Common::ComUtility;
}

export namespace Hosting2
{
    using ::Hosting2::ComFabricNodeContextResult;
    using ::Hosting2::ComProxyCodePackageHost;
    using ::Hosting2::ComProxyStatefulServiceFactory;
    using ::Hosting2::ComProxyStatelessServiceFactory;
    using ::Hosting2::FabricNodeContextResult;
    using ::Hosting2::FabricNodeContextResultImplSPtr;
}
