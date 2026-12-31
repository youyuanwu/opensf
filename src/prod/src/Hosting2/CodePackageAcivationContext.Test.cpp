// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Hosting2/NodeServiceTypes.h"
#include <cstdint>
#include "Common/ComImports.h"
#include "Hosting2/ActivationContextTypes.h"
#include "Hosting2/HostingHelper.h"
#include "Hosting2/ComCodePackageActivationContext.h"
#include "Hosting2/SecurityUserTypes.h"
#include "Hosting2/ApplicationPrincipalTypes.h"
#include "Hosting2/EndpointProviderTypes.h"
#include "Hosting2/PortAclRef.h"
#include "Hosting2/GuestActivationTypes.h"
#include "Hosting2/ApplicationHostDeclarations.h"
#include "Hosting2/ApplicationHostContainer.h"
#include "Hosting2/LeaseMonitor.h"
#include "Hosting2/CodePackageActivatorTypes.h"
#include "Hosting2/ComApplicationHostCodePackageActivator.h"
#include "Hosting2/ComProxyStatefulServiceFactory.h"
#include "Hosting2/ComProxyStatelessServiceFactory.h"
#include "Hosting2/FabricNodeContextResult.h"
#include "Hosting2/ComFabricNodeContextResult.h"
#include "Hosting2/SingleCodePackageApplicationHost.h"

import std;
import boost.ut;
import opensf.common.tracing;
import opensf.hosting.guest;
import opensf.win32.errors;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace ServiceModel;
using namespace Hosting2;
using namespace Transport;

#define VERIFY( condition, fmt, ...) \
{ \
    std::wstring tmp; \
    StringWriter writer(tmp); \
    writer.Write(fmt, __VA_ARGS__); \
    expect(condition) << Common::formatString("{0}", tmp.c_str()) << fatal; \
} \

const StringLiteral TraceType("CodePackageActivationContextTest");

class CodePackageActivationContextTest
{
protected:
    void PrintStatefulServiceType(FABRIC_STATEFUL_SERVICE_TYPE_DESCRIPTION & type, StringWriter & testOutput);
    void PrintStatelessServiceType(FABRIC_STATELESS_SERVICE_TYPE_DESCRIPTION & type, StringWriter & testOutput);

    static const std::wstring TestDirectory;
    static const std::wstring DeploymentRoot;
    static const std::wstring ApplicationId;
    static const std::wstring ApplicationId_App1;
    static const std::wstring PackageName;
    static const std::wstring TestStatefulConfigPackage;
    static const std::wstring TestStatelessConfigPackage;
    static const std::wstring ManifestName;
    static const std::wstring Version;
    static const RolloutVersion ApplicationRolloutVersion;
    static const std::wstring CurrentCodePackageName;
    static const std::wstring ComSecurityCertIssuerThumbprint1;
    static const std::wstring ComSecurityCertIssuerThumbprint2;

    static std::wstring GetTestFilePath(std::wstring testFileName);
    static std::wstring GetUnitTestFolder();
    ComPointer<ComCodePackageActivationContext> TestGetComActivationContext(std::wstring const & deploymentRoot = DeploymentRoot);
    ComPointer<ComCodePackageActivationContext> TestGetComActivationContext(FabricNodeContextSPtr & config);
    ComPointer<ComCodePackageActivationContext> TestGetComActivationContextSecurityCredentials();
    static void VerifyComSecurityCredentials(SecuritySettings credentials);
};
#if !defined(PLATFORM_UNIX)
const std::wstring CodePackageActivationContextTest::TestDirectory = Path::Combine(CodePackageActivationContextTest::GetUnitTestFolder(), L"Hosting.Test.Data\\ActivationContextTest");
#else
const std::wstring CodePackageActivationContextTest::TestDirectory = Path::Combine(CodePackageActivationContextTest::GetUnitTestFolder(), L"Hosting.Test.Data/ActivationContextTest");
#endif
const std::wstring CodePackageActivationContextTest::DeploymentRoot = Path::Combine(TestDirectory, L"Applications");
const std::wstring CodePackageActivationContextTest::ApplicationId = L"Application_App0";
const std::wstring CodePackageActivationContextTest::ApplicationId_App1 = L"Application_App1";
const std::wstring CodePackageActivationContextTest::PackageName = L"ServicePackage";
const std::wstring CodePackageActivationContextTest::TestStatefulConfigPackage = L"ConfigA";
const std::wstring CodePackageActivationContextTest::TestStatelessConfigPackage = L"ConfigB";
const std::wstring CodePackageActivationContextTest::ManifestName = L"ServicePackage";
const std::wstring CodePackageActivationContextTest::Version = L"1.0";
const RolloutVersion CodePackageActivationContextTest::ApplicationRolloutVersion = RolloutVersion(1, 0);
const std::wstring CodePackageActivationContextTest::CurrentCodePackageName = L"CodeA";

const std::wstring CodePackageActivationContextTest::ComSecurityCertIssuerThumbprint1 = L"b3 44 9b 01 8d 0f 68 39 a2 c5 d6 2b 5b 6c 6a c8 22 b6 f6 62";
const std::wstring CodePackageActivationContextTest::ComSecurityCertIssuerThumbprint2 = L"bc 21 ae 9f 0b 88 cf 6e a9 b4 d6 23 3f 97 2a 60 63 b2 25 a9";

