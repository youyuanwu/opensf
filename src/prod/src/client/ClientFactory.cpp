// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "FabricClientTypes.h"
#include "Common/ParameterValidator.h"
#include "api/definitions/IClientFactory.h"
#include "ClientFactory.h"

import std;
import opensf.common.tracing;
import opensf.common.strings;
import opensf.os.environment;

using Naming::INamingMessageProcessorSPtr;
using namespace Common;
using namespace Api;
using namespace Client;
using namespace Transport;

ClientFactory::ClientFactory()
    : fabricClientSPtr_()
    , lock_()
{
}

ClientFactory::ClientFactory(FabricClientImplSPtr const & fabricClientImpl)
    : fabricClientSPtr_(fabricClientImpl)
    , lock_()
{
}

ClientFactory::~ClientFactory()
{
    if (fabricClientSPtr_)
    {
        fabricClientSPtr_->Close();
    }
}

ErrorCode ClientFactory::CreateClientFactory(
    std::uint16_t connectionStringSize,
    /* [in][size_is(connectionStringSize)] */ wchar_t const * const *connectionStrings,
    /* [out] */ IClientFactoryPtr &clientFactoryPtr)
{
    return CreateClientFactory(
        connectionStringSize,
        connectionStrings,
        IServiceNotificationEventHandlerPtr(),
        IClientConnectionEventHandlerPtr(),
        clientFactoryPtr);
}

ErrorCode ClientFactory::CreateClientFactory(
    std::uint16_t connectionStringSize,
    /* [in][size_is(connectionStringSize)] */ wchar_t const * const *connectionStrings,
    IServiceNotificationEventHandlerPtr const & notificationHandler,
    IClientConnectionEventHandlerPtr const & connectionHandler,
    /* [out] */ IClientFactoryPtr &clientFactoryPtr)
{
    if (connectionStringSize == 0 || connectionStrings == NULL)
    {
        return ErrorCodeValue::InvalidArgument;
    }

    std::vector<std::wstring> connectionStringList;
    auto error = ParseConnectionStringsParameter(
        connectionStringSize,
        connectionStrings,
        connectionStringList);

    if (!error.IsSuccess()) { return error; }

    // Snapshot the choice once for this address-based COM client, not on credential refresh.
    bool useSscTls = false;
    auto value = opensf::os::getenv("OPENSF_FABRIC_CLIENT_USE_SSC_TLS");
    if (value)
    {
        useSscTls = *value == "1" || StringUtility::AreEqualCaseInsensitive(*value, "true");
        if (!useSscTls && *value != "0" && !StringUtility::AreEqualCaseInsensitive(*value, "false"))
            return ErrorCode(ErrorCodeValue::InvalidConfiguration, L"OPENSF_FABRIC_CLIENT_USE_SSC_TLS must be true, false, 1 or 0");
    }
    else if (value.error() != std::errc::no_such_file_or_directory)
    {
        return ErrorCode(ErrorCodeValue::InvalidConfiguration, L"Cannot read OPENSF_FABRIC_CLIENT_USE_SSC_TLS");
    }

    return CreateClientFactory(
        std::make_shared<FabricClientImpl>(
            std::move(connectionStringList),
            notificationHandler,
            connectionHandler,
            useSscTls),
        clientFactoryPtr);
}

ErrorCode ClientFactory::CreateClientFactory(
    std::vector<std::wstring> &&connectionStringList,
    /* [out] */ IClientFactoryPtr &clientFactoryPtr,
    bool useSscTls)
{
    return CreateClientFactory(std::make_shared<FabricClientImpl>(std::move(connectionStringList),
        IServiceNotificationEventHandlerPtr(), IClientConnectionEventHandlerPtr(), useSscTls), clientFactoryPtr);
}

ErrorCode ClientFactory::CreateClientFactory(
    FabricClientImplSPtr const & fabricClientImpl,
    /* [out] */ IClientFactoryPtr & clientFactoryPtr)
{
    std::shared_ptr<ClientFactory> clientFactorySPtr(new ClientFactory(fabricClientImpl));

    clientFactoryPtr = RootedObjectPointer<IClientFactory>(clientFactorySPtr.get(), clientFactorySPtr->CreateComponentRoot());

    return ErrorCode::Success();
}

ErrorCode ClientFactory::CreateLocalClientFactory(
    FabricNodeConfigSPtr const& config,
    /* [out] */ IClientFactoryPtr &clientFactoryPtr)
{
    return CreateLocalClientFactory(config, RoleMask::None, clientFactoryPtr);
}

ErrorCode ClientFactory::CreateLocalClientFactory(
    FabricNodeConfigSPtr const& config,
    RoleMask::Enum role,
    /* [out] */ IClientFactoryPtr &clientFactoryPtr)
{
    return CreateClientFactory(std::make_shared<FabricClientImpl>(config, role), clientFactoryPtr);
}

