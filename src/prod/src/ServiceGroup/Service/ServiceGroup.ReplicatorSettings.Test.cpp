// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ConfigSettings.h"
#include <cstdint>
#include "Common/CryptoUtility.h"
#include "Common/Serializable.h"
import opensf.common.json;
#include "Common/StringResource.h"
#include "resources/Resources.h"
#include "ServiceGroup.ReplicatorSettings.h"
#include "Common/FabricSerializer.h"
#include "Common/ParameterValidator.h"
#include "Common/StringUtility.h"
#include "Common/WaitHandle.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

#ifdef SF_SERVICE_GROUP_TEST_NODE_CONTEXT
// The standalone test process has no FabricRuntime or registered application host.
namespace
{
    class TestNodeContextResult : public IFabricNodeContextResult2, private Common::ComUnknownBase
    {
        BEGIN_COM_INTERFACE_LIST(TestNodeContextResult)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricNodeContextResult)
            COM_INTERFACE_ITEM(IID_IFabricNodeContextResult, IFabricNodeContextResult)
            COM_INTERFACE_ITEM(IID_IFabricNodeContextResult2, IFabricNodeContextResult2)
        END_COM_INTERFACE_LIST()

    public:
        TestNodeContextResult() { context_.IPAddressOrFQDN = L"127.0.0.1"; }

        FABRIC_NODE_CONTEXT const * STDMETHODCALLTYPE get_NodeContext() override { return &context_; }
        HRESULT STDMETHODCALLTYPE GetDirectory(LPCWSTR, IFabricStringResult **) override { return E_NOTIMPL; }

    private:
        FABRIC_NODE_CONTEXT context_{};
    };
}

HRESULT FabricGetNodeContext(void ** nodeContext)
{
    return Common::make_com<TestNodeContextResult>()->QueryInterface(IID_IFabricNodeContextResult2, nodeContext);
}
#endif

namespace ServiceGroupTests
{
    using namespace Common;
    using namespace ServiceGroup;

#define HAS_FLAG(replicatorSettings, flag) \
    (flag == (flag & (replicatorSettings->Flags)))

#define VERIFY_HAS_FLAG(replicatorSettings, flag) \
    expect(HAS_FLAG(replicatorSettings, flag)) << fatal;

#define VERIFY_NOT_HAS_FLAG(replicatorSettings, flag) \
    expect(!(HAS_FLAG(replicatorSettings, flag))) << fatal;

    class DummyConfig : public IFabricConfigurationPackage2,
                        public IFabricCodePackageActivationContext,
                        private Common::ComUnknownBase
    {
        DENY_COPY(DummyConfig)

        BEGIN_COM_INTERFACE_LIST(DummyConfig)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricConfigurationPackage)
            COM_INTERFACE_ITEM(IID_IFabricConfigurationPackage, IFabricConfigurationPackage)
            COM_INTERFACE_ITEM(IID_IFabricConfigurationPackage2, IFabricConfigurationPackage2)
            COM_INTERFACE_ITEM(IID_IFabricCodePackageActivationContext, IFabricCodePackageActivationContext)
        END_COM_INTERFACE_LIST()

    public:

        DummyConfig(std::wstring const & sectionName) :
            sectionName_(sectionName),
            endpointList_(nullptr)
        {
        }

        ~DummyConfig()
        {
        }

        //
        // IFabricConfigurationPackage members
        //
        const FABRIC_CONFIGURATION_PACKAGE_DESCRIPTION *STDMETHODCALLTYPE get_Description(void)
        {
            Common::Assert::CodingError("Unexpected call");
        }
        
        LPCWSTR STDMETHODCALLTYPE get_Path(void)
        {
            Common::Assert::CodingError("Unexpected call");
        }
        
        const FABRIC_CONFIGURATION_SETTINGS *STDMETHODCALLTYPE get_Settings(void)
        {
            Common::Assert::CodingError("Unexpected call");
        }
        
        HRESULT STDMETHODCALLTYPE GetSection( 
            /* [in] */ LPCWSTR sectionName,
            /* [out] */ const FABRIC_CONFIGURATION_SECTION **bufferedValue)
        {
            (void)sectionName;
            (void)bufferedValue;
            Common::Assert::CodingError("Unexpected call");
        }
        