namespace CodePackageActivationContextTestSuite
{
struct Cases : CodePackageActivationContextTest
{
    void LoadSecurityCredentialsFromActivationContext();
    void TestComSecurityCredentials();
    void TestActivationContext();
    void EndpointReservationLifecycle();
    void SecurityUserFactory();
    void GuestServiceEndpoints();
    void SinglePackageActivatorSelection();
    void NonActivatedHostContextLookup();
    void CloseHostLeaseMonitor();
    void PackageDebugEnvironment();
    void GuestServicesOutliveFactories();
    void GuestServiceCompletedOperation();
    void PackagesOutliveActivationContext();
    void CodePackageChangeNotifications();
    void TestActivationContextErrors();
    void TestActivationRuntimeWorkDirectories();
};

#if defined(PLATFORM_UNIX)
void Cases::LoadSecurityCredentialsFromActivationContext()
{
    auto context = TestGetComActivationContextSecurityCredentials();
    ComPointer<IFabricSecurityCredentialsResult> result;
    auto hr = FabricLoadSecurityCredentials(
        context.GetRawPointer(), L"ConfigA", L"DummySecurityConfigWithoutIssuerStore", result.InitializationAddress());
    expect(hr == S_OK) << fatal;
    expect(result.GetRawPointer() != nullptr) << fatal;
    auto credentials = result->get_SecurityCredentials();
    expect(credentials != nullptr) << fatal;
    expect(credentials->Kind == FABRIC_SECURITY_CREDENTIAL_KIND_X509) << fatal;
    SecuritySettings settings;
    expect(SecuritySettings::FromPublicApi(*credentials, settings).IsSuccess()) << fatal;
    expect(settings.ProtectionLevel() == ProtectionLevel::EncryptAndSign);
    auto const & names = settings.RemoteX509Names();
    expect(names.Find(L"WinFabric-Test-SAN1-Alice") != names.CEnd());
}
#else
void Cases::TestComSecurityCredentials()
{
    ComPointer<ComCodePackageActivationContext> comCodePackageActivationContextCPtr = TestGetComActivationContextSecurityCredentials();

    ComPointer<IFabricCodePackageActivationContext2> activationContext2CPtr;
    auto hr = comCodePackageActivationContextCPtr->QueryInterface(
        IID_IFabricCodePackageActivationContext2,
        activationContext2CPtr.VoidInitializationAddress());
    expect(SUCCEEDED(hr)) << fatal;

    ComPointer<IFabricCodePackageActivationContext> activationContextCPtr;
    hr = comCodePackageActivationContextCPtr->QueryInterface(
        IID_IFabricCodePackageActivationContext,
        activationContextCPtr.VoidInitializationAddress());
    expect(SUCCEEDED(hr)) << fatal;

    ComPointer<IFabricStringListResult> configStringListResult;
    hr = activationContext2CPtr->GetConfigurationPackageNames(configStringListResult.InitializationAddress());
    expect(SUCCEEDED(hr)) << fatal;
    if (configStringListResult.GetRawPointer() != NULL)
    {
        ULONG count;
        const LPCWSTR * configPackageName;
        hr = configStringListResult->GetStrings(&count, &configPackageName);
        expect(SUCCEEDED(hr)) << fatal;
        if (count > 0)
        {
            expect(!(configPackageName == NULL)) << fatal;
            IFabricConfigurationPackage *configPackage = nullptr;
            hr = activationContext2CPtr->GetConfigurationPackage(*configPackageName, &configPackage);
            expect(SUCCEEDED(hr)) << fatal;
            expect(configPackage != NULL) << fatal;

            const FABRIC_CONFIGURATION_PACKAGE_DESCRIPTION * configPackageDescription = configPackage->get_Description();
            const FABRIC_CONFIGURATION_SETTINGS* settings = configPackage->get_Settings();

            for (ULONG j = 0; j < settings->Sections->Count; ++j)
            {
                const FABRIC_CONFIGURATION_SECTION * section = settings->Sections->Items + j;
                ComPointer<IFabricSecurityCredentialsResult> securityCredentialsResult;
                ComSecurityCredentialsResult::FromConfig(activationContextCPtr, configPackageDescription->Name, section->Name, securityCredentialsResult.InitializationAddress());
                const FABRIC_SECURITY_CREDENTIALS *credentials = securityCredentialsResult->get_SecurityCredentials();
                expect(credentials != NULL) << fatal;
                SecuritySettings securitySettings;
                auto error = SecuritySettings::FromPublicApi(*credentials, securitySettings);
                expect(error.IsSuccess()) << fatal;

                if (StringUtility::AreEqualCaseInsensitive(section->Name, L"DummySecurityConfigWithIssuerStore"))
                {
                    VerifyComSecurityCredentials(securitySettings);
                }
            }
        }
    }
}

void Cases::TestActivationContext()
{
    ComPointer<ComCodePackageActivationContext> comCodePackageActivationContextCPtr = TestGetComActivationContext();

    ComPointer<IFabricCodePackageActivationContext2> activationContext2CPtr;
    auto hr = comCodePackageActivationContextCPtr->QueryInterface(
        IID_IFabricCodePackageActivationContext2,
        activationContext2CPtr.VoidInitializationAddress());
    expect(SUCCEEDED(hr)) << fatal;

    std::wstring testOutputString;
    StringWriter testOutput(testOutputString);

    testOutput.WriteLine("Done Creating CodePackageActivationContext.");

    std::wstring contextId = std::wstring(activationContext2CPtr->get_ContextId());
    testOutput.WriteLine("ContextId = {0}", contextId);

    std::wstring codePackageName = std::wstring(activationContext2CPtr->get_CodePackageName());
    testOutput.WriteLine("CodePackageName = {0}", codePackageName);

    std::wstring codePackageVersion = std::wstring(activationContext2CPtr->get_CodePackageVersion());
    testOutput.WriteLine("CodePackageVersion = {0}", codePackageVersion);

    std::wstring workingDir = std::wstring(activationContext2CPtr->get_WorkDirectory());
    testOutput.WriteLine("WorkDirectory = {0}", workingDir);

    std::wstring logDir = std::wstring(activationContext2CPtr->get_LogDirectory());
    testOutput.WriteLine("LogDirectory = {0}", logDir);

    std::wstring tempDir = std::wstring(activationContext2CPtr->get_TempDirectory());
    testOutput.WriteLine("TempDirectory = {0}", tempDir);

    testOutput.WriteLine("ApplicationName = {0}", std::wstring(activationContext2CPtr->get_ApplicationName()));
    testOutput.WriteLine("ApplicationTypeName = {0}", std::wstring(activationContext2CPtr->get_ApplicationTypeName()));

    ComPointer<IFabricStringResult> serviceManifestName;
    ComPointer<IFabricStringResult> serviceManifestVersion;

    hr = activationContext2CPtr->GetServiceManifestName(serviceManifestName.InitializationAddress());
    expect(SUCCEEDED(hr)) << fatal;

    hr = activationContext2CPtr->GetServiceManifestVersion(serviceManifestVersion.InitializationAddress());
    expect(SUCCEEDED(hr)) << fatal;

    testOutput.WriteLine("ServiceManifestName = {0}", std::wstring(serviceManifestName->get_String()));
    testOutput.WriteLine("ServiceManifestVersion = {0}", std::wstring(serviceManifestVersion->get_String()));

    const FABRIC_SERVICE_TYPE_DESCRIPTION_LIST * serviceTypes = activationContext2CPtr->get_ServiceTypes();
    if (serviceTypes != NULL)
    {
        if (serviceTypes->Count > 0)
        {
            expect(!(serviceTypes->Items == NULL)) << fatal;

            testOutput.WriteLine();
            testOutput.WriteLine("Enumerating ServiceTypes...");
            for (ULONG i = 0; i < serviceTypes->Count; ++i)
            {
                const FABRIC_SERVICE_TYPE_DESCRIPTION* typeDescription = serviceTypes->Items + i;

                if (typeDescription->Kind == FABRIC_SERVICE_KIND_STATELESS)
                {
                    auto stateless = reinterpret_cast<FABRIC_STATELESS_SERVICE_TYPE_DESCRIPTION*>(
                        typeDescription->Value);
                    PrintStatelessServiceType(*stateless, testOutput);
                }
                else if (typeDescription->Kind == FABRIC_SERVICE_KIND_STATEFUL)
                {
                    auto stateless = reinterpret_cast<FABRIC_STATEFUL_SERVICE_TYPE_DESCRIPTION*>(
                        typeDescription->Value);
                    PrintStatefulServiceType(*stateless, testOutput);
                }
                else
                {
                    expect(false) << "Invalid type" << fatal;
                }
            }
        }
    }

    const FABRIC_SERVICE_GROUP_TYPE_DESCRIPTION_LIST * serviceGroupTypes = activationContext2CPtr->get_ServiceGroupTypes();
    if (serviceGroupTypes != NULL)
    {
        if (serviceGroupTypes->Count > 0)
        {
            expect(!(serviceGroupTypes->Items == NULL)) << fatal;

            testOutput.WriteLine();
            testOutput.WriteLine("Enumerating ServiceGroupTypes...");
            for (ULONG i = 0; i < serviceGroupTypes->Count; ++i)
            {
                const FABRIC_SERVICE_GROUP_TYPE_DESCRIPTION* typeDescription = serviceGroupTypes->Items + i;

                if (typeDescription->Description->Kind == FABRIC_SERVICE_KIND_STATELESS)
                {
                    auto stateless = reinterpret_cast<FABRIC_STATELESS_SERVICE_TYPE_DESCRIPTION*>(
                        typeDescription->Description->Value);
                    PrintStatelessServiceType(*stateless, testOutput);
                }
                else if (typeDescription->Description->Kind == FABRIC_SERVICE_KIND_STATEFUL)
                {
                    auto stateless = reinterpret_cast<FABRIC_STATEFUL_SERVICE_TYPE_DESCRIPTION*>(
                        typeDescription->Description->Value);
                    PrintStatefulServiceType(*stateless, testOutput);
                }
                else
                {
                    expect(false) << "Invalid type" << fatal;
                }

                testOutput.WriteLine("UseImplicitFactory = {0}", typeDescription->UseImplicitFactory);
                if (typeDescription->Members != NULL)
                {
                    if (typeDescription->Members->Count > 0)
                    {
                        testOutput.Write("ServiceGroupTypeMembers: [");
                        for (ULONG j = 0; j < typeDescription->Members->Count; ++j)
                        {
                            const FABRIC_SERVICE_GROUP_TYPE_MEMBER_DESCRIPTION* typeMember = (typeDescription->Members->Items + j);
                            testOutput.Write("({0} ", typeMember->ServiceTypeName);
                            testOutput.Write("LoadMetrics: [");
                            for (ULONG k = 0; k < typeMember->LoadMetrics->Count; ++k)
                            {
                                const FABRIC_SERVICE_LOAD_METRIC_DESCRIPTION* metricDescription = typeMember->LoadMetrics->Items + k;
                                testOutput.Write(" (Name = {0}, PrimaryDefaultLoad = '{1}', SecondaryDefaultLoad = '{2}', Weight = '{3}') ",
                                    metricDescription->Name,
                                    metricDescription->PrimaryDefaultLoad,
                                    metricDescription->SecondaryDefaultLoad,
                                    metricDescription->Weight);
                            }
                            testOutput.Write("])");
                        }
                        testOutput.WriteLine("]");
                    }
                }

                testOutput.WriteLine();
            }
        }
    }

    const FABRIC_ENDPOINT_RESOURCE_DESCRIPTION_LIST * endpointResources = activationContext2CPtr->get_ServiceEndpointResources();
    if (endpointResources != NULL)
    {
        if (endpointResources->Count > 0)
        {
            expect(!(endpointResources->Items == NULL)) << fatal;
            testOutput.WriteLine("Enumerating Endpoints...");
            for (ULONG i = 0; i < endpointResources->Count; ++i)
            {
                const FABRIC_ENDPOINT_RESOURCE_DESCRIPTION* endpointResource = endpointResources->Items + i;

                auto endpointResourceEx1 = (FABRIC_ENDPOINT_RESOURCE_DESCRIPTION_EX1*)(endpointResource->Reserved);
                auto endpointResourceEx2 = (FABRIC_ENDPOINT_RESOURCE_DESCRIPTION_EX2*)(endpointResourceEx1->Reserved);

                testOutput.WriteLine(
                    "Endpoint: Name={0}, Protocol={1}, Type={2}, Port={3}, Certificate='{4}', UriScheme='{5}', PathSuffix='{6}', CodePackageName='{7}', IpAddressOrFqdn='{8}'",
                    endpointResource->Name,
                    endpointResource->Protocol,
                    endpointResource->Type,
                    endpointResource->Port,
                    endpointResource->CertificateName,
                    endpointResourceEx1->UriScheme,
                    endpointResourceEx1->PathSuffix,
                    endpointResourceEx2->CodePackageName,
                    endpointResourceEx2->IpAddressOrFqdn);

                const FABRIC_ENDPOINT_RESOURCE_DESCRIPTION* endpointResourceToRead = nullptr;
                hr = activationContext2CPtr->GetServiceEndpointResource(endpointResource->Name, &endpointResourceToRead);
                expect(SUCCEEDED(hr)) << fatal;

                std::wstring endpointResourceName(endpointResource->Name);
                StringUtility::ToLower(endpointResourceName);
                hr = activationContext2CPtr->GetServiceEndpointResource(endpointResourceName.c_str(), &endpointResourceToRead);
                expect(SUCCEEDED(hr)) << fatal;
            }
        }
    }

    const FABRIC_APPLICATION_PRINCIPALS_DESCRIPTION * applicationPrincipals = activationContext2CPtr->get_ApplicationPrincipals();
    if (applicationPrincipals != NULL)
    {
        testOutput.WriteLine();
        if (applicationPrincipals->Users->Count > 0)
        {
            expect(!(applicationPrincipals->Users->Items == NULL)) << fatal;

            testOutput.WriteLine("Enumerating Users...");
            for (ULONG i = 0; i < applicationPrincipals->Users->Count; ++i)
            {
                const FABRIC_SECURITY_USER_DESCRIPTION* userDescription = applicationPrincipals->Users->Items + i;
                testOutput.WriteLine(
                    "User: Name = {0}, SID = {1}",
                    userDescription->Name,
                    userDescription->Sid);

                if (userDescription->ParentApplicationGroups->Count > 0)
                {
                    expect(!(userDescription->ParentApplicationGroups->Items == NULL)) << fatal;

                    testOutput.Write("ParentApplicationGroups:");
                    for (ULONG j = 0; j < userDescription->ParentApplicationGroups->Count; ++j)
                    {
                        testOutput.Write(" {0}", *(userDescription->ParentApplicationGroups->Items + j));
                    }

                    testOutput.WriteLine();
                }

                if (userDescription->ParentSystemGroups->Count > 0)
                {
                    expect(!(userDescription->ParentSystemGroups->Items == NULL)) << fatal;

                    testOutput.Write("ParentSystemGroups:");
                    for (ULONG j = 0; j < userDescription->ParentSystemGroups->Count; ++j)
                    {
                        testOutput.Write(" {0}", *(userDescription->ParentSystemGroups->Items + j));
                    }

                    testOutput.WriteLine();
                }

                testOutput.WriteLine();
            }
        }

        if (applicationPrincipals->Groups->Count > 0)
        {
            expect(!(applicationPrincipals->Groups->Items == NULL)) << fatal;

            testOutput.WriteLine("Enumerating Groups...");
            for (ULONG i = 0; i < applicationPrincipals->Groups->Count; ++i)
            {
                const FABRIC_SECURITY_GROUP_DESCRIPTION* groupDescription = applicationPrincipals->Groups->Items + i;
                testOutput.WriteLine(
                    "Group: Name = {0}, SID = {1}",
                    groupDescription->Name,
                    groupDescription->Sid);

                if (groupDescription->DomainGroupMembers->Count > 0)
                {
                    expect(!(groupDescription->DomainGroupMembers->Items == NULL)) << fatal;

                    testOutput.Write("DomainGroupMembers:");
                    for (ULONG j = 0; j < groupDescription->DomainGroupMembers->Count; ++j)
                    {
                        testOutput.Write(" {0}", *(groupDescription->DomainGroupMembers->Items + j));
                    }

                    testOutput.WriteLine();
                }

                if (groupDescription->DomainUserMembers->Count > 0)
                {
                    expect(!(groupDescription->DomainUserMembers->Items == NULL)) << fatal;

                    testOutput.Write("DomainUserMembers:");
                    for (ULONG j = 0; j < groupDescription->DomainUserMembers->Count; ++j)
                    {
                        testOutput.Write(" {0}", *(groupDescription->DomainUserMembers->Items + j));
                    }

                    testOutput.WriteLine();
                }

                if (groupDescription->SystemGroupMembers->Count > 0)
                {
                    expect(!(groupDescription->SystemGroupMembers->Items == NULL)) << fatal;

                    testOutput.Write("SystemGroupMembers:");
                    for (ULONG j = 0; j < groupDescription->SystemGroupMembers->Count; ++j)
                    {
                        testOutput.Write(" {0}", *(groupDescription->SystemGroupMembers->Items + j));
                    }

                    testOutput.WriteLine();
                }
            }
        }
    }

    ComPointer<IFabricStringListResult> stringListResult;
    hr = activationContext2CPtr->GetCodePackageNames(stringListResult.InitializationAddress());
    expect(SUCCEEDED(hr)) << fatal;
    if (stringListResult.GetRawPointer() != NULL)
    {
        ULONG count;
        const LPCWSTR * strings;
        hr = stringListResult->GetStrings(&count, &strings);
        expect(SUCCEEDED(hr)) << fatal;
        if (count > 0)
        {
            expect(!(strings == NULL)) << fatal;

            testOutput.WriteLine();
            testOutput.WriteLine("Enumerating CodePackages...");
            for (ULONG i = 0; i < count; ++i)
            {
                const LPCWSTR * codePackageName1 = strings + i;
                IFabricCodePackage *codePackage = nullptr;
                hr = activationContext2CPtr->GetCodePackage(*codePackageName1, &codePackage);
                expect(SUCCEEDED(hr)) << fatal;
                expect(codePackage != NULL) << fatal;
                const FABRIC_CODE_PACKAGE_DESCRIPTION * codePackageDescription = codePackage->get_Description();
                testOutput.WriteLine(
                    "CodePackageDescription: Name = {0}, Version = {1}, ServiceManifestName = {2}, ServiceManifestVersion = {3}, Path = {4}",
                    codePackageDescription->Name,
                    codePackageDescription->Version,
                    codePackageDescription->ServiceManifestName,
                    codePackageDescription->ServiceManifestVersion,
                    codePackage->get_Path());

                std::wstring entryPointType;
                std::wstring entryPoint;

                CodePackageIsolationPolicyType::Enum isolationPolicyType = CodePackageIsolationPolicyType::Invalid;

                if (codePackageDescription->EntryPoint->Kind == FABRIC_CODE_PACKAGE_ENTRY_POINT_KIND_EXEHOST)
                {
                    isolationPolicyType = CodePackageIsolationPolicyType::DedicatedProcess;

                    auto exeHost = reinterpret_cast<FABRIC_EXEHOST_ENTRY_POINT_DESCRIPTION*>(
                        codePackageDescription->EntryPoint->Value);
                    entryPointType = L"ExeHost";
                    entryPoint = L" " + std::wstring(exeHost->Program);
                }
                else if (codePackageDescription->EntryPoint->Kind == FABRIC_CODE_PACKAGE_ENTRY_POINT_KIND_DLLHOST)
                {
                    auto dllHost = reinterpret_cast<FABRIC_DLLHOST_ENTRY_POINT_DESCRIPTION*>(codePackageDescription->EntryPoint->Value);
                    entryPointType = L"DllHost";

                    auto error = CodePackageIsolationPolicyType::FromPublicApi(dllHost->IsolationPolicyType, isolationPolicyType);
                    expect(error.IsSuccess()) << fatal;

                    for (ULONG j = 0; j < dllHost->HostedDlls->Count; ++j)
                    {
                        auto dllHostItem = dllHost->HostedDlls->Items[j];
                        if (dllHostItem.Kind == FABRIC_DLLHOST_HOSTED_DLL_KIND_UNMANAGED)
                        {
                            auto unmanagedDll = reinterpret_cast<FABRIC_DLLHOST_HOSTED_UNMANAGED_DLL_DESCRIPTION*>(dllHostItem.Value);
                            entryPoint = entryPoint + wformatString(" {0}.{1}", DllHostHostedDllKind::Unmanaged, unmanagedDll->DllName);
                        }
                        else if (dllHostItem.Kind == FABRIC_DLLHOST_HOSTED_DLL_KIND_MANAGED)
                        {
                            auto managedAssembly = reinterpret_cast<FABRIC_DLLHOST_HOSTED_MANAGED_DLL_DESCRIPTION*>(dllHostItem.Value);
                            entryPoint = entryPoint + wformatString(" {0}.{1}", DllHostHostedDllKind::Managed, managedAssembly->AssemblyName);
                        }
                        else
                        {
                            expect(false) << "Invalid DllHostHostedDllKind" << fatal;
                        }
                    }
                }
                else
                {
                    expect(false) << "Invalid EntryPointKind" << fatal;
                }

                testOutput.WriteLine(
                    "IsShared = {0}, IsolationPolicy = {1}, EntryPointType = {2}, EntryPoints ={3}, SetupEntryPoint = {4}",
                    codePackageDescription->IsShared,
                    isolationPolicyType,
                    entryPointType,
                    entryPoint,
                    codePackageDescription->SetupEntryPoint->Program);
                std::wstring packageName(*codePackageName1);
                StringUtility::ToLower(packageName);
                hr = activationContext2CPtr->GetCodePackage(packageName.c_str(), &codePackage);
                expect(SUCCEEDED(hr)) << fatal;
                expect(codePackage != NULL) << fatal;
            }
        }
    }

    ComPointer<IFabricStringListResult> configStringListResult;
    hr = activationContext2CPtr->GetConfigurationPackageNames(configStringListResult.InitializationAddress());
    expect(SUCCEEDED(hr)) << fatal;
    if (configStringListResult.GetRawPointer() != NULL)
    {
        ULONG count;
        const LPCWSTR * strings;
        hr = configStringListResult->GetStrings(&count, &strings);
        expect(SUCCEEDED(hr)) << fatal;
        if (count > 0)
        {
            expect(!(strings == NULL)) << fatal;

            testOutput.WriteLine();
            testOutput.WriteLine("Enumerating ConfigPackages...");
            for (ULONG i = 0; i < count; ++i)
            {
                const LPCWSTR * configPackageName = strings + i;
                IFabricConfigurationPackage *configPackage = nullptr;
                hr = activationContext2CPtr->GetConfigurationPackage(*configPackageName, &configPackage);
                expect(SUCCEEDED(hr)) << fatal;
                expect(configPackage != NULL) << fatal;
                const FABRIC_CONFIGURATION_PACKAGE_DESCRIPTION * configPackageDescription = configPackage->get_Description();
                testOutput.WriteLine(
                    "ConfigPackageDescription: Name = {0}, Version = {1}, Path = {2}",
                    configPackageDescription->Name,
                    configPackageDescription->Version,
                    configPackage->get_Path());

                const FABRIC_CONFIGURATION_SETTINGS* settings = configPackage->get_Settings();
                for (ULONG j = 0; j < settings->Sections->Count; ++j)
                {
                    const FABRIC_CONFIGURATION_SECTION * section = settings->Sections->Items + j;
                    testOutput.Write("ConfigurationSection {0} : [", section->Name);
                    for (ULONG k = 0; k < section->Parameters->Count; ++k)
                    {
                        const FABRIC_CONFIGURATION_PARAMETER * param = section->Parameters->Items + k;
                        testOutput.Write(" (Name = {0}, Value = {1}) ", param->Name, param->Value);
                    }

                    testOutput.WriteLine("]");
                }
                std::wstring packageName(*configPackageName);
                StringUtility::ToLower(packageName);
                hr = activationContext2CPtr->GetConfigurationPackage(packageName.c_str(), &configPackage);
                expect(SUCCEEDED(hr)) << fatal;
                expect(configPackage != NULL) << fatal;
            }
        }
    }

    ComPointer<IFabricStringListResult> dataStringListResult;
    hr = activationContext2CPtr->GetDataPackageNames(dataStringListResult.InitializationAddress());
    expect(SUCCEEDED(hr)) << fatal;
    if (dataStringListResult.GetRawPointer() != NULL)
    {
        ULONG count;
        const LPCWSTR * strings;
        hr = dataStringListResult->GetStrings(&count, &strings);
        expect(SUCCEEDED(hr)) << fatal;
        if (count > 0)
        {
            expect(!(strings == NULL)) << fatal;

            testOutput.WriteLine();
            testOutput.WriteLine("Enumerating DataPackages...");
            for (ULONG i = 0; i < count; ++i)
            {
                const LPCWSTR * dataPackageName = strings + i;
                IFabricDataPackage *dataPackage = nullptr;
                hr = activationContext2CPtr->GetDataPackage(*dataPackageName, &dataPackage);
                expect(SUCCEEDED(hr)) << fatal;
                expect(dataPackage != NULL) << fatal;
                const FABRIC_DATA_PACKAGE_DESCRIPTION * dataPackageDescription = dataPackage->get_Description();
                testOutput.WriteLine(
                    "DataPackageDescription: Name = {0}, Version = {1}, Path = {2}",
                    dataPackageDescription->Name,
                    dataPackageDescription->Version,
                    dataPackage->get_Path());

                std::wstring packageName(*dataPackageName);
                StringUtility::ToLower(packageName);
                hr = activationContext2CPtr->GetDataPackage(packageName.c_str(), &dataPackage);
                expect(SUCCEEDED(hr)) << fatal;
                expect(dataPackage != NULL) << fatal;
            }
        }
    }

#if !defined(PLATFORM_UNIX)
    std::wstring resultsFile = GetTestFilePath(L"Hosting.Test.Data\\ActivationContextTest\\ActivationContextTestResults.txt");
#else
    std::wstring resultsFile = GetTestFilePath(L"Hosting.Test.Data/ActivationContextTest/ActivationContextTestResults.txt");
#endif

    std::wstring resultString;
    try
    {
        File fileReader;
        auto error = fileReader.TryOpen(resultsFile, Common::FileMode::Open, Common::FileAccess::Read, Common::FileShare::Read);
        expect(error.IsSuccess()) << fatal;

        std::int64_t fileSize = fileReader.size();
        std::size_t size = static_cast<std::size_t>(fileSize);

        std::string text;
        text.resize(size);
        fileReader.Read(&text[0], static_cast<int>(size));
        fileReader.Close();

        StringWriter(resultString).Write(text);
    }
    catch (std::exception const&)
    {
        expect(false) << "File read failed" << fatal;
    }

    StringUtility::Replace<std::wstring>(resultString, L"{0}", Path::GetDirectoryName(resultsFile));

    VERIFY(resultString.size() == testOutputString.size(), "Size does not match. Expected '{0}' Actual '{1}'", resultString.size(), testOutputString.size());
    std::wstring compareString;
    for (std::size_t i = 0; i < testOutputString.size(); ++i)
    {
        wchar_t expected = resultString[i];
        wchar_t actual = testOutputString[i];
        if (actual != 65279)
        {
            if (StringUtility::AreEqualCaseInsensitive(std::wstring(1, expected), std::wstring(1, actual)))
            {
                compareString = compareString + resultString[i];
            }
            else
            {
                VERIFY(StringUtility::AreEqualCaseInsensitive(std::wstring(1, resultString[i]), std::wstring(1, testOutputString[i])), "Mismatch: {0}: Expected '{1}' Actual '{2}'", compareString, resultString[i], testOutputString[i]);
            }
        }
    }
}
#endif

void Cases::EndpointReservationLifecycle()
{
    auto root = std::make_shared<ComponentRoot>();
    EndpointProvider provider(*root, L"node", 8100, 8101);
    EndpointDescription description;
    description.Protocol = ProtocolType::Https;
    auto first = std::make_shared<EndpointResource>(description, EndpointBindingPolicyDescription());
    auto second = std::make_shared<EndpointResource>(description, EndpointBindingPolicyDescription());
    auto third = std::make_shared<EndpointResource>(description, EndpointBindingPolicyDescription());

    expect(provider.AddEndpoint(first).IsError(ErrorCodeValue::OperationFailed));
    expect(provider.Open().IsSuccess()) << fatal;
    expect(EndpointProvider::IsHttpEndpoint(first));
    expect(provider.AddEndpoint(first).IsSuccess()) << fatal;
    expect(provider.AddEndpoint(second).IsSuccess()) << fatal;
    expect(first->Port == 8100);
    expect(second->Port == 8101);
    expect(provider.AddEndpoint(third).IsError(ErrorCodeValue::EndpointProviderPortRangeExhausted));
    expect(provider.RemoveEndpoint(first).IsSuccess()) << fatal;
    expect(provider.AddEndpoint(third).IsSuccess()) << fatal;
    expect(third->Port == 8100);

    PortAclRef acl(L"principal", third->Port, true, {L"/"});
    int changes = 0;
    HttpPortAclCallback update = [&](std::wstring, unsigned int port, bool https, std::vector<std::wstring> prefixes)
    {
        expect(port == 8100u && https && prefixes == std::vector<std::wstring>{L"/"});
        ++changes;
        return ErrorCode::Success();
    };
    expect(acl.ConfigurePortAclsIfNeeded(L"node", L"a", L"acl", update).IsSuccess());
    expect(acl.ConfigurePortAclsIfNeeded(L"node", L"a", L"acl", update).IsSuccess());
    expect(acl.ConfigurePortAclsIfNeeded(L"node", L"b", L"acl", update).IsSuccess());
    expect(changes == 1 && acl.CurrentRefCount == 2u);
    expect(acl.RemovePortAclsIfNeeded(L"node", L"a", L"acl", update).IsSuccess());
    expect(changes == 1 && !acl.IsClosed);
    expect(acl.RemovePortAclsIfNeeded(L"node", L"b", L"acl", update).IsSuccess());
    expect(changes == 2 && acl.IsClosed);

    expect(provider.Close().IsSuccess()) << fatal;
    expect(provider.RemoveEndpoint(third).IsError(ErrorCodeValue::OperationFailed));
}

void Cases::SecurityUserFactory()
{
    ConfigureSecurityPrincipalRequest request(
        L"node", ApplicationId, 0x80000003u, PrincipalsDescription(), 0, false, false);
    ApplicationPrincipals principals(std::move(request));
    expect(principals.ApplicationGroupName == L"WF-App-2147483651-node");

    SecurityUserDescription description;
    description.Name = L"RunAs";
    description.AccountName = L"local";
    description.AccountType = SecurityPrincipalAccountType::LocalUser;
    description.LoadProfile = true;
    description.PerformInteractiveLogon = true;
    auto user = SecurityUser::CreateSecurityUser(ApplicationId, description);
    auto principal = std::dynamic_pointer_cast<ISecurityPrincipal>(user);
    expect(principal) << fatal;
    user.reset();
    expect(principal->AccountName == L"local") << fatal;
    auto local = std::dynamic_pointer_cast<SecurityUser>(principal);
    expect(local) << fatal;
    expect(local->LoadProfile);
    expect(local->PerformInteractiveLogon);

    auto managed = SecurityUser::CreateSecurityUser(
        ApplicationId, L"Managed", L"worker@example", L"", false, false, false,
        NTLMAuthenticationPolicyDescription(), SecurityPrincipalAccountType::ManagedServiceAccount);
    expect(managed->AccountName == L"example\\worker$") << fatal;
    expect(!std::dynamic_pointer_cast<ISecurityPrincipal>(managed));

    description.AccountName = L"worker@example";
    description.AccountType = SecurityPrincipalAccountType::DomainUser;
    auto domain = SecurityUser::CreateSecurityUser(ApplicationId, description);
    expect(domain->AccountName == L"example\\worker") << fatal;
    expect(domain->PerformInteractiveLogon);

    description.AccountName = L"NetworkService";
    description.AccountType = SecurityPrincipalAccountType::NetworkService;
    auto builtin = SecurityUser::CreateSecurityUser(ApplicationId, description);
    expect(builtin->AccountName == description.AccountName);
    expect(!std::dynamic_pointer_cast<ISecurityPrincipal>(builtin));
}

void Cases::GuestServiceEndpoints()
{
    std::wstring address;
    expect(EndpointsHelper::ConvertToJsonString(L"guest", {}, address).IsSuccess()) << fatal;
    expect(address.empty());

    EndpointDescription tcp;
    tcp.Name = L"Tcp";
    tcp.IpAddressOrFqdn = L"127.0.0.1";
    tcp.Port = 8000;
    EndpointDescription http;
    http.Name = L"Http";
    http.IpAddressOrFqdn = L"localhost";
    http.Port = 8080;
    http.UriScheme = L"http";
    http.PathSuffix = L"api";
    expect(EndpointsHelper::ConvertToJsonString(L"guest", {tcp, http}, address).IsSuccess()) << fatal;
    expect(address == LR"({"Endpoints":{"Http":"http:\/\/localhost:8080\/api","Tcp":"127.0.0.1:8000"}})") << StringUtility::Utf16ToUtf8(address);
}

void Cases::SinglePackageActivatorSelection()
{
    for (bool enabled : {false, true})
    {
        ApplicationHostContext context(
            L"single", ApplicationHostType::Activated_SingleCodePackage, false, enabled);
        ApplicationHostSPtr host;
        expect(SingleCodePackageApplicationHost::Create(
            context, L"127.0.0.1:0", nullptr, L"", CodePackageContext(), host).IsSuccess()) << fatal;
        ApplicationHostCodePackageActivatorSPtr activator;
        auto error = host->GetCodePackageActivator(activator);
        if (enabled)
        {
            expect(error.IsSuccess()) << fatal;
            expect(activator) << fatal;
            ApplicationHostCodePackageActivatorSPtr second;
            expect(host->GetCodePackageActivator(second).IsSuccess()) << fatal;
            expect(second == activator);

            struct Handler : IFabricCodePackageEventHandler, ComUnknownBase
            {
                COM_INTERFACE_LIST1(Handler, IID_IFabricCodePackageEventHandler, IFabricCodePackageEventHandler)

                int calls = 0;
                void STDMETHODCALLTYPE OnCodePackageEvent(
                    IFabricCodePackageActivator *, FABRIC_CODE_PACKAGE_EVENT_DESCRIPTION const * event) override
                {
                    expect(event->EventType == FABRIC_CODE_PACKAGE_EVENT_TYPE_STARTED);
                    expect(event->SequenceNumber == 0x100000001LL);
                    ++calls;
                }
            };
            auto source = make_com<ComApplicationHostCodePackageActivator>(activator);
            auto handler = make_com<Handler>();
            ULONGLONG handle = 0;
            expect(source->RegisterCodePackageEventHandler(handler.GetRawPointer(), &handle) == S_OK) << fatal;
            expect(handle > UINT32_MAX);
            CodePackageEventDescription event(
                L"CodeA", false, false, CodePackageEventType::Started, DateTime::Now(), 0x100000001LL, {});
            activator->NotifyEventHandlers(event);
            expect(handler->calls == 1);
            expect(source->UnregisterCodePackageEventHandler(handle) == S_OK) << fatal;
            activator->NotifyEventHandlers(event);
            expect(handler->calls == 1);
        }
        else
        {
            expect(error.IsError(ErrorCodeValue::InvalidOperation));
            expect(!activator);
        }
    }
}

void Cases::NonActivatedHostContextLookup()
{
    ComPointer<IFabricAsyncOperationContext> operation;
    expect(ApplicationHostContainer::FabricBeginGetActivationContext(
        IID_IFabricCodePackageActivationContext, opensf::win32::Infinite, nullptr, operation.InitializationAddress()) == S_OK) << fatal;
    expect(operation->CompletedSynchronously()) << fatal;

    ComPointer<IFabricAsyncOperationContext> queried;
    expect(operation->QueryInterface(
        IID_IFabricAsyncOperationContext, queried.VoidInitializationAddress()) == S_OK) << fatal;
    operation.Release();

    ComPointer<IFabricCodePackageActivationContext> context;
    expect(ApplicationHostContainer::FabricEndGetActivationContext(
        queried.GetRawPointer(), context.VoidInitializationAddress()) == FABRIC_E_INVALID_OPERATION);
    expect(!context);
}

void Cases::PackageDebugEnvironment()
{
    expect(HostingHelper::ParseDebugEnvironment(L"").empty());

    std::wstring block = L"Mode=Debug";
    block.push_back(L'\0');
    block.append(L"Arguments=option=value");
    auto environment = HostingHelper::ParseDebugEnvironment(block);
    expect(environment.size() == 2) << fatal;
    expect(environment.at(L"Mode") == L"Debug");
    expect(environment.at(L"Arguments") == L"option=value");
}

void Cases::CloseHostLeaseMonitor()
{
    auto root = std::make_shared<ComponentRoot>();
    IpcClient client(*root, L"lease-test", L"127.0.0.1:0", false, L"Hosting2.Test");
    for (bool direct : {false, true})
    {
        // A future expiration keeps the direct path on its cached value, without a lease driver.
        LeaseMonitor monitor(*root, L"lease-test", client, &client, StopwatchTime::MaxValue.Ticks,
            TimeSpan::FromSeconds(30), direct);
        expect(!monitor.IsLeaseExpired());
        monitor.Close();
        expect(monitor.IsLeaseExpired());
    }
}

void Cases::GuestServicesOutliveFactories()
{
    struct Host : IGuestServiceTypeHost
    {
        ApplicationHostContext host;
        CodePackageContext code;
        std::vector<EndpointDescription> endpoints;
        std::vector<std::wstring> dependencies;
        ComPointer<ComGuestServiceCodePackageActivationManager> manager;

        ApplicationHostContext const & get_HostContext() override { return host; }
        CodePackageContext const & get_CodeContext() override { return code; }
        std::vector<EndpointDescription> const & get_Endpoints() override { return endpoints; }
        std::vector<std::wstring> const & get_DependentCodePackages() override { return dependencies; }
        ComPointer<ComGuestServiceCodePackageActivationManager> & get_ActivationManager() override { return manager; }
        ErrorCode GetCodePackageActivator(ComPointer<IFabricCodePackageActivator> &) override
        {
            return ErrorCodeValue::NotImplemented;
        }
    } host;

    ComPointer<IFabricStatelessServiceInstance> instance;
    ComPointer<IFabricStatefulServiceReplica> replica;
    {
        ComProxyStatelessServiceFactory stateless(CreateStatelessGuestServiceFactory(host));
        ComProxyStatefulServiceFactory stateful(CreateStatefulGuestServiceFactory(host));
        Guid partition;
        expect(stateless.CreateInstance(
            L"Guest", L"fabric:/app/guest", {}, partition, 1, instance).IsSuccess()) << fatal;
        expect(stateful.CreateReplica(
            L"Guest", L"fabric:/app/guest", {std::byte{0x80}, std::byte{0xff}}, partition, 2, replica).IsSuccess()) << fatal;
    }

    auto close = [](auto const & service)
    {
        expect(service.GetRawPointer()) << fatal;
        ComPointer<IFabricAsyncOperationContext> context;
        expect(service->BeginClose(nullptr, context.InitializationAddress()) == S_OK) << fatal;
        expect(context->CompletedSynchronously()) << fatal;
        expect(service->EndClose(context.GetRawPointer()) == S_OK);
    };
    close(instance);
    close(replica);
}

void Cases::GuestServiceCompletedOperation()
{
    ComPointer<IFabricAsyncOperationContext> context;
    expect(ComCompletedOperationHelper::BeginCompletedComOperation(
        nullptr, context.InitializationAddress()) == S_OK) << fatal;
    expect(context->IsCompleted()) << fatal;
    expect(context->CompletedSynchronously());
    expect(ComCompletedOperationHelper::EndCompletedComOperation(context.GetRawPointer()) == S_OK);
}

void Cases::CodePackageChangeNotifications()
{
    struct Handler : IFabricCodePackageChangeHandler, ComUnknownBase
    {
        COM_INTERFACE_LIST1(Handler, IID_IFabricCodePackageChangeHandler, IFabricCodePackageChangeHandler)

        std::vector<std::wstring> removed;
        void STDMETHODCALLTYPE OnPackageRemoved(IFabricCodePackageActivationContext * source, IFabricCodePackage * package) override
        {
            expect(std::wstring(source->get_CodePackageName()) == L"CodeA");
            removed.emplace_back(package->get_Description()->Name);
        }

        void STDMETHODCALLTYPE OnPackageAdded(IFabricCodePackageActivationContext *, IFabricCodePackage *) override
        {
            expect(false) << "Unexpected package addition after unregistering";
        }

        void STDMETHODCALLTYPE OnPackageModified(IFabricCodePackageActivationContext *, IFabricCodePackage *, IFabricCodePackage *) override
        {
            expect(false) << "Unexpected package modification";
        }
    };

    auto root = Path::Combine(Directory::GetCurrentDirectoryW(), Guid::NewGuid().ToString());
    expect(Directory::Copy(DeploymentRoot, root, false).IsSuccess()) << fatal;
    auto cleanup = Common::OnScopeExit([&] { expect(Directory::Delete(root, true, true).IsSuccess()); });
    auto context = TestGetComActivationContext(root);
    auto handler = make_com<Handler>();
    LONGLONG handle;
    expect(context->RegisterCodePackageChangeHandler(handler.GetRawPointer(), &handle) == S_OK) << fatal;

    auto reload = [&](std::wstring const & app)
    {
        auto file = PackageName + L".Package.Current.xml";
        auto source = Path::Combine(Path::Combine(DeploymentRoot, app), file);
        auto target = Path::Combine(Path::Combine(root, ApplicationId), file);
        expect(File::Copy(source, target, true).IsSuccess()) << fatal;
        context->Test_CodePackageActivationContextObj.OnServicePackageChanged();
    };

    reload(ApplicationId_App1);
    expect(handler->removed == std::vector<std::wstring>{L"CodeB"});
    expect(context->UnregisterCodePackageChangeHandler(handle) == S_OK) << fatal;
    reload(ApplicationId);
    ComPointer<IFabricCodePackage> restored;
    expect(context->GetCodePackage(L"CodeB", restored.InitializationAddress()) == S_OK);
}

void Cases::PackagesOutliveActivationContext()
{
    ComPointer<IFabricCodePackage> code;
    ComPointer<IFabricConfigurationPackage> config;
    ComPointer<IFabricDataPackage> data;
    {
        auto context = TestGetComActivationContext();
        expect(context->GetCodePackage(L"CodeA", code.InitializationAddress()) == S_OK) << fatal;
        expect(context->GetConfigurationPackage(L"ConfigA", config.InitializationAddress()) == S_OK) << fatal;
        expect(context->GetDataPackage(L"DataA", data.InitializationAddress()) == S_OK) << fatal;
    }

    expect(std::wstring(code->get_Description()->Name) == L"CodeA");
    ComPointer<IFabricCodePackage2> code2;
    expect(code->QueryInterface(IID_IFabricCodePackage2, code2.VoidInitializationAddress()) == S_OK) << fatal;
    auto policy = code2->get_EntryPointRunAsPolicy();
    expect(policy != nullptr) << fatal;
    expect(std::wstring(policy->UserName) == L"UserA");

    BOOLEAN encrypted = true;
    LPCWSTR value = nullptr;
    expect(config->GetValue(L"SectionA", L"Param1", &encrypted, &value) == S_OK) << fatal;
    expect(!encrypted);
    expect(std::wstring(value) == L"Override_1000");
    ComPointer<IFabricConfigurationPackage2> config2;
    expect(config->QueryInterface(IID_IFabricConfigurationPackage2, config2.VoidInitializationAddress()) == S_OK) << fatal;
    config.Release();
    FABRIC_CONFIGURATION_PARAMETER_LIST * matches = nullptr;
    expect(config2->GetValues(L"sectiona", L"pArAm", &matches) == S_OK) << fatal;
    expect(matches && matches->Count == 2u) << fatal;
    expect(std::wstring(matches->Items[0].Value) == L"Override_1000");
    expect(config2->GetValues(L"SectionA", L"missing", &matches) == FABRIC_E_CONFIGURATION_PARAMETER_NOT_FOUND);
    expect(config2->GetValues(L"missing", L"Param", &matches) == FABRIC_E_CONFIGURATION_SECTION_NOT_FOUND);
    expect(std::wstring(data->get_Description()->Name) == L"DataA");
    expect(std::wstring(data->get_Description()->Version) == L"1.0");
}

void Cases::TestActivationContextErrors()
{
    ComPointer<ComCodePackageActivationContext> comCodePackageActivationContextCPtr = TestGetComActivationContext();

    ComPointer<IFabricCodePackageActivationContext2> activationContext2CPtr;
    auto hr = comCodePackageActivationContextCPtr->QueryInterface(
        IID_IFabricCodePackageActivationContext2,
        activationContext2CPtr.VoidInitializationAddress());
    expect(SUCCEEDED(hr)) << fatal;

    std::wstring invalidPackage(L"Invalid");
    IFabricCodePackage *codePackage = nullptr;
    IFabricConfigurationPackage *configPackage = nullptr;
    IFabricDataPackage *dataPackage = nullptr;
    FABRIC_ENDPOINT_RESOURCE_DESCRIPTION const* resource = nullptr;

    expect(activationContext2CPtr->GetCodePackage(invalidPackage.c_str(), &codePackage) == FABRIC_E_CODE_PACKAGE_NOT_FOUND) << fatal;
    expect(activationContext2CPtr->GetConfigurationPackage(invalidPackage.c_str(), &configPackage) == FABRIC_E_CONFIGURATION_PACKAGE_NOT_FOUND) << fatal;
    expect(activationContext2CPtr->GetDataPackage(invalidPackage.c_str(), &dataPackage) == FABRIC_E_DATA_PACKAGE_NOT_FOUND) << fatal;
    expect(activationContext2CPtr->GetServiceEndpointResource(invalidPackage.c_str(), &resource) == FABRIC_E_SERVICE_ENDPOINT_RESOURCE_NOT_FOUND) << fatal;

    expect(activationContext2CPtr->GetCodePackage(NULL, &codePackage) == E_POINTER) << fatal;
    expect(activationContext2CPtr->GetConfigurationPackage(NULL, &configPackage) == E_POINTER) << fatal;
    expect(activationContext2CPtr->GetDataPackage(NULL, &dataPackage) == E_POINTER) << fatal;
    expect(activationContext2CPtr->GetServiceEndpointResource(NULL, &resource) == E_POINTER) << fatal;

    expect(activationContext2CPtr->GetCodePackage(invalidPackage.c_str(), NULL) == E_POINTER) << fatal;
    expect(activationContext2CPtr->GetConfigurationPackage(invalidPackage.c_str(), NULL) == E_POINTER) << fatal;
    expect(activationContext2CPtr->GetDataPackage(invalidPackage.c_str(), NULL) == E_POINTER) << fatal;
    expect(activationContext2CPtr->GetServiceEndpointResource(invalidPackage.c_str(), NULL) == E_POINTER) << fatal;
}

void Cases::TestActivationRuntimeWorkDirectories()
{
    // Test Case to test the Work Directories in Code Package Activation Context
    // We create some directories inside the work folder and then set the code package activation context.
    // If the directories in the FabricNodeConfig LogicalApplicationDirectories Map are created by the DownloadManager
    // the returned path from CPAC to these directories is a symbolic link to the root directories. In this test case,
    // we created AppDedicatedDataLog and Foo directories inside work and when requested from CPAC
    // will return work\AppDedicatedDataLog and work\Foo directories.
    // If you try to GetApplicationDirectory and the directory doesn't exist error will be thrown.

    FabricNodeContextSPtr config = std::make_shared<FabricNodeContext>();
    Common::FabricNodeConfig::KeyStringValueCollectionMap logicalApplicationDirectoryDirMap;

    ComPointer<ComCodePackageActivationContext> comCodePackageActivationContextCPtr = TestGetComActivationContext();

    ComPointer<IFabricCodePackageActivationContext6> activationContext2CPtr;
    ComPointer<IFabricStringResult> directoryPath;

    auto hr = comCodePackageActivationContextCPtr->QueryInterface(
        IID_IFabricCodePackageActivationContext6,
        activationContext2CPtr.VoidInitializationAddress());
    expect(SUCCEEDED(hr)) << fatal;

    std::wstring workDirectory = comCodePackageActivationContextCPtr->get_WorkDirectory();

    //This is a negative test case.
    hr = activationContext2CPtr->GetDirectory(L"Random", directoryPath.InitializationAddress());
    //shoudnot succeed as the directory is not present
    expect(!SUCCEEDED(hr)) << fatal;

    //Add some directories into the map
    logicalApplicationDirectoryDirMap.insert(std::make_pair(L"ApplicationDedicatedDataLog", L"."));
    logicalApplicationDirectoryDirMap.insert(std::make_pair(L"Foo", L"."));

    //Create directories in work folder
    std::wstring appDedicatedDataLogDirectoryPath = Path::Combine(workDirectory, L"ApplicationDedicatedDataLog");
    auto error = Directory::Create2(appDedicatedDataLogDirectoryPath);
    expect(error.IsSuccess()) << "Unable to create directory work\\ApplicationDedicatedDataLog" << fatal;

    std::wstring fooDirectory = Path::Combine(workDirectory, L"Foo");
    error = Directory::Create2(fooDirectory);
    expect(error.IsSuccess()) << "Unable to create directory work\\Foo" << fatal;

    config->Test_SetLogicalApplicationDirectories(std::move(logicalApplicationDirectoryDirMap));
    comCodePackageActivationContextCPtr = TestGetComActivationContext(config);

    ComPointer<IFabricCodePackageActivationContext6> activationContext2CPtr2;
    ComPointer<IFabricStringResult> fooDirectoryPath;
    ComPointer<IFabricStringResult> appDedicatedDataLogDirectoryPathResult;
    ComPointer<IFabricStringResult> unknownDirectoryPath;

    hr = comCodePackageActivationContextCPtr->QueryInterface(
        IID_IFabricCodePackageActivationContext6,
        activationContext2CPtr2.VoidInitializationAddress());
    expect(SUCCEEDED(hr)) << fatal;

    hr = activationContext2CPtr2->GetDirectory(L"Foo", fooDirectoryPath.InitializationAddress());
    expect(SUCCEEDED(hr)) << fatal;

    hr = activationContext2CPtr2->GetDirectory(L"ApplicationDedicatedDataLog", appDedicatedDataLogDirectoryPathResult.InitializationAddress());
    expect(SUCCEEDED(hr)) << fatal;

    //Try to get some UnknownDirectory. Should return error. This is a negative test case.
    hr = activationContext2CPtr2->GetDirectory(L"Unknown", unknownDirectoryPath.InitializationAddress());
    expect(!SUCCEEDED(hr)) << fatal;

    expect(StringUtility::AreEqualCaseInsensitive(std::wstring(fooDirectoryPath->get_String()), fooDirectory)) << fatal;

    //Delete the created work directories
    error = Directory::Delete(workDirectory, true, true/*deleteReadOnlyFiles*/);
    expect(error.IsSuccess()) << fatal;
}

static const boost::ut::suite<"CodePackageActivationContextTestSuite"> tests = []
{
    using boost::ut::operator""_test;
    "CodePackageActivationContextTestSuite/NodeContextOwnsDirectories"_test = []
    {
        auto node = make_com<ComFabricNodeContextResult, IFabricNodeContextResult2>(
            std::make_shared<FabricNodeContextResult>(
                L"1", 0x100000003ULL, L"node", L"type", L"localhost",
                std::map<std::wstring, std::wstring>{{L"logs", L"/node/logs"}}));
        expect(node->get_NodeContext()->NodeInstanceId == 0x100000003ULL);
        expect(std::wstring(node->get_NodeContext()->NodeName) == L"node");
        ComPointer<IFabricStringResult> path;
        expect(node->GetDirectory(L"missing", path.InitializationAddress()) == FABRIC_E_DIRECTORY_NOT_FOUND);
        expect(!path);
        expect(node->GetDirectory(L"logs", path.InitializationAddress()) == S_OK) << fatal;
        node.Release();
        expect(std::wstring(path->get_String()) == L"/node/logs");
    };
#if defined(PLATFORM_UNIX)
    "CodePackageActivationContextTestSuite/LoadSecurityCredentialsFromActivationContext"_test = [] { Cases().LoadSecurityCredentialsFromActivationContext(); };
#endif
#if defined(PLATFORM_UNIX)
#else
    "CodePackageActivationContextTestSuite/TestComSecurityCredentials"_test = [] { Cases().TestComSecurityCredentials(); };
    "CodePackageActivationContextTestSuite/TestActivationContext"_test = [] { Cases().TestActivationContext(); };
#endif
    "CodePackageActivationContextTestSuite/EndpointReservationLifecycle"_test = [] { Cases().EndpointReservationLifecycle(); };
    "CodePackageActivationContextTestSuite/SecurityUserFactory"_test = [] { Cases().SecurityUserFactory(); };
    "CodePackageActivationContextTestSuite/GuestServiceEndpoints"_test = [] { Cases().GuestServiceEndpoints(); };
    "CodePackageActivationContextTestSuite/SinglePackageActivatorSelection"_test = [] { Cases().SinglePackageActivatorSelection(); };
    "CodePackageActivationContextTestSuite/NonActivatedHostContextLookup"_test = [] { Cases().NonActivatedHostContextLookup(); };
    "CodePackageActivationContextTestSuite/CloseHostLeaseMonitor"_test = [] { Cases().CloseHostLeaseMonitor(); };
    "CodePackageActivationContextTestSuite/PackageDebugEnvironment"_test = [] { Cases().PackageDebugEnvironment(); };
    "CodePackageActivationContextTestSuite/GuestServicesOutliveFactories"_test = [] { Cases().GuestServicesOutliveFactories(); };
    "CodePackageActivationContextTestSuite/GuestServiceCompletedOperation"_test = [] { Cases().GuestServiceCompletedOperation(); };
    "CodePackageActivationContextTestSuite/PackagesOutliveActivationContext"_test = [] { Cases().PackagesOutliveActivationContext(); };
    "CodePackageActivationContextTestSuite/CodePackageChangeNotifications"_test = [] { Cases().CodePackageChangeNotifications(); };
    "CodePackageActivationContextTestSuite/TestActivationContextErrors"_test = [] { Cases().TestActivationContextErrors(); };
    "CodePackageActivationContextTestSuite/TestActivationRuntimeWorkDirectories"_test = [] { Cases().TestActivationRuntimeWorkDirectories(); };
};
}

