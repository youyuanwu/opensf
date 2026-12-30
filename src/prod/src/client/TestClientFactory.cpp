// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "TestClientFactory.h"

import std;

using namespace std;
using namespace ClientTest;
using namespace Common;
using namespace Api;

TestClientFactory::TestClientFactory(FabricNodeConfigSPtr config)
{
    clientSPtr_ = make_shared<MockFabricClientImpl>(config);
}

ErrorCode TestClientFactory::CreateLocalClientFactory(
    FabricNodeConfigSPtr const& config,
    IClientFactoryPtr &clientFactorPtr)
{
    shared_ptr<TestClientFactory> clientFactorySPtr(new TestClientFactory(move(config)));

    clientFactorPtr = RootedObjectPointer<IClientFactory>(clientFactorySPtr.get(), clientFactorySPtr->CreateComponentRoot());

    return ErrorCodeValue::Success;
}

ErrorCode TestClientFactory::CreateQueryClient(Api::IQueryClientPtr & queryClientPtr)
{
    queryClientPtr = RootedObjectPointer<IQueryClient>(nullptr, this->CreateComponentRoot());
    return ErrorCode::Success();
}

ErrorCode TestClientFactory::CreateSettingsClient(IClientSettingsPtr &clientSettingsPtr)
{
    clientSettingsPtr = RootedObjectPointer<IClientSettings>(nullptr, this->CreateComponentRoot());
    return ErrorCode::Success();
}

ErrorCode TestClientFactory::CreateServiceManagementClient(IServiceManagementClientPtr &servicemgmtPtr)
{
    servicemgmtPtr = RootedObjectPointer<IServiceManagementClient>(clientSPtr_.get(), this->CreateComponentRoot());
    return ErrorCode::Success();
}

ErrorCode TestClientFactory::CreateApplicationManagementClient(IApplicationManagementClientPtr &applicationmgmtPtr)
{
    applicationmgmtPtr = RootedObjectPointer<IApplicationManagementClient>(nullptr, this->CreateComponentRoot());
    return ErrorCode::Success();
}

ErrorCode TestClientFactory::CreateClusterManagementClient(Api::IClusterManagementClientPtr &clustermgmtPtr)
{
    clustermgmtPtr = RootedObjectPointer<IClusterManagementClient>(nullptr, this->CreateComponentRoot());
    return ErrorCode::Success();
}

ErrorCode TestClientFactory::CreateAccessControlClient(IAccessControlClientPtr & accessControlPtr)
{
    accessControlPtr = RootedObjectPointer<IAccessControlClient>(nullptr, this->CreateComponentRoot());
    return ErrorCode::Success();
}

ErrorCode TestClientFactory::CreateHealthClient(IHealthClientPtr &healthClientPtr)
{
    healthClientPtr = RootedObjectPointer<IHealthClient>(nullptr, this->CreateComponentRoot());
    return ErrorCode::Success();
}

ErrorCode TestClientFactory::CreatePropertyManagementClient(IPropertyManagementClientPtr &propertyMgmtClientPtr)
{
    propertyMgmtClientPtr = RootedObjectPointer<IPropertyManagementClient>(nullptr, this->CreateComponentRoot());
    return ErrorCode::Success();
}

ErrorCode TestClientFactory::CreateServiceGroupManagementClient(IServiceGroupManagementClientPtr &serviceGroupMgmtClientPtr)
{
    serviceGroupMgmtClientPtr = RootedObjectPointer<IServiceGroupManagementClient>(nullptr, this->CreateComponentRoot());
    return ErrorCode::Success();
}

ErrorCode TestClientFactory::CreateInfrastructureServiceClient(IInfrastructureServiceClientPtr &infraClientPtr)
{
    infraClientPtr = RootedObjectPointer<IInfrastructureServiceClient>(nullptr, this->CreateComponentRoot());
    return ErrorCode::Success();
}

ErrorCode TestClientFactory::CreateInternalInfrastructureServiceClient(IInternalInfrastructureServiceClientPtr &infraClientPtr)
{
    infraClientPtr = RootedObjectPointer<IInternalInfrastructureServiceClient>(nullptr, this->CreateComponentRoot());
    return ErrorCode::Success();
}