        HRESULT STDMETHODCALLTYPE GetValue( 
            /* [in] */ LPCWSTR sectionName,
            /* [in] */ LPCWSTR parameterName,
            /* [out] */ BOOLEAN *isEncrypted,
            /* [out] */ LPCWSTR *bufferedValue)
        {
            if (sectionName == nullptr || parameterName == nullptr || bufferedValue == nullptr)
            {
                Common::Assert::CodingError("Parameters must not be null");
            }

            if (std::wstring(sectionName) != sectionName_)
            {
                return FABRIC_E_CONFIGURATION_SECTION_NOT_FOUND;
            }

            auto entry = settings_.find(std::wstring(parameterName));
            if (settings_.end() == entry)
            {
                return FABRIC_E_CONFIGURATION_PARAMETER_NOT_FOUND;
            }
            
            *isEncrypted = false;
            *bufferedValue = entry->second.c_str();

            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE GetValues(
            /* [in] */ LPCWSTR sectionName,
            /* [in] */ LPCWSTR parameterPrefix,
            /* [out] */ FABRIC_CONFIGURATION_PARAMETER_LIST ** bufferedValue)
        {
            if ((sectionName == nullptr) || (parameterPrefix == nullptr) || (bufferedValue == nullptr))
            {
                Common::Assert::CodingError("Parameters must not be null");
            }

            if (std::wstring(sectionName) != sectionName_)
            {
                return FABRIC_E_CONFIGURATION_SECTION_NOT_FOUND;
            }

            std::list<ConfigParameter> values;
            for (auto it = settings_.begin(); it != settings_.end(); ++it)
            {
                if (StringUtility::StartsWithCaseInsensitive<std::wstring>(it->first, parameterPrefix))
                {
                    ConfigParameter param;
                    param.Name = it->first;
                    param.Value = it->second;
                    values.emplace_back(param);
                }
            }

            if (values.empty())
            {
                return ::FABRIC_E_CONFIGURATION_PARAMETER_NOT_FOUND;
            }

            auto parameterList = heap_.AddItem<FABRIC_CONFIGURATION_PARAMETER_LIST>();
            parameterList->Count = static_cast<ULONG>(values.size());
            auto parameterItems = heap_.AddArray<FABRIC_CONFIGURATION_PARAMETER>(values.size());
            parameterList->Items = parameterItems.data();
            int i = 0;
            for (auto iter = values.begin(); iter != values.end(); ++iter)
            {
                iter->ToPublicApi(heap_, parameterItems[i]);
                i++;
            }

            *bufferedValue = parameterList;

            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE DecryptValue(
            /* [in] */ LPCWSTR encryptedValue,
            /* [out] */ IFabricStringResult ** decryptedValue)
        {
            (void)encryptedValue;
            (void)decryptedValue;
            // The value returned by GetValue method is always unencrypted.
            // So no implementation of DecryptValue is provided.
            return E_NOTIMPL;
        }


       void AddValue(std::wstring const & name, std::wstring const & value)
        {
            settings_.insert(std::make_pair(name, value));
        }

       void RemoveValue(std::wstring const & name)
        {
            settings_.erase(name);
        }

        //
        // IFabricCodePackageActivationContextMembers
        //
        LPCWSTR STDMETHODCALLTYPE get_ContextId(void)
        {
            Common::Assert::CodingError("Unexpected call");
        }
        
        LPCWSTR STDMETHODCALLTYPE get_CodePackageName(void)
        {
            Common::Assert::CodingError("Unexpected call");
        }
        
        LPCWSTR STDMETHODCALLTYPE get_CodePackageVersion(void)
        {
            Common::Assert::CodingError("Unexpected call");
        }
        
        LPCWSTR STDMETHODCALLTYPE get_WorkDirectory(void)
        {
            Common::Assert::CodingError("Unexpected call");
        }
        
        LPCWSTR STDMETHODCALLTYPE get_LogDirectory(void)
        {
            Common::Assert::CodingError("Unexpected call");
        }
        
        LPCWSTR STDMETHODCALLTYPE get_TempDirectory(void)
        {
            Common::Assert::CodingError("Unexpected call");
        }
        
        const FABRIC_SERVICE_TYPE_DESCRIPTION_LIST *STDMETHODCALLTYPE get_ServiceTypes(void)
        {
            Common::Assert::CodingError("Unexpected call");
        }
        
        const FABRIC_SERVICE_GROUP_TYPE_DESCRIPTION_LIST *STDMETHODCALLTYPE get_ServiceGroupTypes(void)
        {
            Common::Assert::CodingError("Unexpected call");
        }
        
        const FABRIC_APPLICATION_PRINCIPALS_DESCRIPTION *STDMETHODCALLTYPE get_ApplicationPrincipals(void)
        {
            Common::Assert::CodingError("Unexpected call");
        }
        
        const FABRIC_ENDPOINT_RESOURCE_DESCRIPTION_LIST *STDMETHODCALLTYPE get_ServiceEndpointResources(void)
        {
            if (nullptr != endpointList_)
            {
                return endpointList_;
            }
            
            auto endpointList = endpointHeap_.AddItem<FABRIC_ENDPOINT_RESOURCE_DESCRIPTION_LIST>();

            endpointList->Count = (ULONG)endpoints_.size();
            auto endpoints = endpointHeap_.AddArray<FABRIC_ENDPOINT_RESOURCE_DESCRIPTION>(endpoints_.size());

            std::size_t cnt = 0;
            for (auto it = std::begin(endpoints_); it != std::end(endpoints_); ++it, ++cnt)
            {
                endpoints[cnt].Name = endpointHeap_.AddString(it->first);
                endpoints[cnt].Type = endpointHeap_.AddString(it->second.Type);
                endpoints[cnt].Protocol = endpointHeap_.AddString(it->second.Protocol);
                endpoints[cnt].CertificateName = endpointHeap_.AddString(it->second.CertificateName);
                endpoints[cnt].Port = it->second.Port;
                endpoints[cnt].Reserved = nullptr;
            }

            endpointList->Items = endpoints.data();
            endpointList_ = endpointList;

            return endpointList_;
        }
        
        HRESULT STDMETHODCALLTYPE GetServiceEndpointResource( 
            /* [in] */ LPCWSTR serviceEndpointResourceName,
            /* [out] */ const FABRIC_ENDPOINT_RESOURCE_DESCRIPTION **bufferedValue)
        {
            (void)serviceEndpointResourceName;
            (void)bufferedValue;
            Common::Assert::CodingError("Unexpected call");
        }
        
        HRESULT STDMETHODCALLTYPE GetCodePackageNames( 
            /* [out] */ IFabricStringListResult **names)
        {
            (void)names;
            Common::Assert::CodingError("Unexpected call");
        }
        
        HRESULT STDMETHODCALLTYPE GetConfigurationPackageNames( 
            /* [out] */ IFabricStringListResult **names)
        {
            (void)names;
            Common::Assert::CodingError("Unexpected call");
        }
        
        HRESULT STDMETHODCALLTYPE GetDataPackageNames( 
            /* [out] */ IFabricStringListResult **names)
        {
            (void)names;
            Common::Assert::CodingError("Unexpected call");
        }
        
        HRESULT STDMETHODCALLTYPE GetCodePackage( 
            /* [in] */ LPCWSTR codePackageName,
            /* [out] */ IFabricCodePackage **codePackage)
        {
            (void)codePackageName;
            (void)codePackage;
            Common::Assert::CodingError("Unexpected call");
        }
        
        HRESULT STDMETHODCALLTYPE GetConfigurationPackage( 
            /* [in] */ LPCWSTR configPackageName,
            /* [out] */ IFabricConfigurationPackage **configPackage)
        {
            (void)configPackageName;
            (void)configPackage;
            Common::Assert::CodingError("Unexpected call");
        }
        
        HRESULT STDMETHODCALLTYPE GetDataPackage( 
            /* [in] */ LPCWSTR dataPackageName,
            /* [out] */ IFabricDataPackage **dataPackage)
        {
            (void)dataPackageName;
            (void)dataPackage;
            Common::Assert::CodingError("Unexpected call");
        }
        
        HRESULT STDMETHODCALLTYPE RegisterCodePackageChangeHandler( 
            /* [in] */ IFabricCodePackageChangeHandler *callback,
            /* [out] */ LONGLONG *callbackHandle)
        {
            (void)callback;
            (void)callbackHandle;
            Common::Assert::CodingError("Unexpected call");
        }
        
        HRESULT STDMETHODCALLTYPE UnregisterCodePackageChangeHandler( 
            /* [in] */ LONGLONG callbackHandle)
        {
            (void)callbackHandle;
            Common::Assert::CodingError("Unexpected call");
        }
        
        HRESULT STDMETHODCALLTYPE RegisterConfigurationPackageChangeHandler( 
            /* [in] */ IFabricConfigurationPackageChangeHandler *callback,
            /* [out] */ LONGLONG *callbackHandle)
        {
            (void)callback;
            (void)callbackHandle;
            Common::Assert::CodingError("Unexpected call");
        }
        
        HRESULT STDMETHODCALLTYPE UnregisterConfigurationPackageChangeHandler( 
            /* [in] */ LONGLONG callbackHandle)
        {
            (void)callbackHandle;
            Common::Assert::CodingError("Unexpected call");
        }
        
        HRESULT STDMETHODCALLTYPE RegisterDataPackageChangeHandler( 
            /* [in] */ IFabricDataPackageChangeHandler *callback,
            /* [out] */ LONGLONG *callbackHandle)
        {
            (void)callback;
            (void)callbackHandle;
            Common::Assert::CodingError("Unexpected call");
        }
        
        HRESULT STDMETHODCALLTYPE UnregisterDataPackageChangeHandler( 
            /* [in] */ LONGLONG callbackHandle)
        {
            (void)callbackHandle;
            Common::Assert::CodingError("Unexpected call");
        }

        void AddEndpoint(std::wstring const & name, std::wstring const & protocol, std::wstring const & type, ULONG port, std::wstring const & certname)
        {
            endpointList_ = nullptr;

            EndpointResource resource;
            resource.Protocol = protocol;
            resource.Type = type;
            resource.Port = port;
            resource.CertificateName = certname;

            endpoints_.insert(std::make_pair(name, resource));
        }

        void RemoveEndpoint(std::wstring const & name)
        {
            endpointList_ = nullptr;

            endpoints_.erase(name);
        }

    private:

        struct EndpointResource
        {
            std::wstring Protocol;
            std::wstring Type;
            ULONG Port;
            std::wstring CertificateName;
        };

        std::map<std::wstring, std::wstring> settings_;
        std::map<std::wstring, EndpointResource> endpoints_;

        Common::ScopedHeap endpointHeap_;
        FABRIC_ENDPOINT_RESOURCE_DESCRIPTION_LIST* endpointList_;

        std::wstring sectionName_;
        ScopedHeap heap_;
    };

    class ReplicatorSettingsTest
    {
    };

    namespace ReplicatorSettingsTestSuite
    {
    struct Cases : ReplicatorSettingsTest
    {
        void CreateFromEmptyConfigurationPackage();
        void CreateFromEmptyConfigurationPackageWithMissingSection();
        void CreateWithInternalTcpEndpoint();
        void CreateWithEndpointNoMatch();
        void CreateWithInvalidEndpointSettings();
        void CreateWithSecuritySettings();
        void CreateWithSecuritySettingsWithIssuerStores();
        void CreateWithInvalidSecuritySettings();
        void CreateWithSettings();
        void CreateWithInvalidSettings();
    };

    void Cases::CreateFromEmptyConfigurationPackage()
    {
        Common::Guid partitionId;
        ReplicatorSettings settings(partitionId);

        ComPointer<DummyConfig> config = make_com<DummyConfig>(L"ReplicatorSettings");

        ComPointer<IFabricCodePackageActivationContext> context;
        expect(SUCCEEDED(config->QueryInterface(IID_IFabricCodePackageActivationContext, context.VoidInitializationAddress()))) << fatal;

        ComPointer<IFabricConfigurationPackage> package;
        expect(SUCCEEDED(config->QueryInterface(IID_IFabricConfigurationPackage, package.VoidInitializationAddress()))) << fatal;

        HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
        expect(publicApiValue == nullptr) << fatal;
    }

    void Cases::CreateFromEmptyConfigurationPackageWithMissingSection()
    {
        Common::Guid partitionId;
        ReplicatorSettings settings(partitionId);

        //
        // make sure the ReplicatorSettings section does not exist
        //
        ComPointer<DummyConfig> config = make_com<DummyConfig>(L"SomeUnrelatedSection");

        ComPointer<IFabricCodePackageActivationContext> context;
        expect(SUCCEEDED(config->QueryInterface(IID_IFabricCodePackageActivationContext, context.VoidInitializationAddress()))) << fatal;

        ComPointer<IFabricConfigurationPackage> package;
        expect(SUCCEEDED(config->QueryInterface(IID_IFabricConfigurationPackage, package.VoidInitializationAddress()))) << fatal;

        HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
        expect(publicApiValue == nullptr) << fatal;
    }

#ifdef SF_SERVICE_GROUP_TEST_NODE_CONTEXT
    void Cases::CreateWithInternalTcpEndpoint()
    {
        ReplicatorSettings settings(Guid::NewGuid());
        auto config = make_com<DummyConfig>(L"ReplicatorSettings");
        config->AddEndpoint(L"Replication", L"tcp", L"Internal", 40000, L"");
        config->AddValue(ReplicatorSettingsNames::ReplicatorEndpoint, L"Replication");

        expect(S_OK == settings.ReadFromConfigurationPackage(config.GetRawPointer(), config.GetRawPointer())) << fatal;
        auto result = settings.GetRawPointer();
        expect(result != nullptr) << fatal;
        VERIFY_HAS_FLAG(result, FABRIC_REPLICATOR_ADDRESS);
        expect(result->ReplicatorAddress != nullptr) << fatal;
        expect(std::wstring(result->ReplicatorAddress) == L"127.0.0.1:40000");
    }
#endif

    void Cases::CreateWithEndpointNoMatch()
    {
        Common::Guid partitionId;
        ReplicatorSettings settings(partitionId);

        ComPointer<DummyConfig> config = make_com<DummyConfig>(L"ReplicatorSettings");

        //
        // Missspelled/missing endpoint resource
        //
        config->AddEndpoint(L"MyReplicatorEndpoint_ResourceName", L"tcp", L"Internal", 40000, L"");
        config->AddValue(ReplicatorSettingsNames::ReplicatorEndpoint, L"MyReplicatorEndpoint_WrongResourceName");

        ComPointer<IFabricCodePackageActivationContext> context;
        expect(SUCCEEDED(config->QueryInterface(IID_IFabricCodePackageActivationContext, context.VoidInitializationAddress()))) << fatal;

        ComPointer<IFabricConfigurationPackage> package;
        expect(SUCCEEDED(config->QueryInterface(IID_IFabricConfigurationPackage, package.VoidInitializationAddress()))) << fatal;

        //
        // Specified endpoint is missing. This should fail.
        //
        HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
        expect(FAILED(hr)) << fatal;

        FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
        expect(publicApiValue == nullptr) << fatal;
    }

    void Cases::CreateWithInvalidEndpointSettings()
    {
        Common::Guid partitionId;
        

        ComPointer<DummyConfig> config = make_com<DummyConfig>(L"ReplicatorSettings");

        ComPointer<IFabricCodePackageActivationContext> context;
        expect(SUCCEEDED(config->QueryInterface(IID_IFabricCodePackageActivationContext, context.VoidInitializationAddress()))) << fatal;

        ComPointer<IFabricConfigurationPackage> package;
        expect(SUCCEEDED(config->QueryInterface(IID_IFabricConfigurationPackage, package.VoidInitializationAddress()))) << fatal;

        //
        // Input endpoints are not supported as replicator endpoints
        //
        config->AddEndpoint(L"MyReplicatorEndpoint", L"tcp", L"Input", 40000, L"");
        config->AddValue(ReplicatorSettingsNames::ReplicatorEndpoint, L"MyReplicatorEndpoint");

        ReplicatorSettings settingsInputEndpoint(partitionId);
        HRESULT hr = settingsInputEndpoint.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
        expect(FAILED(hr)) << fatal;

        FABRIC_REPLICATOR_SETTINGS* publicApiValue = settingsInputEndpoint.GetRawPointer();
        expect(publicApiValue == nullptr) << fatal;

        //
        // Non tcp endpoints are not supported as replicator endpoints
        //
        config->RemoveEndpoint(L"MyReplicatorEndpoint");
        config->AddEndpoint(L"MyReplicatorEndpoint", L"http", L"Internal", 40000, L"");
        
        ReplicatorSettings settingsHttpEndpoint(partitionId);
        hr = settingsHttpEndpoint.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
        expect(FAILED(hr)) << fatal;

        publicApiValue = settingsHttpEndpoint.GetRawPointer();
        expect(publicApiValue == nullptr) << fatal;
    }

    void Cases::CreateWithSecuritySettings()
    {
        Common::Guid partitionId;
        ReplicatorSettings settings(partitionId);

        ComPointer<DummyConfig> config = make_com<DummyConfig>(L"ReplicatorSettings");

        config->AddValue(ReplicatorSettingsNames::AllowedCommonNames, L"bob");
        config->AddValue(ReplicatorSettingsNames::FindType, wformatString(X509FindType::FindBySubjectName));
        config->AddValue(ReplicatorSettingsNames::FindValue, L"CN=WinFabric-Test-SAN1-Alice");
        config->AddValue(ReplicatorSettingsNames::FindValueSecondary, L"CN=WinFabric-Test-SAN1-Bob");
        config->AddValue(ReplicatorSettingsNames::CredentialType, L"X509");
        config->AddValue(ReplicatorSettingsNames::StoreLocation, wformatString(X509Default::StoreLocation()));
        config->AddValue(ReplicatorSettingsNames::StoreName, X509Default::StoreName()); 
        config->AddValue(ReplicatorSettingsNames::ProtectionLevel, wformatString(Transport::ProtectionLevel::EncryptAndSign));

        ComPointer<IFabricCodePackageActivationContext> context;
        expect(SUCCEEDED(config->QueryInterface(IID_IFabricCodePackageActivationContext, context.VoidInitializationAddress()))) << fatal;

        ComPointer<IFabricConfigurationPackage> package;
        expect(SUCCEEDED(config->QueryInterface(IID_IFabricConfigurationPackage, package.VoidInitializationAddress()))) << fatal;

        HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
        expect(publicApiValue != nullptr) << fatal;

        VERIFY_HAS_FLAG(publicApiValue, FABRIC_REPLICATOR_SECURITY);
        expect(publicApiValue->SecurityCredentials != nullptr) << fatal;

        expect(FABRIC_SECURITY_CREDENTIAL_KIND_X509 == publicApiValue->SecurityCredentials->Kind) << fatal;
        expect(publicApiValue->SecurityCredentials->Value != nullptr) << fatal;

        FABRIC_X509_CREDENTIALS const * credentials = (FABRIC_X509_CREDENTIALS const*)(publicApiValue->SecurityCredentials->Value);
        FABRIC_X509_CREDENTIALS_EX1 const * x509Ex1 = (FABRIC_X509_CREDENTIALS_EX1 const *)credentials->Reserved;
        FABRIC_X509_CREDENTIALS_EX2 const * x509Ex2 = (FABRIC_X509_CREDENTIALS_EX2 const *)x509Ex1->Reserved;

        expect(credentials->StoreName != nullptr) << fatal;
        expect(credentials->FindValue != nullptr) << fatal;
        expect(FABRIC_PROTECTION_LEVEL_ENCRYPTANDSIGN == credentials->ProtectionLevel) << fatal;
        expect(X509Default::StoreLocation_Public() == credentials->StoreLocation) << fatal;
        expect(X509Default::StoreName() == std::wstring(credentials->StoreName)) << fatal;
        expect(std::wstring(L"CN=WinFabric-Test-SAN1-Alice") == std::wstring((LPCWSTR)credentials->FindValue)) << fatal;
        expect(std::wstring(L"CN=WinFabric-Test-SAN1-Bob") == std::wstring((LPCWSTR)x509Ex2->FindValueSecondary)) << fatal;
        expect(FABRIC_X509_FIND_TYPE_FINDBYSUBJECTNAME == credentials->FindType) << fatal;
    }

    void Cases::CreateWithSecuritySettingsWithIssuerStores()
    {
        Common::Guid partitionId;
        ReplicatorSettings settings(partitionId);

        ComPointer<DummyConfig> config = make_com<DummyConfig>(L"ReplicatorSettings");

        config->AddValue(ReplicatorSettingsNames::AllowedCommonNames, L"WinFabric-Test-SAN1-Bob");
        config->AddValue(ReplicatorSettingsNames::ApplicationIssuerStorePrefix + L"WinFabric-Test-TA-CA", L"Root");
        config->AddValue(ReplicatorSettingsNames::ApplicationIssuerStorePrefix + L"WinFabric-Test-Expired", L"Root");
        config->AddValue(ReplicatorSettingsNames::FindType, wformatString(X509FindType::FindBySubjectName));
        config->AddValue(ReplicatorSettingsNames::FindValue, L"WinFabric-Test-SAN1-Alice");
        config->AddValue(ReplicatorSettingsNames::CredentialType, L"X509");
        config->AddValue(ReplicatorSettingsNames::StoreLocation, wformatString(X509Default::StoreLocation()));
        config->AddValue(ReplicatorSettingsNames::StoreName, X509Default::StoreName());
        config->AddValue(ReplicatorSettingsNames::ProtectionLevel, wformatString(Transport::ProtectionLevel::EncryptAndSign));

        ComPointer<IFabricCodePackageActivationContext> context;
        expect(SUCCEEDED(config->QueryInterface(IID_IFabricCodePackageActivationContext, context.VoidInitializationAddress()))) << fatal;

        ComPointer<IFabricConfigurationPackage> package;
        expect(SUCCEEDED(config->QueryInterface(IID_IFabricConfigurationPackage, package.VoidInitializationAddress()))) << fatal;

        HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
        expect(publicApiValue != nullptr) << fatal;

        VERIFY_HAS_FLAG(publicApiValue, FABRIC_REPLICATOR_SECURITY);
        expect(publicApiValue->SecurityCredentials != nullptr) << fatal;

        expect(FABRIC_SECURITY_CREDENTIAL_KIND_X509 == publicApiValue->SecurityCredentials->Kind) << fatal;
        expect(publicApiValue->SecurityCredentials->Value != nullptr) << fatal;

        FABRIC_X509_CREDENTIALS const * credentials = (FABRIC_X509_CREDENTIALS const*)(publicApiValue->SecurityCredentials->Value);
        FABRIC_X509_CREDENTIALS_EX1 const * x509Ex1 = (FABRIC_X509_CREDENTIALS_EX1 const *)credentials->Reserved;
        FABRIC_X509_CREDENTIALS_EX2 const * x509Ex2 = (FABRIC_X509_CREDENTIALS_EX2 const *)x509Ex1->Reserved;
        FABRIC_X509_CREDENTIALS_EX3 const * x509Ex3 = (FABRIC_X509_CREDENTIALS_EX3 const *)x509Ex2->Reserved;

        expect(credentials->StoreName != nullptr) << fatal;
        expect(credentials->FindValue != nullptr) << fatal;
        expect(FABRIC_PROTECTION_LEVEL_ENCRYPTANDSIGN == credentials->ProtectionLevel) << fatal;
        expect(X509Default::StoreLocation_Public() == credentials->StoreLocation) << fatal;
        expect(X509Default::StoreName() == std::wstring(credentials->StoreName)) << fatal;
        expect(std::wstring(L"WinFabric-Test-SAN1-Alice") == std::wstring((LPCWSTR)credentials->FindValue)) << fatal;
        expect(FABRIC_X509_FIND_TYPE_FINDBYSUBJECTNAME == credentials->FindType) << fatal;
        expect(x509Ex2->RemoteX509NameCount == 1) << fatal;

        expect(x509Ex3->RemoteCertIssuerCount == 2) << fatal;
        expect(x509Ex3->RemoteCertIssuers[0].IssuerStoreCount == 1) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(x509Ex3->RemoteCertIssuers[0].Name, L"WinFabric-Test-Expired")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(x509Ex3->RemoteCertIssuers[0].IssuerStores[0], L"Root")) << fatal;
        expect(x509Ex3->RemoteCertIssuers[1].IssuerStoreCount == 1) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(x509Ex3->RemoteCertIssuers[1].Name, L"WinFabric-Test-TA-CA")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(x509Ex3->RemoteCertIssuers[1].IssuerStores[0], L"Root")) << fatal;
    }