std::wstring CodePackageActivationContextTest::GetUnitTestFolder()
{
    std::wstring unitTestsFolder;

#if !defined(PLATFORM_UNIX)
    ASSERT_IF(Environment::ExpandEnvironmentStringsW(L"%_NTTREE%\\FabricUnitTests", unitTestsFolder) == 0, "GetUnitTestFolder() failed.");
#else
    unitTestsFolder = Environment::GetExecutablePath();
#endif

    return unitTestsFolder;
}

std::wstring CodePackageActivationContextTest::GetTestFilePath(std::wstring testFileName)
{
    std::wstring folder = Directory::GetCurrentDirectoryW();
    std::wstring filePath = Path::Combine(folder, testFileName);

    if (!File::Exists(filePath))
    {
        std::wstring unitTestsFolder = GetUnitTestFolder();
        return Path::Combine(unitTestsFolder, testFileName);
    }
    else
    {
        return filePath;
    }
}

ComPointer<ComCodePackageActivationContext> CodePackageActivationContextTest::TestGetComActivationContext(std::wstring const & deploymentRoot)
{
    CodePackageActivationContextSPtr activationContextSPtr;
    Client::IpcHealthReportingClientSPtr ipcHealthReportingClientSPtr;
    std::map<std::wstring, std::wstring> testMap;
    Hosting2::FabricNodeContextSPtr fabricNodeContextSPtr = std::make_shared<FabricNodeContext>(
        L"TestNode",
        L"TestNodeId",
        0,
        L"TestNodeTyp",
        L"TestAddress",
        L"TestRuntimeAddress",
        L"TestDirectory",
        L"TestIP",
        L"TestNodeWorkFolder",
        testMap,
        testMap); ;

    ServicePackageIdentifier servicePackageId(CodePackageActivationContextTest::ApplicationId, CodePackageActivationContextTest::PackageName);
    ServicePackageInstanceIdentifier servicePackageInstanceId(servicePackageId, ServicePackageActivationContext(), L"");
    CodePackageInstanceIdentifier codePackageInstanceId(servicePackageInstanceId, CodePackageActivationContextTest::CurrentCodePackageName);

    auto error = CodePackageActivationContext::CreateCodePackageActivationContext(
        codePackageInstanceId,
        ApplicationRolloutVersion,
        deploymentRoot,
        ipcHealthReportingClientSPtr,
        fabricNodeContextSPtr,
        false, /*Not container host*/
        activationContextSPtr);

    VERIFY(
        error.IsSuccess(),
        "Failed to read code package activation context {0}:{1}",
        CodePackageActivationContextTest::ApplicationId,
        CodePackageActivationContextTest::CurrentCodePackageName);

    auto comCodePackageActivationContextCPtr = make_com<ComCodePackageActivationContext>(activationContextSPtr);

    return std::move(comCodePackageActivationContextCPtr);

}

