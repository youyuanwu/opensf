// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Client
{
    //
    // This is a helper class for the creation of fabric client. This class maintains the
    // number of external 'uses' of the fabric client, and calls close on the client when the
    // last reference goes away.
    //
    class ClientFactory
        : public Api::IClientFactory
        , public Common::ComponentRoot
    {
    public:
        ClientFactory();
        virtual ~ClientFactory();

        static  Common::ErrorCode CreateClientFactory(
            std::uint16_t connectionStringSize,
#if !defined(PLATFORM_UNIX)
            __deref_in_ecount(connectionStringSize)
#endif
            /* [in][size_is(connectionStringSize)] */ wchar_t const * const *connectionStrings,
            /* [out] */ Api::IClientFactoryPtr &clientFactorPtr);

        static  Common::ErrorCode CreateClientFactory(
            std::uint16_t connectionStringSize,
#if !defined(PLATFORM_UNIX)
            __deref_in_ecount(connectionStringSize)
#endif
            /* [in][size_is(connectionStringSize)] */ wchar_t const * const *connectionStrings,
            Api::IServiceNotificationEventHandlerPtr const &,
            Api::IClientConnectionEventHandlerPtr const &,
            /* [out] */ Api::IClientFactoryPtr &clientFactorPtr);

        static Common::ErrorCode CreateClientFactory(
            std::vector<std::wstring> &&connectionStringList,
            /* [out] */ Api::IClientFactoryPtr &clientFactorPtr,
            bool useSscTls = false);

        static Common::ErrorCode CreateClientFactory(
            FabricClientImplSPtr const & fabricClientImpl,
            /* [out] */ Api::IClientFactoryPtr &clientFactorPtr);

        static Common::ErrorCode CreateLocalClientFactory(
            Common::FabricNodeConfigSPtr const&,
            /* [out] */ Api::IClientFactoryPtr &clientFactorPtr);

        static Common::ErrorCode CreateLocalClientFactory(
            Common::FabricNodeConfigSPtr const&,
            Transport::RoleMask::Enum clientRole,
            /* [out] */ Api::IClientFactoryPtr &clientFactorPtr);

        static Common::ErrorCode CreateLocalClientFactory(
            Common::FabricNodeConfigSPtr const&,
            Transport::RoleMask::Enum clientRole,
            Api::IServiceNotificationEventHandlerPtr const &,
            Api::IClientConnectionEventHandlerPtr const &,
            /* [out] */ Api::IClientFactoryPtr &clientFactorPtr);

        static Common::ErrorCode CreateLocalClientFactory(
            Api::IServiceNotificationEventHandlerPtr const &,
            Naming::INamingMessageProcessorSPtr const &,
            /* [out] */ Api::IClientFactoryPtr &clientFactorPtr);


        // This method is used by Http gateway to create fabric client where it has already authenticated
        // the incoming connection and wants to communicate with TCP gateway without requiring the client
        // to be authenticated again.
        static Common::ErrorCode CreateLocalClientFactory(
            Common::FabricNodeConfigSPtr const&,
            Transport::RoleMask::Enum clientRole,
            bool isClientRoleAuthorized,
            /* [out] */ Api::IClientFactoryPtr &clientFactorPtr);

        static ServiceModel::FabricClientSettings GetFabricClientDefaultSettings();

        Common::ErrorCode CreateQueryClient(/* [out] */ Api::IQueryClientPtr &);
        Common::ErrorCode CreateSettingsClient(/* [out] */ Api::IClientSettingsPtr &);
        Common::ErrorCode CreateServiceManagementClient(/* [out] */ Api::IServiceManagementClientPtr &);
        Common::ErrorCode CreateApplicationManagementClient(/* [out] */ Api::IApplicationManagementClientPtr &);
        Common::ErrorCode CreateClusterManagementClient(/* [out] */ Api::IClusterManagementClientPtr& );
        Common::ErrorCode CreateAccessControlClient(/* [out] */ Api::IAccessControlClientPtr &) override;
        Common::ErrorCode CreateHealthClient(/* [out] */ Api::IHealthClientPtr &);
        Common::ErrorCode CreatePropertyManagementClient(/* [out] */ Api::IPropertyManagementClientPtr &);
        Common::ErrorCode CreateServiceGroupManagementClient(/* [out] */ Api::IServiceGroupManagementClientPtr &);
        Common::ErrorCode CreateInfrastructureServiceClient(/* [out] */ Api::IInfrastructureServiceClientPtr &);
        Common::ErrorCode CreateInternalInfrastructureServiceClient(/* [out] */ Api::IInternalInfrastructureServiceClientPtr &);
        Common::ErrorCode CreateTestManagementClient(/* [out] */ Api::ITestManagementClientPtr &);
        Common::ErrorCode CreateTestManagementClientInternal(/* [out] */ Api::ITestManagementClientInternalPtr &);
        Common::ErrorCode CreateFaultManagementClient(/* [out] */ Api::IFaultManagementClientPtr &);
        Common::ErrorCode CreateImageStoreClient(/* [out] */ Api::IImageStoreClientPtr &);
        Common::ErrorCode CreateFileStoreServiceClient(/* [out] */ Api::IFileStoreServiceClientPtr &);
        Common::ErrorCode CreateInternalFileStoreServiceClient(/* [out] */ Api::IInternalFileStoreServiceClientPtr &);
        Common::ErrorCode CreateTestClient(/* [out] */ Api::ITestClientPtr &);
        Common::ErrorCode CreateInternalTokenValidationServiceClient(/* [out] */ Api::IInternalTokenValidationServiceClientPtr &);
        Common::ErrorCode CreateRepairManagementClient(/* [out] */ Api::IRepairManagementClientPtr &);
        Common::ErrorCode CreateComposeManagementClient(/* [out] */ Api::IComposeManagementClientPtr &);
        Common::ErrorCode CreateSecretStoreClient(/* [out] */ Api::ISecretStoreClientPtr &);
        Common::ErrorCode CreateResourceManagerClient(/* [out] */ Api::IResourceManagerClientPtr &);
        Common::ErrorCode CreateResourceManagementClient(/* [out] */ Api::IResourceManagementClientPtr &);
        Common::ErrorCode CreateNetworkManagementClient(/* [out] */ Api::INetworkManagementClientPtr &);
        Common::ErrorCode CreateGatewayResourceManagerClient(/* [out] */ Api::IGatewayResourceManagerClientPtr &);

    private:

        ClientFactory(FabricClientImplSPtr const & fabricClientImpl);

        static Common::ErrorCode ParseConnectionStringsParameter(
            std::uint16_t connectionStringsSize,
            wchar_t const * const *connectionStrings,
            /* [in][out] */ std::vector<std::wstring> & connectionStringList);

        Common::ErrorCode ValidateFabricClient();

        FabricClientImplSPtr fabricClientSPtr_;
        Common::ExclusiveLock lock_;
    };
}