    void Cases::CreateWithInvalidSecuritySettings()
    {
        Common::Guid partitionId;
        ReplicatorSettings settings(partitionId);

        ComPointer<DummyConfig> config = make_com<DummyConfig>(L"ReplicatorSettings");

        //
        // Any of this will cause security settings to fail
        //
        config->AddValue(ReplicatorSettingsNames::AllowedCommonNames, L"bob");
        config->AddValue(ReplicatorSettingsNames::FindType, L"FindLongestC++File");
        config->AddValue(ReplicatorSettingsNames::FindValue, L"the dude");
        config->AddValue(ReplicatorSettingsNames::CredentialType, L"1701");
        config->AddValue(ReplicatorSettingsNames::StoreLocation, L"LeftMachine");
        config->AddValue(ReplicatorSettingsNames::StoreName, L"Yours");
        config->AddValue(ReplicatorSettingsNames::ProtectionLevel, L"Pretend");

        ComPointer<IFabricCodePackageActivationContext> context;
        expect(SUCCEEDED(config->QueryInterface(IID_IFabricCodePackageActivationContext, context.VoidInitializationAddress()))) << fatal;

        ComPointer<IFabricConfigurationPackage> package;
        expect(SUCCEEDED(config->QueryInterface(IID_IFabricConfigurationPackage, package.VoidInitializationAddress()))) << fatal;

        HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
        expect(!(SUCCEEDED(hr))) << fatal;

        FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
        expect(publicApiValue == nullptr) << fatal;
    }