ComPointer<ComCodePackageActivationContext> CodePackageActivationContextTest::TestGetComActivationContextSecurityCredentials()
{
    CodePackageActivationContextSPtr activationContextSPtr;
    Client::IpcHealthReportingClientSPtr ipcHealthReportingClientSPtr;
    std::map<std::wstring, std::wstring> testMap;
    Hosting2::FabricNodeContextSPtr fabricNodeContextSPtr = std::make_shared<FabricNodeContext>(
        L"TestNode",
        L"TestNodeId",
        0,
        L"TestNodeTyp",
        L"TestAddress",
        L"TestRuntimeAddress",
        L"TestDirectory",
        L"TestIP",
        L"TestNodeWorkFolder",
        testMap,
        testMap); ;

    ServicePackageIdentifier servicePackageId(CodePackageActivationContextTest::ApplicationId_App1, CodePackageActivationContextTest::PackageName);
    ServicePackageInstanceIdentifier servicePackageInstanceId(servicePackageId, ServicePackageActivationContext(), L"");
    CodePackageInstanceIdentifier codePackageInstanceId(servicePackageInstanceId, CodePackageActivationContextTest::CurrentCodePackageName);

    auto error = CodePackageActivationContext::CreateCodePackageActivationContext(
        codePackageInstanceId,
        ApplicationRolloutVersion,
        CodePackageActivationContextTest::DeploymentRoot,
        ipcHealthReportingClientSPtr,
        fabricNodeContextSPtr,
        false, /*Not container host*/
        activationContextSPtr);

    VERIFY(
        error.IsSuccess(),
        "Failed to read code package activation context {0}:{1}",
        CodePackageActivationContextTest::ApplicationId,
        CodePackageActivationContextTest::CurrentCodePackageName);

    auto comCodePackageActivationContextCPtr = make_com<ComCodePackageActivationContext>(activationContextSPtr);

    return std::move(comCodePackageActivationContextCPtr);

}

