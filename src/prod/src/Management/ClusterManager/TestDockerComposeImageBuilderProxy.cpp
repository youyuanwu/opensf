// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ImageBuilderTypes.h"
#include <stdio.h>

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Naming;
using namespace ServiceModel;
using namespace Transport;

using namespace Management::ImageModel;
using namespace Management::ClusterManager;

StringLiteral const DockerComposeIBComponent("DockerComposeImageBuilderProxy");

TestDockerComposeImageBuilderProxy::TestDockerComposeImageBuilderProxy(
    std::wstring const & imageBuilderExeDirectory,
    std::wstring const & workingDirectory,
    std::wstring const & nodeName,
    Federation::NodeInstance const & nodeInstance)
    : ImageBuilderProxy(
        imageBuilderExeDirectory,
        workingDirectory,
        nodeName,
        nodeInstance)
{
}

std::shared_ptr<TestDockerComposeImageBuilderProxy> TestDockerComposeImageBuilderProxy::Create(
    std::wstring const & imageBuilderExeDirectory,
    std::wstring const & workingDirectory,
    std::wstring const & nodeName,
    Federation::NodeInstance const & nodeInstance)
{
    auto proxy = std::shared_ptr<TestDockerComposeImageBuilderProxy>(new TestDockerComposeImageBuilderProxy(
        imageBuilderExeDirectory,
        workingDirectory,
        nodeName,
        nodeInstance));

    proxy->Initialize();

    return proxy;
}

ErrorCode TestDockerComposeImageBuilderProxy::ValidateComposeFile(
    ByteBuffer const &composeFile,
    NamingUri const &appName,
    ServiceModelTypeName const &applicationTypeName,
    ServiceModelVersion const &applicationTypeVersion,
    TimeSpan const &timeout)
{
    (void)composeFile;
    (void)appName;
    (void)applicationTypeName;
    (void)applicationTypeVersion;
    (void)timeout;

    return ErrorCodeValue::Success;
}

AsyncOperationSPtr TestDockerComposeImageBuilderProxy::BeginBuildComposeDeploymentType(
    ActivityId const & activityId,
    Common::ByteBufferSPtr const &composeFile,
    Common::ByteBufferSPtr const &overridesFile,
    std::wstring const &registryUserName,
    std::wstring const &registryPassword,
    bool isPasswordEncrypted,
    NamingUri const &appName,
    ServiceModelTypeName const &typeName,
    ServiceModelVersion const &typeVersion,
    TimeSpan const timeout,
    AsyncCallback const & callback,
    AsyncOperationSPtr const & parent)
{
    (void)composeFile;
    (void)overridesFile;
    (void)registryUserName;
    (void)registryPassword;
    (void)isPasswordEncrypted;
    (void)appName;

    auto buildPathIter = mockAppBuildPaths_.find(appName.ToString());
    ASSERT_IF(buildPathIter == mockAppBuildPaths_.end(), "Mock AppBuildPaths does not contain entry {0}", appName);

    // we can add behaviors here to return various error codes
    std::wstring mockAppBuildPath = buildPathIter->second;

    return this->BeginBuildApplicationType(
        activityId,
        mockAppBuildPath,
        std::wstring(),
        typeName,
        typeVersion,
        [this](std::wstring const & details) { (void)details; },
        timeout,
        callback,
        parent);
}

ErrorCode TestDockerComposeImageBuilderProxy::EndBuildComposeDeploymentType(
    AsyncOperationSPtr const & operation,
    /* [out] */ std::vector<ServiceModelServiceManifestDescription> & serviceManifests,
    /* [out] */ std::wstring &,
    /* [out] */ std::wstring & applicationManifestContent,
    /* [out] */ ServiceModel::ApplicationHealthPolicy & healthPolicy,
    /* [out] */ std::map<std::wstring, std::wstring> & defaultParamList,
    /* [out] */ std::wstring &mergedComposeFile)
{
    mergedComposeFile = L"dummy file";
    std::wstring dummyApplicationManifestId;

    return this->EndBuildApplicationType(operation, serviceManifests, dummyApplicationManifestId, applicationManifestContent, healthPolicy, defaultParamList);
}

AsyncOperationSPtr TestDockerComposeImageBuilderProxy::BeginBuildComposeApplicationTypeForUpgrade(
    ActivityId const & activityId,
    ByteBufferSPtr const & composeFile,
    ByteBufferSPtr const & overridesFile,
    std::wstring const & registryUserName,
    std::wstring const & registryPassword,
    bool isPasswordEncrypted,
    Common::NamingUri const & appName,
    ServiceModelTypeName const & typeName,
    ServiceModelVersion const & currentTypeVersion,
    ServiceModelVersion const & targetTypeVersion,
    Common::TimeSpan const timeout,
    Common::AsyncCallback const & callback,
    Common::AsyncOperationSPtr const & parent)
{
    (void)currentTypeVersion;

    return this->BeginBuildComposeDeploymentType(
        activityId,
        composeFile,
        overridesFile,
        registryUserName,
        registryPassword,
        isPasswordEncrypted,
        appName,
        typeName,
        targetTypeVersion,
        timeout,
        callback,
        parent);
}

ErrorCode TestDockerComposeImageBuilderProxy::EndBuildComposeApplicationTypeForUpgrade(
    AsyncOperationSPtr const & operation,
    /* [out] */ std::vector<ServiceModelServiceManifestDescription> & serviceManifests,
    /* [out] */ std::wstring & applicationManifestId,
    /* [out] */ std::wstring & applicationManifestContent,
    /* [out] */ ApplicationHealthPolicy & healthPolicy,
    /* [out] */ std::map<std::wstring, std::wstring> & defaultParamList,
    /* [out] */ std::wstring & mergedComposeFile)
{
    return this->EndBuildComposeDeploymentType(
        operation,
        serviceManifests,
        applicationManifestId,
        applicationManifestContent,
        healthPolicy,
        defaultParamList,
        mergedComposeFile);
}