    void Cases::CreateWithSettings()
    {
        Common::Guid partitionId;
        ReplicatorSettings settings(partitionId);

        ComPointer<DummyConfig> config = make_com<DummyConfig>(L"ReplicatorSettings");

        config->AddValue(ReplicatorSettingsNames::BatchAcknowledgementIntervalMilliseconds, L"20");
        config->AddValue(ReplicatorSettingsNames::InitialCopyQueueSize, L"30");
        config->AddValue(ReplicatorSettingsNames::InitialReplicationQueueSize, L"31");
        config->AddValue(ReplicatorSettingsNames::MaxCopyQueueSize, L"60");
        config->AddValue(ReplicatorSettingsNames::MaxReplicationQueueSize, L"61");
        config->AddValue(ReplicatorSettingsNames::RequireServiceAck, L"true");
        config->AddValue(ReplicatorSettingsNames::RetryIntervalMilliseconds, L"70");
        config->AddValue(ReplicatorSettingsNames::SecondaryClearAcknowledgedOperations, L"true");
        config->AddValue(ReplicatorSettingsNames::MaxReplicationQueueMemorySize, L"1024");
        config->AddValue(ReplicatorSettingsNames::MaxReplicationMessageSize, L"9999");
        config->AddValue(ReplicatorSettingsNames::UseStreamFaultsAndEndOfStreamOperationAck, L"false"); // true is not supported
        config->AddValue(ReplicatorSettingsNames::MaxSecondaryReplicationQueueMemorySize, L"1024");
        config->AddValue(ReplicatorSettingsNames::InitialSecondaryReplicationQueueSize, L"33");
        config->AddValue(ReplicatorSettingsNames::MaxSecondaryReplicationQueueSize, L"63");
        config->AddValue(ReplicatorSettingsNames::MaxPrimaryReplicationQueueMemorySize, L"124");
        config->AddValue(ReplicatorSettingsNames::InitialPrimaryReplicationQueueSize, L"38");
        config->AddValue(ReplicatorSettingsNames::MaxPrimaryReplicationQueueSize, L"43");
        config->AddValue(ReplicatorSettingsNames::PrimaryWaitForPedingQuorumsTimeoutMilliseconds, L"78");

        ComPointer<IFabricCodePackageActivationContext> context;
        expect(SUCCEEDED(config->QueryInterface(IID_IFabricCodePackageActivationContext, context.VoidInitializationAddress()))) << fatal;

        ComPointer<IFabricConfigurationPackage> package;
        expect(SUCCEEDED(config->QueryInterface(IID_IFabricConfigurationPackage, package.VoidInitializationAddress()))) << fatal;

        HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
        expect(SUCCEEDED(hr)) << fatal;

        FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
        expect(publicApiValue != nullptr) << fatal;

        FABRIC_REPLICATOR_SETTINGS_EX1* publicEx1ApiValue = (FABRIC_REPLICATOR_SETTINGS_EX1*)publicApiValue->Reserved;
        expect(publicEx1ApiValue != nullptr) << fatal;

        FABRIC_REPLICATOR_SETTINGS_EX2* publicEx2ApiValue = (FABRIC_REPLICATOR_SETTINGS_EX2*)publicEx1ApiValue->Reserved;
        expect(publicEx2ApiValue != nullptr) << fatal;

        FABRIC_REPLICATOR_SETTINGS_EX3* publicEx3ApiValue = (FABRIC_REPLICATOR_SETTINGS_EX3*)publicEx2ApiValue->Reserved;
        expect(publicEx3ApiValue != nullptr) << fatal;

        VERIFY_HAS_FLAG(publicApiValue, FABRIC_REPLICATOR_BATCH_ACKNOWLEDGEMENT_INTERVAL);
        VERIFY_HAS_FLAG(publicApiValue, FABRIC_REPLICATOR_REPLICATION_QUEUE_INITIAL_SIZE);
        VERIFY_HAS_FLAG(publicApiValue, FABRIC_REPLICATOR_COPY_QUEUE_INITIAL_SIZE);
        VERIFY_HAS_FLAG(publicApiValue, FABRIC_REPLICATOR_REPLICATION_QUEUE_MAX_SIZE);
        VERIFY_HAS_FLAG(publicApiValue, FABRIC_REPLICATOR_COPY_QUEUE_MAX_SIZE);
        VERIFY_HAS_FLAG(publicApiValue, FABRIC_REPLICATOR_REQUIRE_SERVICE_ACK);
        VERIFY_HAS_FLAG(publicApiValue, FABRIC_REPLICATOR_RETRY_INTERVAL);
        VERIFY_HAS_FLAG(publicApiValue, FABRIC_REPLICATOR_REPLICATION_QUEUE_MAX_MEMORY_SIZE);
        VERIFY_HAS_FLAG(publicApiValue, FABRIC_REPLICATOR_SECONDARY_CLEAR_ACKNOWLEDGED_OPERATIONS);
        VERIFY_HAS_FLAG(publicApiValue, FABRIC_REPLICATOR_REPLICATION_MESSAGE_MAX_SIZE);
        VERIFY_HAS_FLAG(publicApiValue, FABRIC_REPLICATOR_USE_STREAMFAULTS_AND_ENDOFSTREAM_OPERATIONACK);
        VERIFY_HAS_FLAG(publicApiValue, FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_INITIAL_SIZE);
        VERIFY_HAS_FLAG(publicApiValue, FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_MAX_SIZE);
        VERIFY_HAS_FLAG(publicApiValue, FABRIC_REPLICATOR_SECONDARY_REPLICATION_QUEUE_MAX_MEMORY_SIZE);
        VERIFY_HAS_FLAG(publicApiValue, FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_INITIAL_SIZE);
        VERIFY_HAS_FLAG(publicApiValue, FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_MAX_SIZE);
        VERIFY_HAS_FLAG(publicApiValue, FABRIC_REPLICATOR_PRIMARY_REPLICATION_QUEUE_MAX_MEMORY_SIZE);
        VERIFY_HAS_FLAG(publicApiValue, FABRIC_REPLICATOR_PRIMARY_WAIT_FOR_PENDING_QUORUMS_TIMEOUT);

        VERIFY_NOT_HAS_FLAG(publicApiValue, FABRIC_REPLICATOR_SECURITY);
        VERIFY_NOT_HAS_FLAG(publicApiValue, FABRIC_REPLICATOR_ADDRESS);

        expect(publicApiValue->SecurityCredentials == nullptr) << fatal;

        expect(20 == publicApiValue->BatchAcknowledgementIntervalMilliseconds) << fatal;
        expect(30 == publicApiValue->InitialCopyQueueSize) << fatal;
        expect(31 == publicApiValue->InitialReplicationQueueSize) << fatal;
        expect(60 == publicApiValue->MaxCopyQueueSize) << fatal;
        expect(61 == publicApiValue->MaxReplicationQueueSize) << fatal;
        expect(true == publicApiValue->RequireServiceAck) << fatal;
        expect(70 == publicApiValue->RetryIntervalMilliseconds) << fatal;
        expect(true == publicEx1ApiValue->SecondaryClearAcknowledgedOperations) << fatal;
        expect(1024 == publicEx1ApiValue->MaxReplicationQueueMemorySize) << fatal;
        expect(9999 == publicEx1ApiValue->MaxReplicationMessageSize) << fatal;
        expect(false == publicEx2ApiValue->UseStreamFaultsAndEndOfStreamOperationAck) << fatal;
        expect(1024 == publicEx3ApiValue->MaxSecondaryReplicationQueueMemorySize) << fatal;
        expect(33 == publicEx3ApiValue->InitialSecondaryReplicationQueueSize) << fatal;
        expect(63 == publicEx3ApiValue->MaxSecondaryReplicationQueueSize) << fatal;
        expect(124 == publicEx3ApiValue->MaxPrimaryReplicationQueueMemorySize) << fatal;
        expect(38 == publicEx3ApiValue->InitialPrimaryReplicationQueueSize) << fatal;
        expect(43 == publicEx3ApiValue->MaxPrimaryReplicationQueueSize) << fatal;
        expect(78 == publicEx3ApiValue->PrimaryWaitForPendingQuorumsTimeoutMilliseconds) << fatal;
    }