ComPointer<ComCodePackageActivationContext> CodePackageActivationContextTest::TestGetComActivationContext(FabricNodeContextSPtr & config)
{
    CodePackageActivationContextSPtr activationContextSPtr;
    Client::IpcHealthReportingClientSPtr ipcHealthReportingClientSPtr;
    Hosting2::FabricNodeContextSPtr fabricNodeContextSPtr;

    ServicePackageIdentifier servicePackageId(CodePackageActivationContextTest::ApplicationId, CodePackageActivationContextTest::PackageName);
    ServicePackageInstanceIdentifier servicePackageInstanceId(servicePackageId, ServicePackageActivationContext(), L"");
    CodePackageInstanceIdentifier codePackageInstanceId(servicePackageInstanceId, CodePackageActivationContextTest::CurrentCodePackageName);

    auto error = CodePackageActivationContext::CreateCodePackageActivationContext(
        codePackageInstanceId,
        ApplicationRolloutVersion,
        CodePackageActivationContextTest::DeploymentRoot,
        ipcHealthReportingClientSPtr,
        config ? config: fabricNodeContextSPtr,
        false, /*Not container host*/
        activationContextSPtr);

    VERIFY(
        error.IsSuccess(),
        "Failed to read code package activation context {0}:{1}",
        CodePackageActivationContextTest::ApplicationId,
        CodePackageActivationContextTest::CurrentCodePackageName);

    auto comCodePackageActivationContextCPtr = make_com<ComCodePackageActivationContext>(activationContextSPtr);

    return std::move(comCodePackageActivationContextCPtr);

}