ErrorCode ClientFactory::CreateLocalClientFactory(
    FabricNodeConfigSPtr const& config,
    RoleMask::Enum clientRole,
    IServiceNotificationEventHandlerPtr const & notificationHandler,
    IClientConnectionEventHandlerPtr const & connectionHandler,
    /* [out] */ Api::IClientFactoryPtr &clientFactoryPtr)
{
    return CreateClientFactory(
        std::make_shared<FabricClientImpl>(
            config,
            clientRole,
            notificationHandler,
            connectionHandler),
        clientFactoryPtr);
}

ErrorCode ClientFactory::CreateLocalClientFactory(
    IServiceNotificationEventHandlerPtr const & notificationHandler,
    INamingMessageProcessorSPtr const & namingMessageProcessor,
    /* [out] */ Api::IClientFactoryPtr &clientFactoryPtr)
{
    return CreateClientFactory(
        std::make_shared<FabricClientImpl>(
            namingMessageProcessor,
            notificationHandler,
            IClientConnectionEventHandlerPtr()),
        clientFactoryPtr);
}

ErrorCode ClientFactory::CreateLocalClientFactory(
    FabricNodeConfigSPtr const& config,
    RoleMask::Enum clientRole,
    bool isClientRoleAuthorized,
    /* [out] */ IClientFactoryPtr &clientFactoryPtr)
{
    return CreateClientFactory(std::make_shared<FabricClientImpl>(config, clientRole, isClientRoleAuthorized), clientFactoryPtr);
}

ErrorCode ClientFactory::ParseConnectionStringsParameter(
    std::uint16_t connectionStringsSize,
    wchar_t const * const *connectionStrings,
    /* [in][out] */ std::vector<std::wstring> & connectionStringList)
{
    if (connectionStrings == NULL)
    {
        return ErrorCodeValue::InvalidAddress;
    }

    if (connectionStringsSize < 0)
    {
        return ErrorCodeValue::InvalidArgument;
    }

    for(std::size_t i = 0; i < connectionStringsSize; i++)
    {
        auto rawConnectionString = connectionStrings[i];
        auto error = ParameterValidator::IsValid(
            rawConnectionString,
            ParameterValidator::MinStringSize,
            ParameterValidator::MaxConnectionStringSize);

        if (!error.IsSuccess())
        {
            return error;
        }

        std::wstring connectionString(rawConnectionString);
        connectionStringList.push_back(std::move(connectionString));
    }

    return ErrorCode::Success();
}

ServiceModel::FabricClientSettings ClientFactory::GetFabricClientDefaultSettings()
{
    std::wstring traceId(Guid::Empty().ToString());
    FabricClientInternalSettings settings(traceId);
    return settings.GetSettings();
}

ErrorCode ClientFactory::ValidateFabricClient()
{
    if (!fabricClientSPtr_)
    {
        return ErrorCodeValue::NotImplemented;
    }

    if (fabricClientSPtr_->State.Value == FabricComponentState::Closing ||
        fabricClientSPtr_->State.Value == FabricComponentState::Closed ||
        fabricClientSPtr_->State.Value == FabricComponentState::Aborted)
    {
        return ErrorCodeValue::FabricComponentAborted;
    }

    return ErrorCode::Success();
}

ErrorCode ClientFactory::CreateQueryClient(/* [out] */ IQueryClientPtr &queryClientPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        queryClientPtr = RootedObjectPointer<IQueryClient>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }

    return error;
}

ErrorCode ClientFactory::CreateSettingsClient(/* [out] */ IClientSettingsPtr &clientSettingsPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        clientSettingsPtr = RootedObjectPointer<IClientSettings>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }

    return error;
}

ErrorCode ClientFactory::CreateServiceManagementClient(/* [out] */ IServiceManagementClientPtr &servicemgmtPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        servicemgmtPtr = RootedObjectPointer<IServiceManagementClient>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }
    return error;
}

ErrorCode ClientFactory::CreateApplicationManagementClient(/* [out] */ IApplicationManagementClientPtr &applicationmgmtPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        applicationmgmtPtr = RootedObjectPointer<IApplicationManagementClient>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }

    return error;
}

ErrorCode ClientFactory::CreateClusterManagementClient(/* [out] */ Api::IClusterManagementClientPtr &clustermgmtPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        clustermgmtPtr = RootedObjectPointer<IClusterManagementClient>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }

    return error;
}

ErrorCode ClientFactory::CreateHealthClient(/* [out] */ IHealthClientPtr &healthClientPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        healthClientPtr = RootedObjectPointer<IHealthClient>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }

    return error;
}

ErrorCode ClientFactory::CreatePropertyManagementClient(/* [out] */ IPropertyManagementClientPtr &propertyMgmtClientPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        propertyMgmtClientPtr = RootedObjectPointer<IPropertyManagementClient>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }

    return error;
}

