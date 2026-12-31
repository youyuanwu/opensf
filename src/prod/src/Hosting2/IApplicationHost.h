// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>

namespace Hosting2
{
    // The base interface for accessing an application host 
    class IApplicationHost
    {
        DENY_COPY(IApplicationHost);

    public:
        IApplicationHost() {}

        virtual bool IsLeaseExpired() = 0;

        virtual Common::AsyncOperationSPtr BeginGetFactoryAndCreateInstance(
            std::wstring const & runtimeId,
            ServiceModel::ServiceTypeIdentifier const & serviceTypeId,
            ServiceModel::ServicePackageActivationContext const & isolationContext,
            std::wstring const & serviceName,
            std::vector<std::byte> const & initializationData,
            Common::Guid const & partitionId,
            std::int64_t instanceId,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent) = 0;

        virtual Common::ErrorCode EndGetFactoryAndCreateInstance(
            Common::AsyncOperationSPtr const & operation,
            /* [out] */ Common::ComPointer<IFabricStatelessServiceInstance> & statelessService) = 0;

        virtual Common::AsyncOperationSPtr BeginGetFactoryAndCreateReplica(
            std::wstring const & runtimeId,
            ServiceModel::ServiceTypeIdentifier const & serviceTypeId,
            ServiceModel::ServicePackageActivationContext const & isolationContext,
            std::wstring const & serviceName,
            std::vector<std::byte> const & initializationData,
            Common::Guid const & partitionId,
            std::int64_t replicaId,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent) = 0;

        virtual Common::ErrorCode EndGetFactoryAndCreateReplica(
            Common::AsyncOperationSPtr const & operation,
            /* [out] */ Common::ComPointer<IFabricStatefulServiceReplica> & statefulService) = 0;

        virtual Common::ErrorCode GetHostInformation(
            std::wstring & nodeIdOut,
            std::uint64_t & nodeInstanceIdOut,
            std::wstring & hostIdOut,
            std::wstring & nodeNameOut) = 0;

        virtual Common::ErrorCode GetCodePackageActivationContext(
            /* [in] */ std::wstring const & runtimeId,
            /* [out] */ Common::ComPointer<IFabricCodePackageActivationContext> & codePackageActivationContext) = 0;

        virtual Common::ErrorCode GetCodePackageActivator(
            /* [out] */ Common::ComPointer<IFabricCodePackageActivator> & codePackageActivator) = 0;

        virtual Common::ErrorCode GetKtlSystem(
            /* [out] */ KtlSystem ** ktlSystem) = 0;

        virtual ~IApplicationHost() {}
    };
}