void CodePackageActivationContextTest::PrintStatefulServiceType(FABRIC_STATEFUL_SERVICE_TYPE_DESCRIPTION & type, StringWriter & testOutput)
{
    testOutput.WriteLine(
        "StatefulTypeDescription: ServiceTypeName = {0}, PlacementConstraints = '{1}', HasPersistedState = {2}",
        type.ServiceTypeName,
        type.PlacementConstraints,
        type.HasPersistedState);

    if (type.LoadMetrics->Count > 0)
    {
        expect(!(type.LoadMetrics->Items == NULL)) << fatal;

        testOutput.Write("LoadMetrics: [");
        for (ULONG i = 0; i < type.LoadMetrics->Count; ++i)
        {
            const FABRIC_SERVICE_LOAD_METRIC_DESCRIPTION* metricDescription = type.LoadMetrics->Items + i;
            testOutput.Write(" (Name = {0}, PrimaryDefaultLoad = '{1}', SecondaryDefaultLoad = '{2}', Weight = '{3}') ",
                metricDescription->Name,
                metricDescription->PrimaryDefaultLoad,
                metricDescription->SecondaryDefaultLoad,
                metricDescription->Weight);
        }
        testOutput.WriteLine("]");
    }

    if (type.Extensions->Count > 0)
    {
        expect(!(type.Extensions->Items == NULL)) << fatal;

        testOutput.Write("Extensions: [");
        for (ULONG i = 0; i < type.Extensions->Count; ++i)
        {
            const FABRIC_SERVICE_TYPE_DESCRIPTION_EXTENSION* descriptionExtension = type.Extensions->Items + i;
            testOutput.Write(" (Name = {0}, Value = {1}) ", descriptionExtension->Name, descriptionExtension->Value);
        }
        testOutput.WriteLine("]");
    }
}

