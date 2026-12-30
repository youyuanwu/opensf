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

        virtual Common::ErrorCode CreateQueryClient(/* [out] */ IQueryClientPtr &) = 0;

        virtual Common::ErrorCode CreateSettingsClient(/* [out] */ IClientSettingsPtr &) = 0;

        virtual Common::ErrorCode CreateServiceManagementClient(/* [out] */ IServiceManagementClientPtr& ) = 0;

        virtual Common::ErrorCode CreateApplicationManagementClient(/* [out] */ IApplicationManagementClientPtr &) = 0;

        virtual Common::ErrorCode CreateClusterManagementClient(/* [out] */ IClusterManagementClientPtr& ) = 0;

        virtual Common::ErrorCode CreateAccessControlClient(/* [out] */ IAccessControlClientPtr &) = 0;

        virtual Common::ErrorCode CreateHealthClient(/* [out] */ IHealthClientPtr &) = 0;

        virtual Common::ErrorCode CreatePropertyManagementClient(/* [out] */ IPropertyManagementClientPtr &) = 0;

        virtual Common::ErrorCode CreateServiceGroupManagementClient(/* [out] */ IServiceGroupManagementClientPtr &) = 0;

        virtual Common::ErrorCode CreateInfrastructureServiceClient(/* [out] */ IInfrastructureServiceClientPtr &) = 0;

        virtual Common::ErrorCode CreateInternalInfrastructureServiceClient(/* [out] */ IInternalInfrastructureServiceClientPtr &) = 0;

        virtual Common::ErrorCode CreateTestManagementClient(/* [out] */ ITestManagementClientPtr &) = 0;

        virtual Common::ErrorCode CreateTestManagementClientInternal(/* [out] */ ITestManagementClientInternalPtr &) = 0;

        virtual Common::ErrorCode CreateFaultManagementClient(/* [out] */ IFaultManagementClientPtr &) = 0;

        virtual Common::ErrorCode CreateImageStoreClient(/* [out] */ IImageStoreClientPtr &) = 0;

        virtual Common::ErrorCode CreateFileStoreServiceClient(/* [out] */ IFileStoreServiceClientPtr &) = 0;

        virtual Common::ErrorCode CreateInternalFileStoreServiceClient(/* [out] */ IInternalFileStoreServiceClientPtr &) = 0;

        virtual Common::ErrorCode CreateTestClient(/* [out] */ ITestClientPtr &) = 0;

        virtual Common::ErrorCode CreateInternalTokenValidationServiceClient(/* [out] */ IInternalTokenValidationServiceClientPtr &) = 0;

        virtual Common::ErrorCode CreateRepairManagementClient(/* [out] */ IRepairManagementClientPtr& ) = 0;

        virtual Common::ErrorCode CreateComposeManagementClient(/* [out] */ IComposeManagementClientPtr& ) = 0;

        virtual Common::ErrorCode CreateSecretStoreClient(/* [out] */ ISecretStoreClientPtr&) = 0;

        virtual Common::ErrorCode CreateResourceManagerClient(/* [out] */ IResourceManagerClientPtr&) = 0;

        virtual Common::ErrorCode CreateResourceManagementClient(/* [out] */ IResourceManagementClientPtr&) = 0;

        virtual Common::ErrorCode CreateNetworkManagementClient(/* [out] */ INetworkManagementClientPtr& ) = 0;

        virtual Common::ErrorCode CreateGatewayResourceManagerClient(/* [out] */ IGatewayResourceManagerClientPtr&) = 0;
    };
}
