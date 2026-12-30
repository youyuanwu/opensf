// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "MockFabricClientImpl.h"
#include "api/definitions/IClientFactory.h"

namespace ClientTest
{
    class TestClientFactory
        : public Api::IClientFactory
        , public Common::ComponentRoot
    {
        DENY_COPY(TestClientFactory)
    public:
        TestClientFactory();
        virtual ~TestClientFactory() {};

        static Common::ErrorCode CreateLocalClientFactory(
            /* [in] */ Common::FabricNodeConfigSPtr const&,
            /* [out] */ Api::IClientFactoryPtr &clientFactorPtr);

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
        Common::ErrorCode CreateFileStoreServiceClient(/* [out] */ Api::IFileStoreServiceClientPtr &);
        Common::ErrorCode CreateInternalFileStoreServiceClient(/* [out] */ Api::IInternalFileStoreServiceClientPtr &);
        Common::ErrorCode CreateImageStoreClient(/* [out] */ Api::IImageStoreClientPtr &);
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
        TestClientFactory(/* [in] */ Common::FabricNodeConfigSPtr config);

        Common::FabricNodeConfigSPtr config_;
        std::shared_ptr<MockFabricClientImpl> clientSPtr_;
    };
}
