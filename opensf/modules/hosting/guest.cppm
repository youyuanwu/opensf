//-----------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//-----------------------------------------------------------------------------

module;

#include "Common/ComImports.h"
#include <string>
#include <vector>
#include "Hosting2/GuestServiceTypes.h"
#include "Hosting2/ComDummyReplicator.h"
#include "Hosting2/ComGuestServiceInstance.h"
#include "Hosting2/ComGuestServiceReplica.h"

namespace Hosting2 { class ServicePackageInstanceIdentifier; }

export module opensf.hosting.guest;
import std;

using ::IFabricStatefulServiceFactory;
using ::IFabricStatefulServiceReplica;
using ::IFabricStatelessServiceFactory;
using ::IFabricStatelessServiceInstance;

namespace Common
{
    using ::Common::ComPointer;
    using ::Common::make_com;
}

namespace Hosting2
{
    using ::Hosting2::ComGuestServiceInstance;
    using ::Hosting2::ComGuestServiceReplica;
    using ::Hosting2::IGuestServiceTypeHost;
}

export namespace Hosting2
{
    Common::ComPointer<IFabricStatefulServiceFactory> CreateStatefulGuestServiceFactory(IGuestServiceTypeHost & host);
    Common::ComPointer<IFabricStatelessServiceFactory> CreateStatelessGuestServiceFactory(IGuestServiceTypeHost & host);

    class EndpointsHelper : Common::TextTraceComponent<Common::TraceTaskCodes::Hosting>
    {
    public:
        static Common::ErrorCode ConvertToJsonString(
            std::wstring const & serviceInfo,
            std::vector<ServiceModel::EndpointDescription> const & endpointDescriptions,
            /* [out] */ std::wstring & endpointsJsonString);
    };

    class ComCompletedOperationHelper
    {
    public:
        static HRESULT BeginCompletedComOperation(
            IFabricAsyncOperationCallback *callback,
            IFabricAsyncOperationContext **context)
        {
            auto operation = Common::make_com<Common::ComCompletedAsyncOperationContext>();
            auto hr = operation->Initialize(S_OK, Common::ComponentRootSPtr(), callback);
            if (FAILED(hr))
            {
                return Common::ComUtility::OnPublicApiReturn(hr);
            }

            return Common::ComUtility::OnPublicApiReturn(
                Common::ComAsyncOperationContext::StartAndDetach(std::move(operation), context));
        }

        static HRESULT EndCompletedComOperation(
            IFabricAsyncOperationContext *context)
        {
            return Common::ComCompletedAsyncOperationContext::End(context);
        }
    };

    class HelperUtilities
    {
    public:
        static std::wstring GetSecondaryCodePackageEventName(
            ServicePackageInstanceIdentifier const & servicePackageId,
            bool forPrimary,
            bool completionEventName);
    };
}

namespace Hosting2
{
    class ComStatefulGuestServiceTypeFactory :
        public IFabricStatefulServiceFactory,
        protected Common::ComUnknownBase,
        Common::TextTraceComponent<Common::TraceTaskCodes::Hosting>
    {
        DENY_COPY(ComStatefulGuestServiceTypeFactory)

        COM_INTERFACE_LIST1(
            ComStatefulGuestServiceTypeFactory,
            IID_IFabricStatefulServiceFactory,
            IFabricStatefulServiceFactory)

    public:
        ComStatefulGuestServiceTypeFactory(IGuestServiceTypeHost & typeHost);

        virtual ~ComStatefulGuestServiceTypeFactory();

        HRESULT STDMETHODCALLTYPE CreateReplica(
            /* [in] */ LPCWSTR serviceTypeName,
            /* [in] */ FABRIC_URI serviceName,
            /* [in] */ ULONG initializationDataLength,
            /* [size_is][in] */ const ::byte *initializationData,
            /* [in] */ FABRIC_PARTITION_ID partitionId,
            /* [in] */ FABRIC_REPLICA_ID replicaId,
            /* [retval][out] */ IFabricStatefulServiceReplica **serviceReplica) override;

    private:
        std::wstring traceId_;
        IGuestServiceTypeHost & typeHost_;
    };

    class ComStatelessGuestServiceTypeFactory :
        public IFabricStatelessServiceFactory,
        protected Common::ComUnknownBase,
        Common::TextTraceComponent<Common::TraceTaskCodes::Hosting>
    {
        DENY_COPY(ComStatelessGuestServiceTypeFactory)

        COM_INTERFACE_LIST1(
            ComStatelessGuestServiceTypeFactory,
            IID_IFabricStatelessServiceFactory,
            IFabricStatelessServiceFactory)

    public:
        ComStatelessGuestServiceTypeFactory(IGuestServiceTypeHost & typeHost);

        virtual ~ComStatelessGuestServiceTypeFactory();

        HRESULT STDMETHODCALLTYPE CreateInstance(
            /* [in] */ LPCWSTR serviceType,
            /* [in] */ FABRIC_URI serviceName,
            /* [in] */ ULONG initializationDataLength,
            /* [size_is][in] */ const ::byte *initializationData,
            /* [in] */ FABRIC_PARTITION_ID partitionId,
            /* [in] */ FABRIC_INSTANCE_ID instanceId,
            /* [retval][out] */ IFabricStatelessServiceInstance **serviceInstance) override;

    private:
        std::wstring traceId_;
        IGuestServiceTypeHost & typeHost_;
    };
}
