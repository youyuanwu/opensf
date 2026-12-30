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
            Common::FabricNodeConfigSPtr const&,
            Api::IClientFactoryPtr &clientFactorPtr);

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
        Common::ErrorCode CreateFileStoreServiceClient(Api::IFileStoreServiceClientPtr &);
        Common::ErrorCode CreateInternalFileStoreServiceClient(Api::IInternalFileStoreServiceClientPtr &);
        Common::ErrorCode CreateImageStoreClient(Api::IImageStoreClientPtr &);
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
        TestClientFactory(Common::FabricNodeConfigSPtr config);

        Common::FabricNodeConfigSPtr config_;
        std::shared_ptr<MockFabricClientImpl> clientSPtr_;
    };
}
