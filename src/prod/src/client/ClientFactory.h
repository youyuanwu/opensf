// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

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
            uint16 connectionStringSize,
#if !defined(PLATFORM_UNIX)
            __deref_in_ecount(connectionStringSize)
#endif
            wchar_t const * const *connectionStrings,
            Api::IClientFactoryPtr &clientFactorPtr);

        static  Common::ErrorCode CreateClientFactory(
            uint16 connectionStringSize,
#if !defined(PLATFORM_UNIX)
            __deref_in_ecount(connectionStringSize)
#endif
            wchar_t const * const *connectionStrings,
            Api::IServiceNotificationEventHandlerPtr const &,
            Api::IClientConnectionEventHandlerPtr const &,
            Api::IClientFactoryPtr &clientFactorPtr);

        static Common::ErrorCode CreateClientFactory(
            std::vector<std::wstring> &&connectionStringList,
            Api::IClientFactoryPtr &clientFactorPtr);

        static Common::ErrorCode CreateClientFactory(
            FabricClientImplSPtr const & fabricClientImpl,
            Api::IClientFactoryPtr &clientFactorPtr);

        static Common::ErrorCode CreateLocalClientFactory(
            Common::FabricNodeConfigSPtr const&,
            Api::IClientFactoryPtr &clientFactorPtr);

        static Common::ErrorCode CreateLocalClientFactory(
            Common::FabricNodeConfigSPtr const&,
            Transport::RoleMask::Enum clientRole,
            Api::IClientFactoryPtr &clientFactorPtr);

        static Common::ErrorCode CreateLocalClientFactory(
            Common::FabricNodeConfigSPtr const&,
            Transport::RoleMask::Enum clientRole,
            Api::IServiceNotificationEventHandlerPtr const &,
            Api::IClientConnectionEventHandlerPtr const &,
            Api::IClientFactoryPtr &clientFactorPtr);

        static Common::ErrorCode CreateLocalClientFactory(
            Api::IServiceNotificationEventHandlerPtr const &,
            Naming::INamingMessageProcessorSPtr const &,
            Api::IClientFactoryPtr &clientFactorPtr);


        // This method is used by Http gateway to create fabric client where it has already authenticated
        // the incoming connection and wants to communicate with TCP gateway without requiring the client
        // to be authenticated again.
        static Common::ErrorCode CreateLocalClientFactory(
            Common::FabricNodeConfigSPtr const&,
            Transport::RoleMask::Enum clientRole,
            bool isClientRoleAuthorized,
            Api::IClientFactoryPtr &clientFactorPtr);

        static ServiceModel::FabricClientSettings GetFabricClientDefaultSettings();

        Common::ErrorCode CreateQueryClient(Api::IQueryClientPtr &);
        Common::ErrorCode CreateSettingsClient(Api::IClientSettingsPtr &);
        Common::ErrorCode CreateServiceManagementClient(Api::IServiceManagementClientPtr &);
        Common::ErrorCode CreateApplicationManagementClient(Api::IApplicationManagementClientPtr &);
        Common::ErrorCode CreateClusterManagementClient(Api::IClusterManagementClientPtr& );
        Common::ErrorCode CreateAccessControlClient(Api::IAccessControlClientPtr &) override;
        Common::ErrorCode CreateHealthClient(Api::IHealthClientPtr &);
        Common::ErrorCode CreatePropertyManagementClient(Api::IPropertyManagementClientPtr &);
        Common::ErrorCode CreateServiceGroupManagementClient(Api::IServiceGroupManagementClientPtr &);
        Common::ErrorCode CreateInfrastructureServiceClient(Api::IInfrastructureServiceClientPtr &);
        Common::ErrorCode CreateInternalInfrastructureServiceClient(Api::IInternalInfrastructureServiceClientPtr &);
        Common::ErrorCode CreateTestManagementClient(Api::ITestManagementClientPtr &);
        Common::ErrorCode CreateTestManagementClientInternal(Api::ITestManagementClientInternalPtr &);
        Common::ErrorCode CreateFaultManagementClient(Api::IFaultManagementClientPtr &);
        Common::ErrorCode CreateImageStoreClient(Api::IImageStoreClientPtr &);
        Common::ErrorCode CreateFileStoreServiceClient(Api::IFileStoreServiceClientPtr &);
        Common::ErrorCode CreateInternalFileStoreServiceClient(Api::IInternalFileStoreServiceClientPtr &);
        Common::ErrorCode CreateTestClient(Api::ITestClientPtr &);
        Common::ErrorCode CreateInternalTokenValidationServiceClient(Api::IInternalTokenValidationServiceClientPtr &);
        Common::ErrorCode CreateRepairManagementClient(Api::IRepairManagementClientPtr &);
        Common::ErrorCode CreateComposeManagementClient(Api::IComposeManagementClientPtr &);
        Common::ErrorCode CreateSecretStoreClient(Api::ISecretStoreClientPtr &);
        Common::ErrorCode CreateResourceManagerClient(Api::IResourceManagerClientPtr &);
        Common::ErrorCode CreateResourceManagementClient(Api::IResourceManagementClientPtr &);
        Common::ErrorCode CreateNetworkManagementClient(Api::INetworkManagementClientPtr &);
        Common::ErrorCode CreateGatewayResourceManagerClient(Api::IGatewayResourceManagerClientPtr &);

    private:

        ClientFactory(FabricClientImplSPtr const & fabricClientImpl);

        static Common::ErrorCode ParseConnectionStringsParameter(
            uint16 connectionStringsSize,
            wchar_t const * const *connectionStrings,
            std::vector<std::wstring> & connectionStringList);

        Common::ErrorCode ValidateFabricClient();

        FabricClientImplSPtr fabricClientSPtr_;
        Common::ExclusiveLock lock_;
    };
}