    void Cases::CreateWithInvalidSettings()
    {
        Common::Guid partitionId;

        ComPointer<DummyConfig> config = make_com<DummyConfig>(L"ReplicatorSettings");

        config->AddValue(ReplicatorSettingsNames::RetryIntervalMilliseconds, L"70");

        ComPointer<IFabricCodePackageActivationContext> context;
        expect(SUCCEEDED(config->QueryInterface(IID_IFabricCodePackageActivationContext, context.VoidInitializationAddress()))) << fatal;

        ComPointer<IFabricConfigurationPackage> package;
        expect(SUCCEEDED(config->QueryInterface(IID_IFabricConfigurationPackage, package.VoidInitializationAddress()))) << fatal;

        {
            config->AddValue(ReplicatorSettingsNames::BatchAcknowledgementIntervalMilliseconds, L"twenty");

            ReplicatorSettings settings(partitionId);
            HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
            expect(!(SUCCEEDED(hr))) << fatal;

            FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
            expect(publicApiValue == nullptr) << fatal;

            config->RemoveValue(ReplicatorSettingsNames::BatchAcknowledgementIntervalMilliseconds);
        }

        {
            config->AddValue(ReplicatorSettingsNames::InitialCopyQueueSize, L"thirty");

            ReplicatorSettings settings(partitionId);
            HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
            expect(!(SUCCEEDED(hr))) << fatal;

            FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
            expect(publicApiValue == nullptr) << fatal;

            config->RemoveValue(ReplicatorSettingsNames::InitialCopyQueueSize);
        }

        {
            config->AddValue(ReplicatorSettingsNames::InitialReplicationQueueSize, L"thirty+1");

            ReplicatorSettings settings(partitionId);
            HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
            expect(!(SUCCEEDED(hr))) << fatal;

            FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
            expect(publicApiValue == nullptr) << fatal;

            config->RemoveValue(ReplicatorSettingsNames::InitialReplicationQueueSize);
        }

        {
            config->AddValue(ReplicatorSettingsNames::MaxCopyQueueSize, L"sixty");

            ReplicatorSettings settings(partitionId);
            HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
            expect(!(SUCCEEDED(hr))) << fatal;

            FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
            expect(publicApiValue == nullptr) << fatal;

            config->RemoveValue(ReplicatorSettingsNames::InitialCopyQueueSize);
        }

        {
            config->AddValue(ReplicatorSettingsNames::MaxReplicationQueueSize, L"2*30+1");

            ReplicatorSettings settings(partitionId);
            HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
            expect(!(SUCCEEDED(hr))) << fatal;

            FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
            expect(publicApiValue == nullptr) << fatal;

            config->RemoveValue(ReplicatorSettingsNames::MaxReplicationQueueSize);
        }

        {
            config->AddValue(ReplicatorSettingsNames::RequireServiceAck, L"maybe");

            ReplicatorSettings settings(partitionId);
            HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
            expect(!(SUCCEEDED(hr))) << fatal;

            FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
            expect(publicApiValue == nullptr) << fatal;

            config->RemoveValue(ReplicatorSettingsNames::RequireServiceAck);
        }

        {
            config->AddValue(ReplicatorSettingsNames::RetryIntervalMilliseconds, L"seventy");

            ReplicatorSettings settings(partitionId);
            HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
            expect(!(SUCCEEDED(hr))) << fatal;

            FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
            expect(publicApiValue == nullptr) << fatal;

            config->RemoveValue(ReplicatorSettingsNames::RetryIntervalMilliseconds);
        }

        {
            config->AddValue(ReplicatorSettingsNames::MaxReplicationQueueMemorySize, L"ten");

            ReplicatorSettings settings(partitionId);
            HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
            expect(!(SUCCEEDED(hr))) << fatal;

            FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
            expect(publicApiValue == nullptr) << fatal;

            config->RemoveValue(ReplicatorSettingsNames::MaxReplicationQueueMemorySize);
        }

        {
            config->AddValue(ReplicatorSettingsNames::SecondaryClearAcknowledgedOperations, L"maybe");

            ReplicatorSettings settings(partitionId);
            HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
            expect(!(SUCCEEDED(hr))) << fatal;

            FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
            expect(publicApiValue == nullptr) << fatal;

            config->RemoveValue(ReplicatorSettingsNames::SecondaryClearAcknowledgedOperations);
        }

        {
            config->AddValue(ReplicatorSettingsNames::MaxReplicationMessageSize, L"ninehundred");

            ReplicatorSettings settings(partitionId);
            HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
            expect(!(SUCCEEDED(hr))) << fatal;

            FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
            expect(publicApiValue == nullptr) << fatal;

            config->RemoveValue(ReplicatorSettingsNames::MaxReplicationMessageSize);
        }

        {
            config->AddValue(ReplicatorSettingsNames::UseStreamFaultsAndEndOfStreamOperationAck, L"true");

            ReplicatorSettings settings(partitionId);
            HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
            expect(!(SUCCEEDED(hr))) << fatal;

            FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
            expect(publicApiValue == nullptr) << fatal;

            config->RemoveValue(ReplicatorSettingsNames::UseStreamFaultsAndEndOfStreamOperationAck);
        }

        {
            config->AddValue(ReplicatorSettingsNames::UseStreamFaultsAndEndOfStreamOperationAck, L"hello");

            ReplicatorSettings settings(partitionId);
            HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
            expect(!(SUCCEEDED(hr))) << fatal;

            FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
            expect(publicApiValue == nullptr) << fatal;

            config->RemoveValue(ReplicatorSettingsNames::UseStreamFaultsAndEndOfStreamOperationAck);
        }

        {
            config->AddValue(ReplicatorSettingsNames::MaxSecondaryReplicationQueueMemorySize, L"hello");

            ReplicatorSettings settings(partitionId);
            HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
            expect(!(SUCCEEDED(hr))) << fatal;

            FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
            expect(publicApiValue == nullptr) << fatal;

            config->RemoveValue(ReplicatorSettingsNames::MaxSecondaryReplicationQueueMemorySize);
        }

        {
            config->AddValue(ReplicatorSettingsNames::MaxSecondaryReplicationQueueSize, L"hello");

            ReplicatorSettings settings(partitionId);
            HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
            expect(!(SUCCEEDED(hr))) << fatal;

            FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
            expect(publicApiValue == nullptr) << fatal;

            config->RemoveValue(ReplicatorSettingsNames::MaxSecondaryReplicationQueueSize);
        }

        {
            config->AddValue(ReplicatorSettingsNames::InitialSecondaryReplicationQueueSize, L"hello");

            ReplicatorSettings settings(partitionId);
            HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
            expect(!(SUCCEEDED(hr))) << fatal;

            FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
            expect(publicApiValue == nullptr) << fatal;

            config->RemoveValue(ReplicatorSettingsNames::InitialSecondaryReplicationQueueSize);
        }

        {
            config->AddValue(ReplicatorSettingsNames::MaxPrimaryReplicationQueueMemorySize, L"hello");

            ReplicatorSettings settings(partitionId);
            HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
            expect(!(SUCCEEDED(hr))) << fatal;

            FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
            expect(publicApiValue == nullptr) << fatal;

            config->RemoveValue(ReplicatorSettingsNames::MaxPrimaryReplicationQueueMemorySize);
        }

        {
            config->AddValue(ReplicatorSettingsNames::MaxPrimaryReplicationQueueSize, L"hello");

            ReplicatorSettings settings(partitionId);
            HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
            expect(!(SUCCEEDED(hr))) << fatal;

            FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
            expect(publicApiValue == nullptr) << fatal;

            config->RemoveValue(ReplicatorSettingsNames::MaxPrimaryReplicationQueueSize);
        }

        {
            config->AddValue(ReplicatorSettingsNames::InitialPrimaryReplicationQueueSize, L"hello");

            ReplicatorSettings settings(partitionId);
            HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
            expect(!(SUCCEEDED(hr))) << fatal;

            FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
            expect(publicApiValue == nullptr) << fatal;

            config->RemoveValue(ReplicatorSettingsNames::InitialPrimaryReplicationQueueSize);
        }
        
        {
            config->AddValue(ReplicatorSettingsNames::PrimaryWaitForPedingQuorumsTimeoutMilliseconds, L"hello");

            ReplicatorSettings settings(partitionId);
            HRESULT hr = settings.ReadFromConfigurationPackage(package.GetRawPointer(), context.GetRawPointer());
            expect(!(SUCCEEDED(hr))) << fatal;

            FABRIC_REPLICATOR_SETTINGS* publicApiValue = settings.GetRawPointer();
            expect(publicApiValue == nullptr) << fatal;

            config->RemoveValue(ReplicatorSettingsNames::PrimaryWaitForPedingQuorumsTimeoutMilliseconds);
        }
    }