void CodePackageActivationContextTest::PrintStatelessServiceType(FABRIC_STATELESS_SERVICE_TYPE_DESCRIPTION & type, StringWriter & testOutput)
{
    testOutput.WriteLine(
        "StatelessTypeDescription: ServiceTypeName = {0}, PlacementConstraints = '{1}'",
        type.ServiceTypeName,
        type.PlacementConstraints);

    if (type.LoadMetrics->Count > 0)
    {
        expect(!(type.LoadMetrics->Items == NULL)) << fatal;

        testOutput.Write("LoadMetrics: [");
        for (ULONG i = 0; i < type.LoadMetrics->Count; ++i)
        {
            const FABRIC_SERVICE_LOAD_METRIC_DESCRIPTION* metricDescription = type.LoadMetrics->Items + i;
            testOutput.Write(" (Name = {0}, PrimaryDefaultLoad = '{1}', SecondaryDefaultLoad = '{2}', Weight = '{3}') ",
                metricDescription->Name,
                metricDescription->PrimaryDefaultLoad,
                metricDescription->SecondaryDefaultLoad,
                metricDescription->Weight);
        }
        testOutput.WriteLine("]");
    }

    if (type.Extensions->Count > 0)
    {
        expect(!(type.Extensions->Items == NULL)) << fatal;

        testOutput.Write("Extensions: [");
        for (ULONG i = 0; i < type.Extensions->Count; ++i)
        {
            const FABRIC_SERVICE_TYPE_DESCRIPTION_EXTENSION* descriptionExtension = type.Extensions->Items + i;
            std::wstring descriptionExtensionValue = std::wstring(descriptionExtension->Value);
            descriptionExtensionValue.erase(descriptionExtensionValue.begin());
            testOutput.Write(" (Name = {0}, Value = {1}) ", descriptionExtension->Name, descriptionExtension->Value);
        }
        testOutput.WriteLine("]");
    }
}

