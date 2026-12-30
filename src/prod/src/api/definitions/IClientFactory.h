// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Api
{
    class IClientFactory
    {
    public:
        virtual ~IClientFactory() {};

        virtual Common::ErrorCode CreateQueryClient(IQueryClientPtr &) = 0;

        virtual Common::ErrorCode CreateSettingsClient(IClientSettingsPtr &) = 0;

        virtual Common::ErrorCode CreateServiceManagementClient(IServiceManagementClientPtr& ) = 0;

        virtual Common::ErrorCode CreateApplicationManagementClient(IApplicationManagementClientPtr &) = 0;

        virtual Common::ErrorCode CreateClusterManagementClient(IClusterManagementClientPtr& ) = 0;

        virtual Common::ErrorCode CreateAccessControlClient(IAccessControlClientPtr &) = 0;

        virtual Common::ErrorCode CreateHealthClient(IHealthClientPtr &) = 0;

        virtual Common::ErrorCode CreatePropertyManagementClient(IPropertyManagementClientPtr &) = 0;

        virtual Common::ErrorCode CreateServiceGroupManagementClient(IServiceGroupManagementClientPtr &) = 0;

        virtual Common::ErrorCode CreateInfrastructureServiceClient(IInfrastructureServiceClientPtr &) = 0;

        virtual Common::ErrorCode CreateInternalInfrastructureServiceClient(IInternalInfrastructureServiceClientPtr &) = 0;

        virtual Common::ErrorCode CreateTestManagementClient(ITestManagementClientPtr &) = 0;

        virtual Common::ErrorCode CreateTestManagementClientInternal(ITestManagementClientInternalPtr &) = 0;

        virtual Common::ErrorCode CreateFaultManagementClient(IFaultManagementClientPtr &) = 0;

        virtual Common::ErrorCode CreateImageStoreClient(IImageStoreClientPtr &) = 0;

        virtual Common::ErrorCode CreateFileStoreServiceClient(IFileStoreServiceClientPtr &) = 0;

        virtual Common::ErrorCode CreateInternalFileStoreServiceClient(IInternalFileStoreServiceClientPtr &) = 0;

        virtual Common::ErrorCode CreateTestClient(ITestClientPtr &) = 0;

        virtual Common::ErrorCode CreateInternalTokenValidationServiceClient(IInternalTokenValidationServiceClientPtr &) = 0;

        virtual Common::ErrorCode CreateRepairManagementClient(IRepairManagementClientPtr& ) = 0;

        virtual Common::ErrorCode CreateComposeManagementClient(IComposeManagementClientPtr& ) = 0;

        virtual Common::ErrorCode CreateSecretStoreClient(ISecretStoreClientPtr&) = 0;

        virtual Common::ErrorCode CreateResourceManagerClient(IResourceManagerClientPtr&) = 0;

        virtual Common::ErrorCode CreateResourceManagementClient(IResourceManagementClientPtr&) = 0;

        virtual Common::ErrorCode CreateNetworkManagementClient(INetworkManagementClientPtr& ) = 0;

        virtual Common::ErrorCode CreateGatewayResourceManagerClient(IGatewayResourceManagerClientPtr&) = 0;
    };
}