ErrorCode ClientFactory::CreateServiceGroupManagementClient(/* [out] */ IServiceGroupManagementClientPtr &serviceGroupMgmtClientPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        serviceGroupMgmtClientPtr = RootedObjectPointer<IServiceGroupManagementClient>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }

    return error;
}

ErrorCode ClientFactory::CreateInfrastructureServiceClient(/* [out] */ IInfrastructureServiceClientPtr &infraClientPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        infraClientPtr = RootedObjectPointer<IInfrastructureServiceClient>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }

    return error;
}

ErrorCode ClientFactory::CreateInternalInfrastructureServiceClient(/* [out] */ IInternalInfrastructureServiceClientPtr &infraClientPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        infraClientPtr = RootedObjectPointer<IInternalInfrastructureServiceClient>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }

    return error;
}

ErrorCode ClientFactory::CreateTestManagementClient(/* [out] */ ITestManagementClientPtr &testManagementClientPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        testManagementClientPtr = RootedObjectPointer<ITestManagementClient>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }

    return error;
}

ErrorCode ClientFactory::CreateTestManagementClientInternal(/* [out] */ ITestManagementClientInternalPtr &testManagementClientInternalPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        testManagementClientInternalPtr = RootedObjectPointer<ITestManagementClientInternal>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }

    return error;
}

ErrorCode ClientFactory::CreateFaultManagementClient(/* [out] */ IFaultManagementClientPtr &faultManagementClientPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        faultManagementClientPtr = RootedObjectPointer<IFaultManagementClient>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }

    return error;
}

ErrorCode ClientFactory::CreateImageStoreClient(/* [out] */ IImageStoreClientPtr & fileImageStoreClientPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        fileImageStoreClientPtr = RootedObjectPointer<IImageStoreClient>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }

    return error;
}

ErrorCode ClientFactory::CreateFileStoreServiceClient(/* [out] */ IFileStoreServiceClientPtr & fileStoreServiceClientPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        fileStoreServiceClientPtr = RootedObjectPointer<IFileStoreServiceClient>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }

    return error;
}

ErrorCode ClientFactory::CreateInternalFileStoreServiceClient(/* [out] */ IInternalFileStoreServiceClientPtr & fileStoreServiceClientPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        fileStoreServiceClientPtr = RootedObjectPointer<IInternalFileStoreServiceClient>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }

    return error;
}

ErrorCode ClientFactory::CreateTestClient(/* [out] */ ITestClientPtr &clientPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        clientPtr = RootedObjectPointer<ITestClient>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }

    return error;
}

ErrorCode ClientFactory::CreateInternalTokenValidationServiceClient(/* [out] */ IInternalTokenValidationServiceClientPtr &clientPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        clientPtr = RootedObjectPointer<IInternalTokenValidationServiceClient>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }

    return error;
}

ErrorCode ClientFactory::CreateAccessControlClient(IAccessControlClientPtr & clientPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        clientPtr = RootedObjectPointer<IAccessControlClient>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }

    return error;
}

ErrorCode ClientFactory::CreateRepairManagementClient(/* [out] */ IRepairManagementClientPtr &clientPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        clientPtr = RootedObjectPointer<IRepairManagementClient>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }

    return error;
}

ErrorCode ClientFactory::CreateComposeManagementClient(/* [out] */ IComposeManagementClientPtr &clientPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        clientPtr = RootedObjectPointer<IComposeManagementClient>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }

    return error;
}

ErrorCode ClientFactory::CreateResourceManagementClient(/* [out] */ IResourceManagementClientPtr &clientPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        clientPtr = RootedObjectPointer<IResourceManagementClient>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }

    return error;
}

ErrorCode ClientFactory::CreateSecretStoreClient(/* [out] */ ISecretStoreClientPtr &clientPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        clientPtr = RootedObjectPointer<ISecretStoreClient>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }

    return error;
}

ErrorCode ClientFactory::CreateResourceManagerClient(/* [out] */ IResourceManagerClientPtr &clientPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        clientPtr = RootedObjectPointer<IResourceManagerClient>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }

    return error;
}

ErrorCode ClientFactory::CreateNetworkManagementClient(/* [out] */ INetworkManagementClientPtr &clientPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        clientPtr = RootedObjectPointer<INetworkManagementClient>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }

    return error;
}

ErrorCode ClientFactory::CreateGatewayResourceManagerClient(/* [out] */ IGatewayResourceManagerClientPtr &clientPtr)
{
    auto error = ValidateFabricClient();
    if (error.IsSuccess())
    {
        clientPtr = RootedObjectPointer<IGatewayResourceManagerClient>(
            fabricClientSPtr_.get(),
            this->CreateComponentRoot());
    }
    return error;
}