void CodePackageActivationContextTest::VerifyComSecurityCredentials(SecuritySettings credentials)
{
    std::shared_ptr<Common::X509FindValue> findValue;
    X509FindValue::Create(X509FindType::FindByThumbprint, CodePackageActivationContextTest::ComSecurityCertIssuerThumbprint1, findValue);
    CertContextUPtr cert;
    auto error = CryptoUtility::GetCertificate(
        X509StoreLocation::LocalMachine,
        L"Root",
        findValue,
        cert);
    expect(error.IsSuccess()) << fatal;
    X509PubKey::SPtr certIssuerPubKey = std::make_shared<X509PubKey>(cert.get());
    Thumbprint::SPtr certIssuerThumbprint;
    error = Thumbprint::Create(cert.get(), certIssuerThumbprint);
    expect(error.IsSuccess()) << fatal;

    std::shared_ptr<Common::X509FindValue> findValue2;
    X509FindValue::Create(X509FindType::FindByThumbprint, CodePackageActivationContextTest::ComSecurityCertIssuerThumbprint2, findValue2);
    CertContextUPtr cert2;
    error = CryptoUtility::GetCertificate(
        X509StoreLocation::LocalMachine,
        L"Root",
        findValue,
        cert2);
    expect(error.IsSuccess()) << fatal;
    X509PubKey::SPtr certIssuerPubKey2 = std::make_shared<X509PubKey>(cert2.get());
    Thumbprint::SPtr certIssuerThumbprint2;
    error = Thumbprint::Create(cert2.get(), certIssuerThumbprint2);
    expect(error.IsSuccess()) << fatal;

    std::wstring certCName = L"WinFabric-Test-SAN1-Alice";
    SecurityConfig::X509NameMapBase::const_iterator match;
    bool matched = credentials.RemoteX509Names().Match(
        certCName,
        certIssuerPubKey,
        certIssuerThumbprint,
        match);
    expect(matched) << fatal;
    expect(match->second.Size() == 2) << fatal;

    matched = credentials.RemoteX509Names().Match(
        certCName,
        certIssuerPubKey,
        match);
    expect(matched) << fatal;
    expect(match->second.Size() == 2) << fatal;

    matched = credentials.RemoteX509Names().Match(
        certCName,
        certIssuerThumbprint,
        match);
    expect(!(matched)) << fatal;

    matched = credentials.RemoteX509Names().Match(
    certCName,
    certIssuerPubKey2,
    certIssuerThumbprint2,
    match);

    expect(matched) << fatal;
    expect(match->second.Size() == 2) << fatal;

    matched = credentials.RemoteX509Names().Match(
    certCName,
    certIssuerPubKey2,
    match);
    expect(matched) << fatal;
    expect(match->second.Size() == 2) << fatal;

    matched = credentials.RemoteX509Names().Match(
    certCName,
    certIssuerThumbprint2,
    match);
    expect(!(matched)) << fatal;
}