ErrorCode TestClientFactory::CreateTestManagementClient(ITestManagementClientPtr &testManagementClientPtr)
{
    testManagementClientPtr = RootedObjectPointer<ITestManagementClient>(nullptr, this->CreateComponentRoot());
    return ErrorCode::Success();
}

ErrorCode TestClientFactory::CreateTestManagementClientInternal(ITestManagementClientInternalPtr &testManagementClientInternalPtr)
{
    testManagementClientInternalPtr = RootedObjectPointer<ITestManagementClientInternal>(nullptr, this->CreateComponentRoot());
    return ErrorCode::Success();
}

ErrorCode TestClientFactory::CreateFaultManagementClient(IFaultManagementClientPtr &faultManagementClientPtr)
{
    faultManagementClientPtr = RootedObjectPointer<IFaultManagementClient>(nullptr, this->CreateComponentRoot());
    return ErrorCode::Success();
}

ErrorCode TestClientFactory::CreateFileStoreServiceClient(IFileStoreServiceClientPtr & fileStoreServiceClientPtr)
{
    fileStoreServiceClientPtr = RootedObjectPointer<IFileStoreServiceClient>(nullptr, this->CreateComponentRoot());
    return ErrorCode::Success();
}

ErrorCode TestClientFactory::CreateInternalFileStoreServiceClient(Api::IInternalFileStoreServiceClientPtr &internalFileStoreClientPtr)
{
    internalFileStoreClientPtr = RootedObjectPointer<IInternalFileStoreServiceClient>(nullptr, this->CreateComponentRoot());
    return ErrorCode::Success();
}

ErrorCode TestClientFactory::CreateImageStoreClient(Api::IImageStoreClientPtr &imageStoreClientPtr)
{
    imageStoreClientPtr = RootedObjectPointer<IImageStoreClient>(nullptr, this->CreateComponentRoot());
    return ErrorCode::Success();
}


ErrorCode TestClientFactory::CreateTestClient(ITestClientPtr &clientPtr)
{
    clientPtr = RootedObjectPointer<ITestClient>(nullptr, this->CreateComponentRoot());
    return ErrorCode::Success();
}

ErrorCode TestClientFactory::CreateInternalTokenValidationServiceClient(IInternalTokenValidationServiceClientPtr &clientPtr)
{
    clientPtr = RootedObjectPointer<IInternalTokenValidationServiceClient>(nullptr, this->CreateComponentRoot());
    return ErrorCode::Success();
}

ErrorCode TestClientFactory::CreateRepairManagementClient(IRepairManagementClientPtr &clientPtr)
{
    clientPtr = RootedObjectPointer<IRepairManagementClient>(nullptr, this->CreateComponentRoot());
    return ErrorCode::Success();
}

ErrorCode TestClientFactory::CreateComposeManagementClient(IComposeManagementClientPtr &clientPtr)
{
    clientPtr = RootedObjectPointer<IComposeManagementClient>(nullptr, this->CreateComponentRoot());
    return ErrorCode::Success();
}

ErrorCode TestClientFactory::CreateSecretStoreClient(ISecretStoreClientPtr &clientPtr)
{
    clientPtr = RootedObjectPointer<ISecretStoreClient>(nullptr, this->CreateComponentRoot());
    return ErrorCode::Success();
}

ErrorCode TestClientFactory::CreateResourceManagerClient(Api::IResourceManagerClientPtr &clientPtr)
{
    clientPtr = RootedObjectPointer<IResourceManagerClient>(nullptr, this->CreateComponentRoot());
    return ErrorCode::Success();
}

ErrorCode TestClientFactory::CreateResourceManagementClient(IResourceManagementClientPtr &clientPtr)
{
    clientPtr = RootedObjectPointer<IResourceManagementClient>(nullptr, this->CreateComponentRoot());
    return ErrorCode::Success();
}

ErrorCode TestClientFactory::CreateNetworkManagementClient(INetworkManagementClientPtr &clientPtr)
{
	clientPtr = RootedObjectPointer<INetworkManagementClient>(nullptr, this->CreateComponentRoot());
	return ErrorCode::Success();
}

ErrorCode TestClientFactory::CreateGatewayResourceManagerClient(IGatewayResourceManagerClientPtr &clientPtr)
{
    clientPtr = RootedObjectPointer<IGatewayResourceManagerClient>(nullptr, this->CreateComponentRoot());
    return ErrorCode::Success();
}