    static const boost::ut::suite<"ReplicatorSettingsTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "ReplicatorSettingsTestSuite/CreateFromEmptyConfigurationPackage"_test = [] { Cases().CreateFromEmptyConfigurationPackage(); };
        "ReplicatorSettingsTestSuite/CreateFromEmptyConfigurationPackageWithMissingSection"_test = [] { Cases().CreateFromEmptyConfigurationPackageWithMissingSection(); };
#ifdef SF_SERVICE_GROUP_TEST_NODE_CONTEXT
        "ReplicatorSettingsTestSuite/CreateWithInternalTcpEndpoint"_test = [] { Cases().CreateWithInternalTcpEndpoint(); };
#endif
        "ReplicatorSettingsTestSuite/CreateWithEndpointNoMatch"_test = [] { Cases().CreateWithEndpointNoMatch(); };
        "ReplicatorSettingsTestSuite/CreateWithInvalidEndpointSettings"_test = [] { Cases().CreateWithInvalidEndpointSettings(); };
        "ReplicatorSettingsTestSuite/CreateWithSecuritySettings"_test = [] { Cases().CreateWithSecuritySettings(); };
        "ReplicatorSettingsTestSuite/CreateWithSecuritySettingsWithIssuerStores"_test = [] { Cases().CreateWithSecuritySettingsWithIssuerStores(); };
        "ReplicatorSettingsTestSuite/CreateWithInvalidSecuritySettings"_test = [] { Cases().CreateWithInvalidSecuritySettings(); };
        "ReplicatorSettingsTestSuite/CreateWithSettings"_test = [] { Cases().CreateWithSettings(); };
        "ReplicatorSettingsTestSuite/OnlyEx3Settings"_test = []
        {
            auto config = make_com<DummyConfig>(L"ReplicatorSettings");
            config->AddValue(ReplicatorSettingsNames::InitialPrimaryReplicationQueueSize, L"38");
            ReplicatorSettings settings(Guid::NewGuid());
            expect(SUCCEEDED(settings.ReadFromConfigurationPackage(config.GetRawPointer(), config.GetRawPointer()))) << fatal;
            auto result = settings.GetRawPointer();
            expect(result != nullptr && result->Reserved != nullptr) << fatal;
            auto ex1 = static_cast<FABRIC_REPLICATOR_SETTINGS_EX1 *>(result->Reserved);
            expect(ex1->MaxReplicationMessageSize == 0u && ex1->Reserved != nullptr) << fatal;
            auto ex2 = static_cast<FABRIC_REPLICATOR_SETTINGS_EX2 *>(ex1->Reserved);
            expect(!ex2->UseStreamFaultsAndEndOfStreamOperationAck && ex2->Reserved != nullptr) << fatal;
            auto ex3 = static_cast<FABRIC_REPLICATOR_SETTINGS_EX3 *>(ex2->Reserved);
            expect(ex3->InitialPrimaryReplicationQueueSize == 38u);
            expect(ex3->Reserved == nullptr);
        };
        "ReplicatorSettingsTestSuite/UnsignedIntervalBounds"_test = []
        {
            for (auto text : {L"-1", L"4294967296"})
            {
                auto config = make_com<DummyConfig>(L"ReplicatorSettings");
                config->AddValue(ReplicatorSettingsNames::RetryIntervalMilliseconds, text);
                ReplicatorSettings settings(Guid::NewGuid());
                expect(FAILED(settings.ReadFromConfigurationPackage(config.GetRawPointer(), config.GetRawPointer())));
                expect(settings.GetRawPointer() == nullptr);
            }

            auto config = make_com<DummyConfig>(L"ReplicatorSettings");
            config->AddValue(ReplicatorSettingsNames::RetryIntervalMilliseconds, L"4294967295");
            ReplicatorSettings settings(Guid::NewGuid());
            expect(SUCCEEDED(settings.ReadFromConfigurationPackage(config.GetRawPointer(), config.GetRawPointer()))) << fatal;
            auto result = settings.GetRawPointer();
            expect(result != nullptr) << fatal;
            expect(result->RetryIntervalMilliseconds == UINT32_MAX);
        };
        "ReplicatorSettingsTestSuite/CreateWithInvalidSettings"_test = [] { Cases().CreateWithInvalidSettings(); };
    };
    }
}
