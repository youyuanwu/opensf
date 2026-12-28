module;

#include "ServiceModel/InternalFabricTypes.h"
#include <FabricRuntime.h>
#include <FabricRuntime_.h>
#include "Common/ComAsyncOperationContext.h"
#include "Common/ComAsyncOperationWaiter.h"
#include "Common/ComComponentRoot.h"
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
#include "Hosting2/GuestServiceTypes.h"
#include "Hosting2/ComDummyReplicator.h"
#include "Hosting2/ComGuestServiceInstance.h"
#include "Hosting2/ComGuestServiceReplica.h"
#include "ServiceModel/PublicApiHelper.h"
#include "ServiceGroup/Service/ServiceGroup.InternalPublic.h"

export module opensf.hosting.com;

export using ::CreateServiceGroupFactoryBuilder;
export using ::GUID;
export using ::IUnknown;
export using ::IID_IUnknown;
export using ::IID_IFabricCodePackageHost;
export using ::IID_IFabricNodeContextResult2;
export using ::IFabricAsyncOperationCallback;
export using ::IFabricAsyncOperationContext;
export using ::IFabricCodePackageActivationContext;
export using ::IFabricCodePackageHost;
export using ::IFabricNodeContextResult2;
export using ::IFabricPrimaryReplicator;
export using ::IFabricReplicator;
export using ::IFabricRuntime;
export using ::IFabricServiceGroupFactory;
export using ::IFabricServiceGroupFactoryBuilder;
export using ::IFabricStatefulServicePartition;
export using ::IFabricStatefulServicePartition2;
export using ::IFabricStatefulServiceReplica;
export using ::IFabricStatelessServiceInstance;
export using ::IFabricStatelessServicePartition;
export using ::IFabricStatelessServicePartition2;
export using ::IFabricStringResult;
export using ::IID_IFabricReplicator;

export namespace Common
{
    using ::Common::ComAsyncOperationContext;
    using ::Common::ComAsyncOperationWaiter;
    using ::Common::ComComponentRoot;
    using ::Common::ComPointer;
    using ::Common::ComProxyAsyncOperation;
    using ::Common::ComStringResult;
    using ::Common::ComUnknownBase;
    using ::Common::ComUtility;
    using ::Common::make_com;
}

export namespace ServiceModel
{
    using ::ServiceModel::PublicApiHelper;
}

export namespace Hosting2
{
    inline constexpr auto InfiniteComTimeout = INFINITE;
    inline const auto StatelessGroupFactoryId = IID_InternalStatelessServiceGroupFactory;
    inline const auto StatefulGroupFactoryId = IID_InternalIStatefulServiceGroupFactory;

    // End methods query the concrete operation by its class ID.
    template<class TOperation, GUID const & ClassId>
    class HostComAsyncOperationContext : public Common::ComAsyncOperationContext
    {
        COM_INTERFACE_LIST2(
            HostComAsyncOperationContext,
            IID_IFabricAsyncOperationContext,
            IFabricAsyncOperationContext,
            ClassId,
            TOperation)

    public:
        static Common::ComPointer<TOperation> Create()
        {
            Common::ComPointer<TOperation> operation;
            operation.SetNoAddRef(new TOperation());
            return operation;
        }

        static Common::ComPointer<TOperation> FromContext(IFabricAsyncOperationContext * context)
        {
            return Common::ComPointer<TOperation>(context, ClassId);
        }
    };

    using ::Hosting2::ComFabricNodeContextResult;
    using ::Hosting2::ComDummyReplicator;
    using ::Hosting2::ComGuestServiceInstance;
    using ::Hosting2::ComGuestServiceReplica;
    using ::Hosting2::ComProxyCodePackageHost;
    using ::Hosting2::ComProxyStatefulServiceFactory;
    using ::Hosting2::ComProxyStatelessServiceFactory;
    using ::Hosting2::FabricNodeContextResult;
    using ::Hosting2::FabricNodeContextResultImplSPtr;
    using ::Hosting2::IGuestServiceInstance;
    using ::Hosting2::IGuestServiceReplica;
    using ::Hosting2::IGuestServiceTypeHost;

    inline Common::ComPointer<ComDummyReplicator> CreateGuestReplicator(
        std::wstring const & serviceName, Common::Guid const & partitionId, FABRIC_REPLICA_ID replicaId)
    {
        return Common::make_com<ComDummyReplicator>(serviceName, partitionId, replicaId);
    }
}
