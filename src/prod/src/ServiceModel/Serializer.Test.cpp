// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/DateTimeInterop.h"
#include "Common/FabricSerializer.h"
#include "ServiceModel/ManifestTypes.h"
#include "ServiceModel/Parser.h"
#include "ServiceModel/Serializer.h"
#include "ServiceModel/HealthFilterTypes.h"
#include "ServiceModel/HealthReportTypes.h"
#include "ServiceModel/EntityHealthTypes.h"
#include "ServiceModel/QueryResultTypes.h"
#include "ServiceModel/ReplicatorQueueStatus.h"
#include "ServiceModel/QueryArgumentMap.h"
#include "ServiceModel/ClusterHealthQueryDescription.h"
#include "ServiceModel/NodeHealthQueryDescription.h"
#include "ServiceModel/QueryPagingDescription.h"
#include "ServiceModel/Query/QueryResourceProperties.h"
#include "ServiceModel/hosting2/ContainerEventDescription.h"
#include "ServiceModel/management/FaultAnalysisService/FaultAnalysisTypes.h"
#include "ServiceModel/management/FaultAnalysisService/Chaos/ChaosTypes.h"
#include "ServiceModel/management/FileStoreService/StoreFileVersion.h"
#include "ServiceModel/management/FileStoreService/StoreFileInfo.h"
#include "ServiceModel/management/FileStoreService/StoreFolderInfo.h"
#include "ServiceModel/management/HealthManager/SequenceStreamInformation.h"
#include "ServiceModel/management/ResourceMonitor/ResourceMeasurement.h"
#include "ServiceModel/management/ResourceMonitor/ResourceMeasurementResponse.h"
#include "ServiceModel/reliability/failover/NodeUpgradePhase.h"
#include "ServiceModel/reliability/failover/UpgradeSafetyCheckKind.h"
#include "ServiceModel/reliability/failover/UpgradeSafetyCheck.h"
#include "ServiceModel/reliability/failover/UpgradeProgress.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;


//Roundtrip Tests for serialization and parsing of service model classes

namespace ServiceModelTests
{
    using namespace Common;
    using namespace ServiceModel;

    StringLiteral const TestSource("ServiceModelSerializerTest");

    class ServiceModelSerializerTest
    {
    protected:
        void generateBaseServiceManifest(ServiceManifestDescription & manifest);
        void validateBaseServiceManifest(ServiceManifestDescription & manifest);

        void generateAllServiceType(ServiceManifestDescription & manifest);
        void generateBaseStatefulServiceType(ServiceTypeDescription & service);
        void generateFullStatelessServiceType(ServiceTypeDescription & service);
        void generateFullStatefulServiceGroupType(ServiceGroupTypeDescription & service);
        void generateBaseStatelessServiceGroupType(ServiceGroupTypeDescription & service);
        
        void generateManyCodeConfigData(ServiceManifestDescription & manifest);
        void validateManyCodeConfigData(ServiceManifestDescription & manifest);

        void validateAllServiceType(ServiceManifestDescription & manifest);
        void validateBaseStatefulServiceType(ServiceTypeDescription & service);
        void validateFullStatelessServiceType(ServiceTypeDescription & service);
        void validateFullStatefulServiceGroupType(ServiceGroupTypeDescription & service);
        void validateBaseStatelessServiceGroupType(ServiceGroupTypeDescription & service);

        void generateServiceDiagnostics(ServiceManifestDescription & manifest);
        void generateServiceResources(ServiceManifestDescription & manifest);

        void validateServiceDiagnostics(ServiceManifestDescription & manifest);
        void validateServiceResources(ServiceManifestDescription & manifest);
        
        void generateBaseApplicationManifest(ApplicationManifestDescription & manifest);
        void validateBaseApplicationManifest(ApplicationManifestDescription & manifest);

        void generateApplicationServices(ApplicationManifestDescription & manifest);
        void validateApplicationServices(ApplicationManifestDescription & manifest);

        void generateStatelessApplicationService(ApplicationServiceTemplateDescription & service);
        void generateStatefulGroupApplicationService(ApplicationServiceTemplateDescription & service);

        void validateStatelessApplicationService(ApplicationServiceTemplateDescription & service);
        void validateStatefulGroupApplicationService(ApplicationServiceTemplateDescription & service);

        void generateParametersApplication(ApplicationManifestDescription & manifest);
        void validateParametersApplication(ApplicationManifestDescription & manifest);

        void generatePoliciesApplication(ApplicationManifestDescription & manifest);
        void validatePoliciesApplication(ApplicationManifestDescription & manifest);

        void generateDiagnosticsApplication(ApplicationManifestDescription & manifest);
        void validateDiagnosticsApplication(ApplicationManifestDescription & manifest);

        void generateCertificatesApplication(ApplicationManifestDescription & manifest);
        void validateCertificatesApplication(ApplicationManifestDescription & manifest);

        void generatePrincipalsApplication(ApplicationManifestDescription & manifest);
        void validatePrincipalsApplication(ApplicationManifestDescription & manifest);

        void generateBaseServicePackage(ServicePackageDescription & package);
        void validateBaseServicePackage(ServicePackageDescription & package);

        void generateConfigDataServicePackage(ServicePackageDescription & package);
        void validateConfigDataServicePackage(ServicePackageDescription & package);

        void generateApplicationPackage(ApplicationPackageDescription & package);
        void validateApplicationPackage(ApplicationPackageDescription & package);

        void generateApplicationInstance(ApplicationInstanceDescription & instance);
        void validateApplicationInstance(ApplicationInstanceDescription & instance);
    };
    
    void ServiceModelSerializerTest::generateBaseServiceManifest(ServiceManifestDescription & manifest)
    {
        manifest.clear();
        manifest.Name = L"ServiceManifestDescription";
        manifest.Version = L"ServiceManifestVersion1";


        //Generate a ServiceTypeDescription
        ServiceTypeDescription serviceType;
        generateBaseStatefulServiceType(serviceType);
        //add service type to manifest
        manifest.ServiceTypeNames.push_back(serviceType);

        //Make ExeHost for code package
        ExeEntryPointDescription SetupEntryPoint;
        SetupEntryPoint.Program = L"ExeProgram1";
        SetupEntryPoint.Arguments = L"Args1";
        SetupEntryPoint.WorkingFolder = ExeHostWorkingFolder::Enum::CodeBase;
        SetupEntryPoint.ConsoleRedirectionEnabled = true;
        SetupEntryPoint.ConsoleRedirectionFileRetentionCount = 4;
        SetupEntryPoint.ConsoleRedirectionFileMaxSizeInKb = 44;
        SetupEntryPoint.PeriodicIntervalInSeconds = 15;

        CodePackageDescription cpd;
        cpd.Name = L"cpdName";
        cpd.EntryPoint.EntryPointType = EntryPointType::Enum::Exe;
        cpd.EntryPoint.ExeEntryPoint = SetupEntryPoint;

        //add code package to manifest
        manifest.CodePackages.push_back(cpd);
    }

    void ServiceModelSerializerTest::validateBaseServiceManifest(ServiceManifestDescription & manifest){
        expect(manifest.Name == L"ServiceManifestDescription") << fatal;
        expect(manifest.Version == L"ServiceManifestVersion1") << fatal;

        ServiceTypeDescription serviceType = manifest.ServiceTypeNames[0];
        validateBaseStatefulServiceType(serviceType);

        CodePackageDescription cpd = manifest.CodePackages[0];
        expect(cpd.Name == L"cpdName") << fatal;
        //Make ExeHost for code package
        ExeEntryPointDescription SetupEntryPoint = cpd.EntryPoint.ExeEntryPoint;
        expect(SetupEntryPoint.Program == L"ExeProgram1") << fatal;
        expect(SetupEntryPoint.Arguments == L"Args1") << fatal;
        expect(SetupEntryPoint.WorkingFolder == ExeHostWorkingFolder::Enum::CodeBase) << fatal;
        expect(SetupEntryPoint.ConsoleRedirectionEnabled == true) << fatal;
        expect(SetupEntryPoint.ConsoleRedirectionFileRetentionCount == 4) << fatal;
        expect(SetupEntryPoint.ConsoleRedirectionFileMaxSizeInKb == 44) << fatal;
        expect(SetupEntryPoint.PeriodicIntervalInSeconds == 15) << fatal;


        expect(cpd.EntryPoint.EntryPointType == EntryPointType::Enum::Exe) << fatal;
    }

    void ServiceModelSerializerTest::generateAllServiceType(ServiceManifestDescription & manifestDescription)
    {
        generateBaseServiceManifest(manifestDescription);
        ServiceTypeDescription fullStateless;
        generateFullStatelessServiceType(fullStateless);
        ServiceGroupTypeDescription fullGroupStateful;
        generateFullStatefulServiceGroupType(fullGroupStateful);
        ServiceGroupTypeDescription baseGroupStateless;
        generateBaseStatelessServiceGroupType(baseGroupStateless);
        
        manifestDescription.ServiceTypeNames.push_back(fullStateless);
        manifestDescription.ServiceGroupTypes.push_back(fullGroupStateful);
        manifestDescription.ServiceGroupTypes.push_back(baseGroupStateless);
    }

    void ServiceModelSerializerTest::generateBaseStatefulServiceType(ServiceTypeDescription & serviceType)
    {
        serviceType.clear();
        serviceType.ServiceTypeName = L"ServiceTypeName";
        serviceType.HasPersistedState = true;
        serviceType.IsStateful = true;
        serviceType.PlacementConstraints = L"PlacementConstraints";
    }
    void ServiceModelSerializerTest::validateBaseStatefulServiceType(ServiceTypeDescription & serviceType)
    {
        expect(serviceType.ServiceTypeName == L"ServiceTypeName") << fatal;
        expect(serviceType.HasPersistedState) << fatal;
        expect(serviceType.IsStateful) << fatal;
        expect(serviceType.PlacementConstraints == L"PlacementConstraints") << fatal;
    }
    void ServiceModelSerializerTest::generateFullStatelessServiceType(ServiceTypeDescription & serviceType)
    {
        //Create stateless ServiceType
        serviceType.clear();
        serviceType.IsStateful = false;
        serviceType.ServiceTypeName = L"StatelessType";
        serviceType.UseImplicitHost = false;
        serviceType.PlacementConstraints = L"PlacementConstraint";

        ServiceLoadMetricDescription firstLoadMetric;
        firstLoadMetric.Name = L"FirstLoadMetric";
        firstLoadMetric.PrimaryDefaultLoad = 11;
        firstLoadMetric.SecondaryDefaultLoad = 111;
        firstLoadMetric.Weight = WeightType::High;

        ServiceLoadMetricDescription secondLoadMetric;
        secondLoadMetric.Name = L"SecondLoadMetric";
        secondLoadMetric.PrimaryDefaultLoad = 22;
        secondLoadMetric.SecondaryDefaultLoad = 222;
        secondLoadMetric.Weight = WeightType::Low;

        serviceType.LoadMetrics.push_back(firstLoadMetric);
        serviceType.LoadMetrics.push_back(secondLoadMetric);

        ServicePlacementPolicyDescription firstPolicyDescription;
        firstPolicyDescription.domainName_ = L"FirstPolicyType";
        firstPolicyDescription.type_ = FABRIC_PLACEMENT_POLICY_TYPE::FABRIC_PLACEMENT_POLICY_REQUIRED_DOMAIN;

        ServicePlacementPolicyDescription secondPolicyDescription;
        secondPolicyDescription.domainName_ = L"SecondPolicyType";
        secondPolicyDescription.type_ = FABRIC_PLACEMENT_POLICY_TYPE::FABRIC_PLACEMENT_POLICY_PREFERRED_PRIMARY_DOMAIN;

        serviceType.ServicePlacementPolicies.push_back(firstPolicyDescription);
        serviceType.ServicePlacementPolicies.push_back(secondPolicyDescription);
    }
    void ServiceModelSerializerTest::validateFullStatelessServiceType(ServiceTypeDescription & serviceType)
    {
        expect(!(serviceType.IsStateful)) << fatal;
        expect(serviceType.ServiceTypeName == L"StatelessType") << fatal;
        expect(!(serviceType.UseImplicitHost)) << fatal;
        expect(serviceType.PlacementConstraints == L"PlacementConstraint") << fatal;

        expect(2 == serviceType.LoadMetrics.size()) << fatal;
        ServiceLoadMetricDescription firstLoadMetric = serviceType.LoadMetrics[0];
        expect(firstLoadMetric.Name == L"FirstLoadMetric") << fatal;
        expect(firstLoadMetric.PrimaryDefaultLoad == 11) << fatal;
        expect(firstLoadMetric.SecondaryDefaultLoad == 111) << fatal;
        expect(firstLoadMetric.Weight == WeightType::High) << fatal;

        ServiceLoadMetricDescription secondLoadMetric= serviceType.LoadMetrics[1];
        expect(secondLoadMetric.Name == L"SecondLoadMetric") << fatal;
        expect(secondLoadMetric.PrimaryDefaultLoad == 22) << fatal;
        expect(secondLoadMetric.SecondaryDefaultLoad == 222) << fatal;
        expect(secondLoadMetric.Weight == WeightType::Low) << fatal;

    
        expect(2 == serviceType.ServicePlacementPolicies.size()) << fatal;
        ServicePlacementPolicyDescription firstPolicyDescription = serviceType.ServicePlacementPolicies[0];
        expect(firstPolicyDescription.domainName_ == L"FirstPolicyType") << fatal;
        expect(firstPolicyDescription.type_ == FABRIC_PLACEMENT_POLICY_TYPE::FABRIC_PLACEMENT_POLICY_REQUIRED_DOMAIN) << fatal;

        ServicePlacementPolicyDescription secondPolicyDescription = serviceType.ServicePlacementPolicies[1];
        expect(secondPolicyDescription.domainName_ == L"SecondPolicyType") << fatal;
        expect(secondPolicyDescription.type_ == FABRIC_PLACEMENT_POLICY_TYPE::FABRIC_PLACEMENT_POLICY_PREFERRED_PRIMARY_DOMAIN) << fatal;

    }
    void ServiceModelSerializerTest::generateFullStatefulServiceGroupType(ServiceGroupTypeDescription & service)
    {
        service.clear();
        service.Description.ServiceTypeName = L"FullStatefulServiceGroupType";
        service.Description.IsStateful = true;
        service.UseImplicitFactory = true;
        service.Description.HasPersistedState = true;

        service.Description.PlacementConstraints = L"ServiceGroupTypePlacementConstraint";
        
        ServiceLoadMetricDescription loadMetric;
        loadMetric.Name = L"LoadMetric";
        loadMetric.PrimaryDefaultLoad = 44;
        loadMetric.SecondaryDefaultLoad = 404;
        loadMetric.Weight = WeightType::High;


        service.Description.LoadMetrics.push_back(loadMetric);
        
        
        DescriptionExtension firstExtension;
        firstExtension.Name = L"Name1";

        DescriptionExtension secondExtension;
        secondExtension.Name = L"Name2";

        service.Description.Extensions.push_back(firstExtension);
        service.Description.Extensions.push_back(secondExtension);

        
        ServiceGroupTypeMemberDescription firstGroupType;
        firstGroupType.ServiceTypeName = L"ServiceGroupTypeName";
        
        ServiceGroupTypeMemberDescription secondGroupType;
        secondGroupType.ServiceTypeName = L"2ServiceGroupTypeName";

        ServiceLoadMetricDescription memberLoadMetric;
        memberLoadMetric.Name = L"LoadMetricMember";

        ServiceLoadMetricDescription memberLoadMetric2;
        memberLoadMetric2.Name = L"LoadMetricMember2";

        secondGroupType.LoadMetrics.push_back(memberLoadMetric);
        secondGroupType.LoadMetrics.push_back(memberLoadMetric2);


        service.Members.push_back(firstGroupType);
        service.Members.push_back(secondGroupType);
    }

    void ServiceModelSerializerTest::validateFullStatefulServiceGroupType(ServiceGroupTypeDescription & service)
    {
        expect(service.Description.ServiceTypeName == L"FullStatefulServiceGroupType") << fatal;
        expect(service.Description.IsStateful) << fatal;
        expect(service.UseImplicitFactory) << fatal;
        expect(service.Description.HasPersistedState) << fatal;

        expect(service.Description.PlacementConstraints == L"ServiceGroupTypePlacementConstraint") << fatal;

        ServiceLoadMetricDescription loadMetric = service.Description.LoadMetrics[0];
        expect(loadMetric.Name == L"LoadMetric") << fatal;
        expect(loadMetric.PrimaryDefaultLoad == 44) << fatal;
        expect(loadMetric.SecondaryDefaultLoad == 404) << fatal;
        expect(loadMetric.Weight == WeightType::High) << fatal;

        expect(2 == service.Description.Extensions.size()) << fatal;
        DescriptionExtension firstExtension = service.Description.Extensions[0];
        expect(firstExtension.Name == L"Name1") << fatal;
        DescriptionExtension secondExtension = service.Description.Extensions[1];
        expect(secondExtension.Name == L"Name2") << fatal;

        expect(2 == service.Members.size()) << fatal;
        ServiceGroupTypeMemberDescription firstGroupType = service.Members[0];
        expect(firstGroupType.ServiceTypeName == L"ServiceGroupTypeName") << fatal;
        ServiceGroupTypeMemberDescription secondGroupType = service.Members[1];
        expect(secondGroupType.ServiceTypeName == L"2ServiceGroupTypeName") << fatal;

        expect(2 == secondGroupType.LoadMetrics.size()) << fatal;
        ServiceLoadMetricDescription memberLoadMetric = secondGroupType.LoadMetrics[0];
        expect(memberLoadMetric.Name == L"LoadMetricMember") << fatal;
        ServiceLoadMetricDescription memberLoadMetric2 = secondGroupType.LoadMetrics[1];
        expect(memberLoadMetric2.Name == L"LoadMetricMember2") << fatal;
    }

    void ServiceModelSerializerTest::generateBaseStatelessServiceGroupType(ServiceGroupTypeDescription & statelessGroupType)
    {
        statelessGroupType.clear();
        statelessGroupType.UseImplicitFactory = true;
        statelessGroupType.Description.ServiceTypeName = L"FullStatefulServiceGroupType";
    }

    void ServiceModelSerializerTest::validateBaseStatelessServiceGroupType(ServiceGroupTypeDescription & service)
    {
        expect(service.UseImplicitFactory) << fatal;
        expect(service.Description.ServiceTypeName == L"FullStatefulServiceGroupType") << fatal;
    }

    void ServiceModelSerializerTest::validateAllServiceType(ServiceManifestDescription & manifest)
    {
        expect(manifest.ServiceGroupTypes.size() == 2) << fatal;
        expect(manifest.ServiceTypeNames.size() == 2) << fatal;
        this->validateBaseServiceManifest(manifest);
        this->validateFullStatelessServiceType(manifest.ServiceTypeNames[1]);
        this->validateFullStatefulServiceGroupType(manifest.ServiceGroupTypes[0]);
        this->validateBaseStatelessServiceGroupType(manifest.ServiceGroupTypes[1]);
    }

    void ServiceModelSerializerTest::generateManyCodeConfigData(ServiceManifestDescription & manifest)
    {
        generateBaseServiceManifest(manifest);

        CodePackageDescription code;
        code.HasSetupEntryPoint = true;
        
        code.Name = L"CodePackage2";
        code.Version = L"DllEntryCodePackage";
        code.IsShared = false;

        code.SetupEntryPoint.Program = L"SetupExeProgram";
        code.SetupEntryPoint.Arguments = L"Setup exe arguments";
        code.SetupEntryPoint.WorkingFolder = ExeHostWorkingFolder::CodeBase;
        code.SetupEntryPoint.ConsoleRedirectionEnabled = true;
        code.SetupEntryPoint.ConsoleRedirectionFileMaxSizeInKb = 44;
        code.SetupEntryPoint.ConsoleRedirectionFileRetentionCount = 4;

        DllHostEntryPointDescription dllHost;
        code.EntryPoint.EntryPointType = EntryPointType::DllHost;

        dllHost.IsolationPolicyType = CodePackageIsolationPolicyType::DedicatedDomain;

        DllHostHostedUnmanagedDllDescription Unmanaged;
        Unmanaged.DllName = L"UnmanagedDLLName";
        DllHostHostedManagedDllDescription Managed;
        Managed.AssemblyName = L"ManagedDllName";

        DllHostHostedDllDescription unmanagedDescription;
        unmanagedDescription.Unmanaged = Unmanaged;
        unmanagedDescription.Kind = DllHostHostedDllKind::Unmanaged;
        DllHostHostedDllDescription managedDescription;
        managedDescription.Managed = Managed;
        managedDescription.Kind = DllHostHostedDllKind::Managed;

        dllHost.HostedDlls.push_back(unmanagedDescription);
        dllHost.HostedDlls.push_back(managedDescription);

        code.EntryPoint.DllHostEntryPoint = dllHost;

        ConfigPackageDescription config1;
        config1.Name = L"ConfigName1";
        config1.Version = L"ConfigVersion1";

        ConfigPackageDescription config2;
        config2.Name = L"ConfigName2";
        config2.Version = L"ConfigVersion2";

        manifest.ConfigPackages.push_back(config1);
        manifest.ConfigPackages.push_back(config2);

        manifest.CodePackages.push_back(code);

        DataPackageDescription data1;
        data1.Name = L"DataName1";
        data1.Version = L"DataVersion1";

        DataPackageDescription data2;
        data2.Name = L"DataName2";
        data2.Version = L"DataVersion2";

        manifest.DataPackages.push_back(data1);
        manifest.DataPackages.push_back(data2);
    }

    void ServiceModelSerializerTest::validateManyCodeConfigData(ServiceManifestDescription & manifest)
    {
        validateBaseServiceManifest(manifest);

        expect(manifest.CodePackages.size() > 1) << fatal;
        CodePackageDescription code = manifest.CodePackages[1];
        expect(code.Name == L"CodePackage2") << fatal;
        expect(code.Version == L"DllEntryCodePackage") << fatal;
        expect(code.IsShared == false) << fatal;

        expect(code.SetupEntryPoint.Program == L"SetupExeProgram") << fatal;
        expect(code.SetupEntryPoint.Arguments == L"Setup exe arguments") << fatal;
        expect(code.SetupEntryPoint.WorkingFolder == ExeHostWorkingFolder::CodeBase) << fatal;
        expect(code.SetupEntryPoint.ConsoleRedirectionEnabled == true) << fatal;
        expect(code.SetupEntryPoint.ConsoleRedirectionFileMaxSizeInKb == 44) << fatal;
        expect(code.SetupEntryPoint.ConsoleRedirectionFileRetentionCount == 4) << fatal;

        DllHostEntryPointDescription dllHost = code.EntryPoint.DllHostEntryPoint;
        expect(code.EntryPoint.EntryPointType == EntryPointType::DllHost) << fatal;
        expect(dllHost.IsolationPolicyType == CodePackageIsolationPolicyType::DedicatedDomain) << fatal;

        expect(dllHost.HostedDlls.size() > 1) << fatal;
        DllHostHostedDllDescription unmanagedDescription = dllHost.HostedDlls[0];
        expect(unmanagedDescription.Kind == DllHostHostedDllKind::Unmanaged) << fatal;
        DllHostHostedDllDescription managedDescription = dllHost.HostedDlls[1];
        expect(managedDescription.Kind == DllHostHostedDllKind::Managed) << fatal;

        DllHostHostedUnmanagedDllDescription Unmanaged = unmanagedDescription.Unmanaged;
        expect(Unmanaged.DllName == L"UnmanagedDLLName") << fatal;
        DllHostHostedManagedDllDescription Managed = managedDescription.Managed;
        expect(Managed.AssemblyName == L"ManagedDllName") << fatal;

        expect(manifest.ConfigPackages.size() == 2) << fatal;
        ConfigPackageDescription config1 = manifest.ConfigPackages[0];
        expect(config1.Name == L"ConfigName1") << fatal;
        expect(config1.Version == L"ConfigVersion1") << fatal;

        ConfigPackageDescription config2 = manifest.ConfigPackages[1];
        expect(config2.Name == L"ConfigName2") << fatal;
        expect(config2.Version == L"ConfigVersion2") << fatal;

        expect(manifest.DataPackages.size() == 2) << fatal;

        DataPackageDescription data1 = manifest.DataPackages[0];
        expect(data1.Name == L"DataName1") << fatal;
        expect(data1.Version == L"DataVersion1") << fatal;

        DataPackageDescription data2 = manifest.DataPackages[1];
        expect(data2.Name == L"DataName2") << fatal;
        expect(data2.Version == L"DataVersion2") << fatal;
    }

    void ServiceModelSerializerTest::generateServiceDiagnostics(ServiceManifestDescription & manifest)
    {
        generateBaseServiceManifest(manifest);
        manifest.Diagnostics.EtwDescription.ProviderGuids.push_back(L"FirstGuid");
        manifest.Diagnostics.EtwDescription.ProviderGuids.push_back(L"SecondGuid");

        DataPackageDescription data1, data2;
        data1.Name = L"FirstDiagnosticDataName";
        data2.Name = L"SecondDiagnosticDataName";
        data1.Version = L"Version1";
        data2.Version = L"Version2";

        manifest.Diagnostics.EtwDescription.ManifestDataPackages.push_back(data1);
        manifest.Diagnostics.EtwDescription.ManifestDataPackages.push_back(data2);
    }
    
    
    void ServiceModelSerializerTest::validateServiceDiagnostics(ServiceManifestDescription & manifest)
    {
        validateBaseServiceManifest(manifest);
        expect(manifest.Diagnostics.EtwDescription.ProviderGuids.size() == 2) << fatal;
        expect(manifest.Diagnostics.EtwDescription.ProviderGuids[0] == (L"FirstGuid")) << fatal;
        expect(manifest.Diagnostics.EtwDescription.ProviderGuids[1] == (L"SecondGuid")) << fatal;

        expect(manifest.Diagnostics.EtwDescription.ManifestDataPackages.size() == 2) << fatal;
        DataPackageDescription data1 = manifest.Diagnostics.EtwDescription.ManifestDataPackages[0];
        DataPackageDescription data2 = manifest.Diagnostics.EtwDescription.ManifestDataPackages[1];
        expect(data1.Name == L"FirstDiagnosticDataName") << fatal;
        expect(data2.Name == L"SecondDiagnosticDataName") << fatal;
        expect(data1.Version == L"Version1") << fatal;
        expect(data2.Version == L"Version2") << fatal;
    }
    
    void ServiceModelSerializerTest::generateServiceResources(ServiceManifestDescription & manifest)
    {
        generateBaseServiceManifest(manifest);
        EndpointDescription end1, end2, end3;
        end1.Name = L"EndPointName1";
        end2.Name = L"EndPointName2";
        end3.Name = L"EndPointName3";
        end1.Protocol = ProtocolType::Https;
        end2.Protocol = ProtocolType::Tcp;
        end3.Protocol = ProtocolType::Udp;
        end1.Type = EndpointType::Input;
        end2.Type = EndpointType::Internal;
    end1.CodePackageRef = L"CodePackageRef1";
    end2.CodePackageRef = L"";
        end1.CertificateRef = L"CertificateRef1";
        end2.CertificateRef = L"CertificateRef2";
        end3.CertificateRef = L"CertificateRef3";
        end1.Port = 4444;
        end2.Port = 9001;
        end1.ExplicitPortSpecified = true;
        end2.ExplicitPortSpecified = true;
        end3.ExplicitPortSpecified = false;
        manifest.Resources.Endpoints.push_back(end1);
        manifest.Resources.Endpoints.push_back(end2);
        manifest.Resources.Endpoints.push_back(end3);
    }


    void ServiceModelSerializerTest::validateServiceResources(ServiceManifestDescription & manifest)
    {
        validateBaseServiceManifest(manifest);
        EndpointDescription end1, end2, end3;
        expect(manifest.Resources.Endpoints.size() == 3) << fatal;
        end1 = manifest.Resources.Endpoints[0];
        end2 = manifest.Resources.Endpoints[1];
        end3 = manifest.Resources.Endpoints[2];
        expect(end1.Name == L"EndPointName1") << fatal;
        expect(end2.Name == L"EndPointName2") << fatal;
        expect(end3.Name == L"EndPointName3") << fatal;
        expect(end1.Protocol == ProtocolType::Https) << fatal;
        expect(end2.Protocol == ProtocolType::Tcp) << fatal;
        expect(end3.Protocol == ProtocolType::Udp) << fatal;
        expect(end1.Type == EndpointType::Input) << fatal;
        expect(end2.Type == EndpointType::Internal) << fatal;
    expect(end1.CodePackageRef == L"CodePackageRef1") << fatal;
    expect(end2.CodePackageRef == L"") << fatal;
        expect(end1.CertificateRef == L"CertificateRef1") << fatal;
        expect(end2.CertificateRef == L"CertificateRef2") << fatal;
        expect(end3.CertificateRef == L"CertificateRef3") << fatal;
        expect(end1.Port == 4444) << fatal;
        expect(end2.Port == 9001) << fatal;
    }

    void ServiceModelSerializerTest::generateBaseApplicationManifest(ApplicationManifestDescription & manifest)
    {
        manifest.Name = L"ApplicationManifestName";
        manifest.Version = L"ApplicationManifestVersion";
        manifest.Description = L"ApplicaitonManifestDescription";
        ServiceManifestImportDescription import1;
        import1.ServiceManifestRef.Name = L"Import1";
        import1.ServiceManifestRef.Version = L"ImportVersion1";
        ConfigOverrideDescription configOverride1;
        configOverride1.ConfigPackageName = L"ConfigPackageName1";
        
        //has all sections
        ConfigSettingsOverride configSettingsOverride;
        //has parameters
        ConfigSectionOverride configSectionOverride;
        configSectionOverride.Name = L"SectionOverride";
        ConfigParameterOverride param1;
        param1.Name = L"Param1";
        param1.Value = L"Value1";
        param1.IsEncrypted = true;
        ConfigParameterOverride param2;
        param2.Name = L"Param2";
        param2.Value = L"Value2";
        param2.IsEncrypted = false;

        configSectionOverride.Parameters[L"Param1"] = param1;
        configSectionOverride.Parameters[L"Param2"] = param2;
        configSettingsOverride.Sections[L"SectionOverride"] = configSectionOverride;
        configOverride1.SettingsOverride = configSettingsOverride;

        import1.ConfigOverrides.push_back(configOverride1);

        ConfigOverrideDescription configOverride2;
        configOverride2.ConfigPackageName = L"ConfigPackageName2";

        import1.ConfigOverrides.push_back(configOverride2);

        manifest.ServiceManifestImports.push_back(import1);

        ServiceManifestImportDescription import2;
        import2.ServiceManifestRef.Name = L"Name2";
        import2.ServiceManifestRef.Version = L"Version2";

        RunAsPolicyDescription runPolicy;
        runPolicy.CodePackageRef = L"CodePackage";
        runPolicy.UserRef = L"UserReference";
        runPolicy.EntryPointType = RunAsPolicyTypeEntryPointType::Main;

        PackageSharingPolicyDescription packagePolicy;
        packagePolicy.PackageRef = L"PackagePolicy-PackageRef";
        packagePolicy.Scope = PackageSharingPolicyTypeScope::Code;

        SecurityAccessPolicyDescription securityPolicy;
        securityPolicy.ResourceRef = L"SecurityResoruceRef";
        securityPolicy.PrincipalRef = L"SecurityPrincipalRef";
        securityPolicy.Rights = GrantAccessType::Full;
        securityPolicy.ResourceType = SecurityAccessPolicyTypeResourceType::Certificate;

        import2.RunAsPolicies.push_back(runPolicy);
        import2.PackageSharingPolicies.push_back(packagePolicy);
        import2.SecurityAccessPolicies.push_back(securityPolicy);

        manifest.ServiceManifestImports.push_back(import2);

    }
    void ServiceModelSerializerTest::validateBaseApplicationManifest(ApplicationManifestDescription & manifest)
    {
        expect(manifest.Name == L"ApplicationManifestName") << fatal;
        expect(manifest.Version == L"ApplicationManifestVersion") << fatal;
        expect(manifest.Description == L"ApplicaitonManifestDescription") << fatal;
        expect(manifest.ServiceManifestImports.size() == 2) << fatal;
        ServiceManifestImportDescription import1 = manifest.ServiceManifestImports[0];
        expect(import1.ServiceManifestRef.Name == L"Import1") << fatal;
        expect(import1.ServiceManifestRef.Version == L"ImportVersion1") << fatal;
        
        expect(import1.ConfigOverrides.size() == 2) << fatal;
        ConfigOverrideDescription configOverride1 = import1.ConfigOverrides[0];
        expect(configOverride1.ConfigPackageName == L"ConfigPackageName1") << fatal;
        ConfigOverrideDescription configOverride2 = import1.ConfigOverrides[1];
        expect(configOverride2.ConfigPackageName == L"ConfigPackageName2") << fatal;
        //has all sections
        ConfigSettingsOverride configSettingsOverride = configOverride1.SettingsOverride;
        //has parameters
        ConfigSectionOverride configSectionOverride = configSettingsOverride.Sections[L"SectionOverride"];
        expect(configSectionOverride.Name == L"SectionOverride") << fatal;
        ConfigParameterOverride param1 = configSectionOverride.Parameters[L"Param1"];
        expect(param1.Name == L"Param1") << fatal;
        expect(param1.Value == L"Value1") << fatal;
        expect(param1.IsEncrypted == true) << fatal;
        ConfigParameterOverride param2 = configSectionOverride.Parameters[L"Param2"];
        expect(param2.Name == L"Param2") << fatal;
        expect(param2.Value == L"Value2") << fatal;
        expect(param2.IsEncrypted == false) << fatal;
        
        ServiceManifestImportDescription import2 = manifest.ServiceManifestImports[1];
        expect(import2.ServiceManifestRef.Name == L"Name2") << fatal;
        expect(import2.ServiceManifestRef.Version == L"Version2") << fatal;

        RunAsPolicyDescription runPolicy = import2.RunAsPolicies[0];
        expect(runPolicy.CodePackageRef == L"CodePackage") << fatal;
        expect(runPolicy.UserRef == L"UserReference") << fatal;
        expect(runPolicy.EntryPointType == RunAsPolicyTypeEntryPointType::Main) << fatal;
        
        PackageSharingPolicyDescription packagePolicy = import2.PackageSharingPolicies[0];
        expect(packagePolicy.PackageRef == L"PackagePolicy-PackageRef") << fatal;
        expect(packagePolicy.Scope == PackageSharingPolicyTypeScope::Code) << fatal;
        
        SecurityAccessPolicyDescription securityPolicy = import2.SecurityAccessPolicies[0];
        expect(securityPolicy.ResourceRef == L"SecurityResoruceRef") << fatal;
        expect(securityPolicy.PrincipalRef == L"SecurityPrincipalRef") << fatal;
        expect(securityPolicy.Rights == GrantAccessType::Full) << fatal;
        expect(securityPolicy.ResourceType == SecurityAccessPolicyTypeResourceType::Certificate) << fatal;
        
    }

    void ServiceModelSerializerTest::generateApplicationServices(ApplicationManifestDescription & manifest)
    {
        generateBaseApplicationManifest(manifest);
        ApplicationServiceTemplateDescription service1;
        generateStatelessApplicationService(service1);
        ApplicationServiceTemplateDescription service2;
        generateStatefulGroupApplicationService(service2);

        ApplicationDefaultServiceDescription def1;
        ApplicationDefaultServiceDescription def2;
        ApplicationDefaultServiceDescription def3;

        def1.Name = L"Default1";

        def2.Name = L"Default2";
        def2.PackageActivationMode = L"SharedProcess";

        def3.Name = L"Default3";
        def3.ServiceDnsName = L"Default.3";
        def3.PackageActivationMode = L"ExclusiveProcess";

        ApplicationServiceTemplateDescription service3;
        generateStatelessApplicationService(service3);
        ApplicationServiceTemplateDescription service4;
        generateStatefulGroupApplicationService(service4);
        ApplicationServiceTemplateDescription service5;
        generateStatelessApplicationService(service5);
        
        def1.DefaultService = service3;
        def2.DefaultService = service4;
        def3.DefaultService = service5;
        
        manifest.ServiceTemplates.push_back(service1);
        manifest.ServiceTemplates.push_back(service2);

        manifest.DefaultServices.push_back(def1);
        manifest.DefaultServices.push_back(def2);
        manifest.DefaultServices.push_back(def3);
    }

    void ServiceModelSerializerTest::validateApplicationServices(ApplicationManifestDescription & manifest)
    {
        validateBaseApplicationManifest(manifest);
        validateStatelessApplicationService(manifest.ServiceTemplates[0]);
        validateStatefulGroupApplicationService(manifest.ServiceTemplates[1]);

        ApplicationDefaultServiceDescription def1 = manifest.DefaultServices[0];
        ApplicationDefaultServiceDescription def2 = manifest.DefaultServices[1];
        ApplicationDefaultServiceDescription def3 = manifest.DefaultServices[2];

        expect(def1.Name == L"Default1") << fatal;
        expect(def1.PackageActivationMode == L"SharedProcess") << fatal;

        expect(def2.Name == L"Default2") << fatal;
        expect(def1.PackageActivationMode == L"SharedProcess") << fatal;

        expect(def3.Name == L"Default3") << fatal;
        expect(def3.ServiceDnsName == L"Default.3") << fatal;
        expect(def3.PackageActivationMode == L"ExclusiveProcess") << fatal;

        ApplicationServiceTemplateDescription service3 = def1.DefaultService;
        validateStatelessApplicationService(service3);
        ApplicationServiceTemplateDescription service4 = def2.DefaultService;
        validateStatefulGroupApplicationService(service4);
        ApplicationServiceTemplateDescription service5 = def3.DefaultService;
        validateStatelessApplicationService(service5);
    }

    void ServiceModelSerializerTest::generateStatelessApplicationService(ApplicationServiceTemplateDescription & service)
    {
        service.clear();
        service.ServiceTypeName = L"StatelessApplicationService";
        service.DefaultMoveCost = FABRIC_MOVE_COST_LOW;
        service.InstanceCount = L"1";
        service.IsStateful = false;
        service.IsServiceGroup = false;
        service.Partition.Scheme = PartitionSchemeDescription::Named;
        service.Partition.PartitionNames.push_back(L"NamedPartition1");
        service.Partition.PartitionNames.push_back(L"NamedPartition2");

        ServiceLoadMetricDescription loadMetric;
        loadMetric.Name = L"LoadMetricName";
        loadMetric.Weight = WeightType::Medium;
        loadMetric.PrimaryDefaultLoad = 1;
        loadMetric.SecondaryDefaultLoad = 2;

        service.LoadMetrics.push_back(loadMetric);
        service.PlacementConstraints = L"StatelessApplicationServicePlacementConstraints";
        
        ServiceCorrelationDescription correlation1;
        correlation1.ServiceName = L"Correlation1";
        correlation1.Scheme = ServiceCorrelationScheme::AlignedAffinity;

        ServiceCorrelationDescription correlation2;
        correlation2.ServiceName = L"Correlation2";
        correlation2.Scheme = ServiceCorrelationScheme::Affinity;

        service.ServiceCorrelations.push_back(correlation1);
        service.ServiceCorrelations.push_back(correlation2);

        ServicePlacementPolicyDescription placement1;
        placement1.domainName_ = L"Placement1";
        placement1.type_ = FABRIC_PLACEMENT_POLICY_TYPE::FABRIC_PLACEMENT_POLICY_REQUIRED_DOMAIN;

        ServicePlacementPolicyDescription placement2;
        placement2.domainName_ = L"Placement2";
        placement2.type_ = FABRIC_PLACEMENT_POLICY_TYPE::FABRIC_PLACEMENT_POLICY_PREFERRED_PRIMARY_DOMAIN;

        service.ServicePlacementPolicies.push_back(placement1);
        service.ServicePlacementPolicies.push_back(placement2);
    }

    void ServiceModelSerializerTest::generateStatefulGroupApplicationService(ApplicationServiceTemplateDescription & service)
    {
        service.IsStateful = true;
        service.IsServiceGroup = true;
        service.ServiceTypeName = L"StatefulGroupApplication";
        service.DefaultMoveCost = FABRIC_MOVE_COST_MEDIUM;
        service.TargetReplicaSetSize = L"4";
        service.MinReplicaSetSize = L"1";
        service.ReplicaRestartWaitDuration = L"1234";
        service.QuorumLossWaitDuration = L"5678";
        service.StandByReplicaKeepDuration = L"9012";

        service.Partition.Scheme = PartitionSchemeDescription::UniformInt64Range;
        service.Partition.PartitionCount = L"5";
        service.Partition.LowKey = L"444";
        service.Partition.HighKey = L"4444";

        ServiceGroupMemberDescription member;
        member.ServiceTypeName = L"MemberServiceTypeName";
        member.MemberName = L"MemberServiceName";

        ServiceLoadMetricDescription loadMetric;
        loadMetric.Name = L"LoadMetricName";
        loadMetric.PrimaryDefaultLoad = 5;
        loadMetric.SecondaryDefaultLoad = 6;
        loadMetric.Weight = WeightType::Medium;

        member.LoadMetrics.push_back(loadMetric);

        service.ServiceGroupMembers.push_back(member);

    }

    void ServiceModelSerializerTest::validateStatelessApplicationService(ApplicationServiceTemplateDescription & service)
    {
        expect(service.ServiceTypeName == L"StatelessApplicationService") << fatal;
        expect(service.DefaultMoveCost == FABRIC_MOVE_COST_LOW) << fatal;
        expect(service.InstanceCount == L"1") << fatal;
        expect(service.IsStateful == false) << fatal;
        expect(service.IsServiceGroup == false) << fatal;
        expect(service.Partition.Scheme == PartitionSchemeDescription::Named) << fatal;
        expect(service.Partition.PartitionNames[0] == (L"NamedPartition1")) << fatal;
        expect(service.Partition.PartitionNames[1] == (L"NamedPartition2")) << fatal;

        ServiceLoadMetricDescription loadMetric = service.LoadMetrics[0];
        expect(loadMetric.Name == L"LoadMetricName") << fatal;
        expect(loadMetric.Weight == WeightType::Medium) << fatal;
        expect(loadMetric.PrimaryDefaultLoad == 1) << fatal;
        expect(loadMetric.SecondaryDefaultLoad == 2) << fatal;

        expect(service.PlacementConstraints == L"StatelessApplicationServicePlacementConstraints") << fatal;

        ServiceCorrelationDescription correlation1 = service.ServiceCorrelations[0];
        ServiceCorrelationDescription correlation2 = service.ServiceCorrelations[1];
        
        expect(correlation1.ServiceName == L"Correlation1") << fatal;
        expect(correlation1.Scheme == ServiceCorrelationScheme::AlignedAffinity) << fatal;
        expect(correlation2.ServiceName == L"Correlation2") << fatal;
        expect(correlation2.Scheme == ServiceCorrelationScheme::Affinity) << fatal;

        ServicePlacementPolicyDescription placement1 = service.ServicePlacementPolicies[0];
        ServicePlacementPolicyDescription placement2 = service.ServicePlacementPolicies[1];
        expect(placement1.domainName_ == L"Placement1") << fatal;
        expect(placement1.Type == FABRIC_PLACEMENT_POLICY_TYPE::FABRIC_PLACEMENT_POLICY_REQUIRED_DOMAIN) << fatal;
        expect(placement2.domainName_ == L"Placement2") << fatal;
        expect(placement2.Type == FABRIC_PLACEMENT_POLICY_TYPE::FABRIC_PLACEMENT_POLICY_PREFERRED_PRIMARY_DOMAIN) << fatal;

    }

    void ServiceModelSerializerTest::validateStatefulGroupApplicationService(ApplicationServiceTemplateDescription & service)
    {
        expect(service.IsStateful == true) << fatal;
        expect(service.IsServiceGroup == true) << fatal;
        expect(service.ServiceTypeName == L"StatefulGroupApplication") << fatal;
        expect(service.DefaultMoveCost == FABRIC_MOVE_COST_MEDIUM) << fatal;
        expect(service.TargetReplicaSetSize == L"4") << fatal;
        expect(service.MinReplicaSetSize == L"1") << fatal;
        expect(service.ReplicaRestartWaitDuration == L"1234") << fatal;
        expect(service.QuorumLossWaitDuration == L"5678") << fatal;
        expect(service.StandByReplicaKeepDuration == L"9012") << fatal;

        expect(service.Partition.Scheme == PartitionSchemeDescription::UniformInt64Range) << fatal;
        expect(service.Partition.PartitionCount == L"5") << fatal;
        expect(service.Partition.LowKey == L"444") << fatal;
        expect(service.Partition.HighKey == L"4444") << fatal;

        ServiceGroupMemberDescription member = service.ServiceGroupMembers[0];
        ServiceLoadMetricDescription loadMetric = member.LoadMetrics[0];
        expect(member.ServiceTypeName == L"MemberServiceTypeName") << fatal;
        expect(member.MemberName == L"MemberServiceName") << fatal;

        expect(loadMetric.Name == L"LoadMetricName") << fatal;
        expect(loadMetric.PrimaryDefaultLoad == 5) << fatal;
        expect(loadMetric.SecondaryDefaultLoad == 6) << fatal;
        expect(loadMetric.Weight == WeightType::Medium) << fatal;
    }

    void ServiceModelSerializerTest::generateParametersApplication(ApplicationManifestDescription & manifest)
    {
        generateBaseApplicationManifest(manifest);
        manifest.ApplicationParameters[L"firstParam"] = L"firstValue";
        manifest.ApplicationParameters[L"secondParam"] = L"secondParam";
    }

    void ServiceModelSerializerTest::validateParametersApplication(ApplicationManifestDescription & manifest)
    {
        validateBaseApplicationManifest(manifest);
        expect(manifest.ApplicationParameters[L"firstParam"] == L"firstValue") << fatal;
        expect(manifest.ApplicationParameters[L"secondParam"] == L"secondParam") << fatal;
    }

    void ServiceModelSerializerTest::generatePoliciesApplication(ApplicationManifestDescription & manifest)
    {
        generateBaseApplicationManifest(manifest);
        DefaultRunAsPolicyDescription runPolicy;
        runPolicy.UserRef = L"RunAsPolicyUserRef";

        LogCollectionPolicyDescription logPolicy;
        logPolicy.Path = L"LogPath";

        SecurityAccessPolicyDescription securityPolicy;
        securityPolicy.PrincipalRef = L"PRef";
        securityPolicy.ResourceRef = L"URef";
        securityPolicy.ResourceType = SecurityAccessPolicyTypeResourceType::Endpoint;
        securityPolicy.Rights = GrantAccessType::Read;

        ApplicationHealthPolicy healthPolicy;
        ServiceTypeHealthPolicy defaultHealthPolicy;
        defaultHealthPolicy.MaxPercentUnhealthyPartitionsPerService = 5;
        defaultHealthPolicy.MaxPercentUnhealthyReplicasPerPartition = 4;
        defaultHealthPolicy.MaxPercentUnhealthyServices = 44;

        ServiceTypeHealthPolicy otherHealthPolicy;
        otherHealthPolicy.MaxPercentUnhealthyPartitionsPerService =7;
        otherHealthPolicy.MaxPercentUnhealthyReplicasPerPartition = 8;
        otherHealthPolicy.MaxPercentUnhealthyServices = 49;
        healthPolicy.ServiceTypeHealthPolicies[L"OtherName"] = otherHealthPolicy;
        healthPolicy.DefaultServiceTypeHealthPolicy = defaultHealthPolicy;
        healthPolicy.ConsiderWarningAsError = true;

        manifest.Policies.DefaultRunAs = runPolicy;
        manifest.Policies.SecurityAccessPolicies.push_back(securityPolicy);
        manifest.Policies.LogCollectionEntries.push_back(logPolicy);
        manifest.Policies.HealthPolicy = healthPolicy;
    }

    void ServiceModelSerializerTest::validatePoliciesApplication(ApplicationManifestDescription & manifest)
    {
        validateBaseApplicationManifest(manifest);

        DefaultRunAsPolicyDescription runPolicy = manifest.Policies.DefaultRunAs;
        expect(runPolicy.UserRef == L"RunAsPolicyUserRef") << fatal;

        LogCollectionPolicyDescription logPolicy = manifest.Policies.LogCollectionEntries[0];
        expect(logPolicy.Path == L"LogPath") << fatal;

        SecurityAccessPolicyDescription securityPolicy = manifest.Policies.SecurityAccessPolicies[0];
        expect(securityPolicy.PrincipalRef == L"PRef") << fatal;
        expect(securityPolicy.ResourceRef == L"URef") << fatal;
        expect(securityPolicy.ResourceType == SecurityAccessPolicyTypeResourceType::Endpoint) << fatal;
        expect(securityPolicy.Rights == GrantAccessType::Read) << fatal;

        ApplicationHealthPolicy healthPolicy = manifest.Policies.HealthPolicy;
        ServiceTypeHealthPolicy defaultHealthPolicy = healthPolicy.DefaultServiceTypeHealthPolicy;
        expect(defaultHealthPolicy.MaxPercentUnhealthyPartitionsPerService == 5) << fatal;
        expect(defaultHealthPolicy.MaxPercentUnhealthyReplicasPerPartition == 4) << fatal;
        expect(defaultHealthPolicy.MaxPercentUnhealthyServices == 44) << fatal;
        expect(healthPolicy.ConsiderWarningAsError == true) << fatal;
        ServiceTypeHealthPolicy otherHealthPolicy = healthPolicy.ServiceTypeHealthPolicies[L"OtherName"];
        expect(otherHealthPolicy.MaxPercentUnhealthyPartitionsPerService == 7) << fatal;
        expect(otherHealthPolicy.MaxPercentUnhealthyReplicasPerPartition == 8) << fatal;
        expect(otherHealthPolicy.MaxPercentUnhealthyServices == 49) << fatal;
    }

    void ServiceModelSerializerTest::generateDiagnosticsApplication(ApplicationManifestDescription & manifest)
    {
        generateBaseApplicationManifest(manifest);

        CrashDumpSourceDescription crashDump;
        crashDump.IsEnabled = L"true";

        ParameterDescription cparam1;
        cparam1.IsEncrypted = L"true";
        cparam1.Name = L"CParamName";
        cparam1.Value = L"CParamValue";
        crashDump.Parameters.Parameter.push_back(cparam1);

        LocalStoreDescription cLocalStore;
        cLocalStore.RelativeFolderPath = L"CrashDumpLocalStorePath";
        cLocalStore.DataDeletionAgeInDays = L"Days";
        
        ParameterDescription cLParam1;
        cLParam1.IsEncrypted = L"true";
        cLParam1.Name = L"CLParamName";
        cLParam1.Value = L"CLParamValue";
        cLocalStore.Parameters.Parameter.push_back(cLParam1);

        FileStoreDescription fileStore;
        fileStore.IsEnabled = L"true";
        fileStore.Path = L"FPath";
        fileStore.UploadIntervalInMinutes = L"5";
        fileStore.DataDeletionAgeInDays = L"6";
        fileStore.AccountType = L"FileStoreAccountType";
        fileStore.AccountName = L"FSAccountName";
        fileStore.Password = L"PlainTextPassword";
        fileStore.PasswordEncrypted = L"false";

        AzureBlobDescription cAzureBlob;
        cAzureBlob.IsEnabled = L"true";
        cAzureBlob.ConnectionString = L"PlainText";
        cAzureBlob.ConnectionStringIsEncrypted = L"no";

        crashDump.Destinations.LocalStore.push_back(cLocalStore);
        crashDump.Destinations.FileStore.push_back(fileStore);
        crashDump.Destinations.AzureBlob.push_back(cAzureBlob);

        manifest.Diagnostics.CrashDumpSource = crashDump;

        ETWSourceDescription etw;
        
        LocalStoreETWDescription etwLocal;
        etwLocal.LevelFilter = L"ETWLevelFilter";
        etwLocal.RelativeFolderPath = L"ETWRelativePath";
        etwLocal.DataDeletionAgeInDays = L"5";

        FileStoreETWDescription etwFile;
        etwFile.DataDeletionAgeInDays = L"4";
        etwFile.LevelFilter = L"6";
        etwFile.Path = L"path";

        AzureBlobETWDescription etwAzure;
        etwAzure.ConnectionString = L"plaintext";
        etwAzure.ConnectionStringIsEncrypted = L"false";
        etwAzure.LevelFilter = L"AzureLevelFilter";
        
        etw.Destinations.LocalStore.push_back(etwLocal);
        etw.Destinations.FileStore.push_back(etwFile);
        etw.Destinations.AzureBlob.push_back(etwAzure);
        
        manifest.Diagnostics.ETWSource = etw;

        FolderSourceDescription folder;
        LocalStoreDescription fLocal;
        folder.RelativeFolderPath = L"RelFolPath";
        folder.IsEnabled = L"no";
        folder.DataDeletionAgeInDays = L"4";
        fLocal.RelativeFolderPath = L"relativePath";
        folder.Destinations.LocalStore.push_back(fLocal);
        manifest.Diagnostics.FolderSource.push_back(folder);
    }

    void ServiceModelSerializerTest::validateDiagnosticsApplication(ApplicationManifestDescription & manifest)
    {
        validateBaseApplicationManifest(manifest);
        
        CrashDumpSourceDescription crashDump = manifest.Diagnostics.CrashDumpSource;
        expect(crashDump.IsEnabled == L"true") << fatal;

        ParameterDescription cparam1 = crashDump.Parameters.Parameter[0];
        expect(cparam1.IsEncrypted == L"true") << fatal;
        expect(cparam1.Name == L"CParamName") << fatal;
        expect(cparam1.Value == L"CParamValue") << fatal;

        LocalStoreDescription cLocalStore = crashDump.Destinations.LocalStore[0];
        FileStoreDescription fileStore = crashDump.Destinations.FileStore[0];
        ParameterDescription cLParam1 = cLocalStore.Parameters.Parameter[0];
        AzureBlobDescription cAzureBlob = crashDump.Destinations.AzureBlob[0];
        
        expect(cLocalStore.RelativeFolderPath == L"CrashDumpLocalStorePath") << fatal;
        expect(cLocalStore.DataDeletionAgeInDays == L"Days") << fatal;

        expect(cLParam1.IsEncrypted == L"true") << fatal;
        expect(cLParam1.Name == L"CLParamName") << fatal;
        expect(cLParam1.Value == L"CLParamValue") << fatal;
        
        expect(fileStore.IsEnabled == L"true") << fatal;
        expect(fileStore.Path == L"FPath") << fatal;
        expect(fileStore.UploadIntervalInMinutes == L"5") << fatal;
        expect(fileStore.DataDeletionAgeInDays == L"6") << fatal;
        expect(fileStore.AccountType == L"FileStoreAccountType") << fatal;
        expect(fileStore.AccountName == L"FSAccountName") << fatal;
        expect(fileStore.Password == L"PlainTextPassword") << fatal;
        expect(fileStore.PasswordEncrypted == L"false") << fatal;
        
        expect(cAzureBlob.IsEnabled == L"true") << fatal;
        expect(cAzureBlob.ConnectionString == L"PlainText") << fatal;
        expect(cAzureBlob.ConnectionStringIsEncrypted == L"no") << fatal;

        ETWSourceDescription etw = manifest.Diagnostics.ETWSource;
        LocalStoreETWDescription etwLocal = etw.Destinations.LocalStore[0];
        FileStoreETWDescription etwFile = etw.Destinations.FileStore[0];
        AzureBlobETWDescription etwAzure = etw.Destinations.AzureBlob[0];

        expect(etwLocal.LevelFilter == L"ETWLevelFilter") << fatal;
        expect(etwLocal.RelativeFolderPath == L"ETWRelativePath") << fatal;
        expect(etwLocal.DataDeletionAgeInDays == L"5") << fatal;

        expect(etwFile.DataDeletionAgeInDays == L"4") << fatal;
        expect(etwFile.LevelFilter == L"6") << fatal;
        expect(etwFile.Path == L"path") << fatal;

        expect(etwAzure.ConnectionString == L"plaintext") << fatal;
        expect(etwAzure.ConnectionStringIsEncrypted == L"false") << fatal;
        expect(etwAzure.LevelFilter == L"AzureLevelFilter") << fatal;

        FolderSourceDescription folder = manifest.Diagnostics.FolderSource[0];
        LocalStoreDescription fLocal = folder.Destinations.LocalStore[0];
        expect(folder.RelativeFolderPath == L"RelFolPath") << fatal;
        expect(folder.IsEnabled == L"no") << fatal;
        expect(folder.DataDeletionAgeInDays == L"4") << fatal;
        expect(fLocal.RelativeFolderPath == L"relativePath") << fatal;
    }

    void ServiceModelSerializerTest::generateCertificatesApplication(ApplicationManifestDescription & manifest)
    {
        generateBaseApplicationManifest(manifest);
        SecretsCertificateDescription certif1;
        certif1.Name = L"certif1Name";
        certif1.X509StoreName = L"certif1StoreName";
        certif1.X509FindType = X509FindType::FindByThumbprint;
        certif1.X509FindValue = L"certif1Value";
        certif1.X509FindValueSecondary = L"certif1ValueSecondary";

        SecretsCertificateDescription certif2;
        certif2.Name = L"certif2Name";
        certif2.X509StoreName = L"certif2StoreName";
        certif2.X509FindType = X509FindType::FindBySubjectName;
        certif2.X509FindValue = L"certif2Value";
        certif2.X509FindValueSecondary = L"certif2ValueSecondary";

        manifest.Certificates.push_back(certif1);
        manifest.Certificates.push_back(certif2);
    }

    void ServiceModelSerializerTest::validateCertificatesApplication(ApplicationManifestDescription & manifest)
    {
        validateBaseApplicationManifest(manifest);
        SecretsCertificateDescription certif1 = manifest.Certificates[0];
        SecretsCertificateDescription certif2 = manifest.Certificates[1];
        
        expect(certif1.Name == L"certif1Name") << fatal;
        expect(certif1.X509StoreName == L"certif1StoreName") << fatal;
        expect(certif1.X509FindType == X509FindType::FindByThumbprint) << fatal;
        expect(certif1.X509FindValue == L"certif1Value") << fatal;
        expect(certif1.X509FindValueSecondary == L"certif1ValueSecondary") << fatal;
        expect(certif2.Name == L"certif2Name") << fatal;
        expect(certif2.X509StoreName == L"certif2StoreName") << fatal;
        expect(certif2.X509FindType == X509FindType::FindBySubjectName) << fatal;
        expect(certif2.X509FindValue == L"certif2Value") << fatal;
        expect(certif2.X509FindValueSecondary == L"certif2ValueSecondary") << fatal;
    }

    void ServiceModelSerializerTest::generatePrincipalsApplication(ApplicationManifestDescription & manifest)
    {
        generateBaseApplicationManifest(manifest);
        
        SecurityGroupDescription securityGroup;
        securityGroup.Name = L"SecurityGroupName";
        securityGroup.NTLMAuthenticationPolicy.IsEnabled = true;
        securityGroup.SystemGroupMembers.push_back(L"SystemGroupMember0");
        securityGroup.DomainGroupMembers.push_back(L"DomainGroupMember0");
        securityGroup.DomainGroupMembers.push_back(L"DomainGroupMember1");
        securityGroup.DomainUserMembers.push_back(L"DomainUserMember0");

        manifest.Principals.Groups.push_back(securityGroup);
        SecurityUserDescription securityUser;
        securityUser.Name = L"SecurityUser";
        securityUser.AccountType = SecurityPrincipalAccountType::NetworkService;
        securityUser.LoadProfile = false;
        securityUser.PerformInteractiveLogon = true;
        securityUser.AccountName = L"SecurityUserAccountName";
        securityUser.Password = L"PlainTextPassword";
        securityUser.IsPasswordEncrypted = false;

        securityUser.NTLMAuthenticationPolicy.IsEnabled = true;
        securityUser.NTLMAuthenticationPolicy.PasswordSecret = L"NotPlainText";
        securityUser.NTLMAuthenticationPolicy.IsPasswordSecretEncrypted = true;

        securityUser.ParentSystemGroups.push_back(L"ParentSystemGroup");
        securityUser.ParentApplicationGroups.push_back(L"ApplicationGroup");
        manifest.Principals.Users.push_back(securityUser);
    }

    void ServiceModelSerializerTest::validatePrincipalsApplication(ApplicationManifestDescription & manifest)
    {
        validateBaseApplicationManifest(manifest);

        SecurityGroupDescription securityGroup = manifest.Principals.Groups[0];
        SecurityUserDescription securityUser = manifest.Principals.Users[0];

        expect(securityGroup.Name == L"SecurityGroupName") << fatal;
        expect(securityGroup.NTLMAuthenticationPolicy.IsEnabled == true) << fatal;
        expect(securityGroup.SystemGroupMembers[0] == (L"SystemGroupMember0")) << fatal;
        expect(securityGroup.DomainGroupMembers[0] == (L"DomainGroupMember0")) << fatal;
        expect(securityGroup.DomainGroupMembers[1] == (L"DomainGroupMember1")) << fatal;
        expect(securityGroup.DomainUserMembers[0] == (L"DomainUserMember0")) << fatal;

        expect(securityUser.Name == L"SecurityUser") << fatal;
        expect(securityUser.AccountType == SecurityPrincipalAccountType::NetworkService) << fatal;
        expect(securityUser.LoadProfile == false) << fatal;
        expect(securityUser.PerformInteractiveLogon == true) << fatal;
        expect(securityUser.AccountName == L"SecurityUserAccountName") << fatal;
        expect(securityUser.Password == L"PlainTextPassword") << fatal;
        expect(securityUser.IsPasswordEncrypted == false) << fatal;

        expect(securityUser.NTLMAuthenticationPolicy.IsEnabled == true) << fatal;
        expect(securityUser.NTLMAuthenticationPolicy.PasswordSecret == L"NotPlainText") << fatal;
        expect(securityUser.NTLMAuthenticationPolicy.IsPasswordSecretEncrypted == true) << fatal;

        expect(securityUser.ParentSystemGroups[0] == (L"ParentSystemGroup")) << fatal;
        expect(securityUser.ParentApplicationGroups[0] == (L"ApplicationGroup")) << fatal;
    }

    void ServiceModelSerializerTest::generateBaseServicePackage(ServicePackageDescription & package)
    {
        package.DigestedServiceTypes.RolloutVersionValue = RolloutVersion(123, 456);
        ServiceTypeDescription service;
        generateFullStatelessServiceType(service);
        package.DigestedServiceTypes.ServiceTypes.push_back(service);

        DigestedCodePackageDescription dCPD;
        dCPD.RolloutVersionValue = RolloutVersion(1, 2);
        
        CodePackageDescription code;
        code.HasSetupEntryPoint = true;

        code.Name = L"CodePackage2";
        code.Version = L"DllEntryCodePackage";
        code.IsShared = false;

        code.SetupEntryPoint.Program = L"SetupExeProgram";
        code.SetupEntryPoint.Arguments = L"Setup exe arguments";
        code.SetupEntryPoint.WorkingFolder = ExeHostWorkingFolder::CodeBase;
        code.SetupEntryPoint.ConsoleRedirectionEnabled = true;
        code.SetupEntryPoint.ConsoleRedirectionFileMaxSizeInKb = 44;
        code.SetupEntryPoint.ConsoleRedirectionFileRetentionCount = 4;

        DllHostEntryPointDescription dllHost;
        code.EntryPoint.EntryPointType = EntryPointType::DllHost;

        dllHost.IsolationPolicyType = CodePackageIsolationPolicyType::DedicatedDomain;

        DllHostHostedUnmanagedDllDescription Unmanaged;
        Unmanaged.DllName = L"UnmanagedDLLName";
        DllHostHostedManagedDllDescription Managed;
        Managed.AssemblyName = L"ManagedDllName";

        DllHostHostedDllDescription unmanagedDescription;
        unmanagedDescription.Unmanaged = Unmanaged;
        unmanagedDescription.Kind = DllHostHostedDllKind::Unmanaged;
        DllHostHostedDllDescription managedDescription;
        managedDescription.Managed = Managed;
        managedDescription.Kind = DllHostHostedDllKind::Managed;

        dllHost.HostedDlls.push_back(unmanagedDescription);
        dllHost.HostedDlls.push_back(managedDescription);

        code.EntryPoint.DllHostEntryPoint = dllHost;

        dCPD.CodePackage = code;

        DebugParametersDescription debugParameters;
        debugParameters.ExePath = L"ThisPath";
        debugParameters.Arguments = L"TheseArguments";
        debugParameters.EnvironmentBlock = L"TheEnvironmentBlock";
        debugParameters.EntryPointType = RunAsPolicyTypeEntryPointType::Main;

        dCPD.DebugParameters = debugParameters;

        package.DigestedCodePackages.push_back(dCPD);

        DigestedResourcesDescription resources;
        resources.RolloutVersionValue = RolloutVersion(4, 44);
        DigestedEndpointDescription endpoint;
        SecurityAccessPolicyDescription securityPolicy;
        securityPolicy.ResourceRef = L"SecurityResoruceRef";
        securityPolicy.PrincipalRef = L"SecurityPrincipalRef";
        securityPolicy.Rights = GrantAccessType::Full;
        securityPolicy.ResourceType = SecurityAccessPolicyTypeResourceType::Certificate;

        EndpointDescription end1;
        end1.Name = L"EndPointName1";
        end1.Protocol = ProtocolType::Https;
        end1.Type = EndpointType::Input;
        end1.CertificateRef = L"CertificateRef1";
        end1.Port = 4444;
        end1.ExplicitPortSpecified = true;

        endpoint.SecurityAccessPolicy = securityPolicy;
        endpoint.Endpoint = end1;

        resources.DigestedEndpoints[L"EndPointName1"] = endpoint;

        package.DigestedResources = resources;

        package.Diagnostics.EtwDescription.ProviderGuids.push_back(L"FirstGuid");
        package.Diagnostics.EtwDescription.ProviderGuids.push_back(L"SecondGuid");

        DataPackageDescription data1, data2;
        data1.Name = L"FirstDiagnosticDataName";
        data2.Name = L"SecondDiagnosticDataName";
        data1.Version = L"Version1";
        data2.Version = L"Version2";

        package.Diagnostics.EtwDescription.ManifestDataPackages.push_back(data1);
        package.Diagnostics.EtwDescription.ManifestDataPackages.push_back(data2);
    }

    void ServiceModelSerializerTest::validateBaseServicePackage(ServicePackageDescription & package)
    {
        expect(package.DigestedServiceTypes.RolloutVersionValue == RolloutVersion(123, 456)) << fatal;
        ServiceTypeDescription service = package.DigestedServiceTypes.ServiceTypes[0];
        validateFullStatelessServiceType(service);

        DigestedCodePackageDescription dCPD = package.DigestedCodePackages[0];
        CodePackageDescription code = dCPD.CodePackage;
        DllHostEntryPointDescription dllHost = code.EntryPoint.DllHostEntryPoint;
        DllHostHostedDllDescription unmanagedDescription = dllHost.HostedDlls[0];
        DllHostHostedDllDescription managedDescription = dllHost.HostedDlls[1];
        DllHostHostedUnmanagedDllDescription Unmanaged = unmanagedDescription.Unmanaged;
        DllHostHostedManagedDllDescription Managed = managedDescription.Managed;

        expect(dCPD.RolloutVersionValue == RolloutVersion(1, 2)) << fatal;

        expect(code.HasSetupEntryPoint == true) << fatal;

        expect(code.Name == L"CodePackage2") << fatal;
        expect(code.Version == L"DllEntryCodePackage") << fatal;
        expect(code.IsShared == false) << fatal;

        expect(code.SetupEntryPoint.Program == L"SetupExeProgram") << fatal;
        expect(code.SetupEntryPoint.Arguments == L"Setup exe arguments") << fatal;
        expect(code.SetupEntryPoint.WorkingFolder == ExeHostWorkingFolder::CodeBase) << fatal;
        expect(code.SetupEntryPoint.ConsoleRedirectionEnabled == true) << fatal;
        expect(code.SetupEntryPoint.ConsoleRedirectionFileMaxSizeInKb == 44) << fatal;
        expect(code.SetupEntryPoint.ConsoleRedirectionFileRetentionCount == 4) << fatal;
        
        expect(code.EntryPoint.EntryPointType == EntryPointType::DllHost) << fatal;
        expect(dllHost.IsolationPolicyType == CodePackageIsolationPolicyType::DedicatedDomain) << fatal;

        expect(Unmanaged.DllName == L"UnmanagedDLLName") << fatal;
        expect(Managed.AssemblyName == L"ManagedDllName") << fatal;
        expect(unmanagedDescription.Unmanaged == Unmanaged) << fatal;
        expect(unmanagedDescription.Kind == DllHostHostedDllKind::Unmanaged) << fatal;
        expect(managedDescription.Managed == Managed) << fatal;
        expect(managedDescription.Kind == DllHostHostedDllKind::Managed) << fatal;

        expect(Unmanaged.DllName == L"UnmanagedDLLName") << fatal;
        expect(Managed.AssemblyName == L"ManagedDllName") << fatal;
        expect(unmanagedDescription.Unmanaged == Unmanaged) << fatal;
        expect(unmanagedDescription.Kind == DllHostHostedDllKind::Unmanaged) << fatal;
        expect(managedDescription.Managed == Managed) << fatal;
        expect(managedDescription.Kind == DllHostHostedDllKind::Managed) << fatal;

        DigestedResourcesDescription resources = package.DigestedResources;
        DigestedEndpointDescription endpoint = resources.DigestedEndpoints[L"EndPointName1"];
        SecurityAccessPolicyDescription securityPolicy = endpoint.SecurityAccessPolicy;
        EndpointDescription end1 = endpoint.Endpoint;
        
        expect(resources.RolloutVersionValue == RolloutVersion(4, 44)) << fatal;
        expect(securityPolicy.ResourceRef == L"SecurityResoruceRef") << fatal;
        expect(securityPolicy.PrincipalRef == L"SecurityPrincipalRef") << fatal;
        expect(securityPolicy.Rights == GrantAccessType::Full) << fatal;
        expect(securityPolicy.ResourceType == SecurityAccessPolicyTypeResourceType::Certificate) << fatal;
        expect(end1.Name == L"EndPointName1") << fatal;
        expect(end1.Protocol == ProtocolType::Https) << fatal;
        expect(end1.Type == EndpointType::Input) << fatal;
        expect(end1.CertificateRef == L"CertificateRef1") << fatal;
        expect(end1.Port == 4444) << fatal;
        expect(end1.ExplicitPortSpecified == true) << fatal;

        expect(package.Diagnostics.EtwDescription.ProviderGuids[0] == (L"FirstGuid")) << fatal;
        expect(package.Diagnostics.EtwDescription.ProviderGuids[1] == (L"SecondGuid")) << fatal;

        DataPackageDescription data1 = package.Diagnostics.EtwDescription.ManifestDataPackages[0];
        DataPackageDescription data2 = package.Diagnostics.EtwDescription.ManifestDataPackages[1];
        expect(data1.Name == L"FirstDiagnosticDataName") << fatal;
        expect(data2.Name == L"SecondDiagnosticDataName") << fatal;
        expect(data1.Version == L"Version1") << fatal;
        expect(data2.Version == L"Version2") << fatal;
    }

    void ServiceModelSerializerTest::generateConfigDataServicePackage(ServicePackageDescription & package)
    {
        generateBaseServicePackage(package);

        DigestedDataPackageDescription digestedData1;
        DigestedDataPackageDescription digestedData2;
        digestedData1.RolloutVersionValue = RolloutVersion(4444, 4);
        digestedData2.RolloutVersionValue = RolloutVersion(1338, 8999);
        digestedData1.IsShared = true;
        digestedData2.IsShared = false;
        digestedData1.ContentChecksum = L"PlainChecksum";
        digestedData2.ContentChecksum = L"Not-PlainChecksum";
        digestedData1.DataPackage.Name = L"DigestedDataName1";
        digestedData2.DataPackage.Name = L"DigestedDataName2";
        digestedData1.DataPackage.Version = L"DigestedDataVersion1";
        digestedData2.DataPackage.Version = L"DigestedDataVersion2";

        DigestedConfigPackageDescription configPackage;
        configPackage.RolloutVersionValue = RolloutVersion(1, 11);
        configPackage.ConfigPackage.Name = L"ConfigPackageName";
        configPackage.ConfigPackage.Version = L"ConfigPackageVersion";
        configPackage.IsShared = true;
        configPackage.ContentChecksum = L"SumCheck";

        ConfigOverrideDescription configOverride1;
        configOverride1.ConfigPackageName = L"ConfigPackageName1";

        //has all sections
        ConfigSettingsOverride configSettingsOverride;
        ConfigSectionOverride configSectionOverride;
        ConfigParameterOverride param1;
        ConfigParameterOverride param2;
        configSectionOverride.Name = L"SectionOverride";
        param1.Name = L"Param1";
        param1.Value = L"Value1";
        param1.IsEncrypted = true;
        param2.Name = L"Param2";
        param2.Value = L"Value2";
        param2.IsEncrypted = false;
        
        configSectionOverride.Parameters[L"Param1"] = param1;
        configSectionOverride.Parameters[L"Param2"] = param2;
        configSettingsOverride.Sections[L"SectionOverride"] = configSectionOverride;
        configOverride1.SettingsOverride = configSettingsOverride;

        configPackage.ConfigOverrides = configOverride1;

        package.DigestedDataPackages.push_back(digestedData1);
        package.DigestedDataPackages.push_back(digestedData2);
        package.DigestedConfigPackages.push_back(configPackage);
    }

    void ServiceModelSerializerTest::validateConfigDataServicePackage(ServicePackageDescription & package)
    {
        validateBaseServicePackage(package);

        DigestedDataPackageDescription digestedData1 = package.DigestedDataPackages[0];
        DigestedDataPackageDescription digestedData2 = package.DigestedDataPackages[1];
        expect(digestedData1.RolloutVersionValue == RolloutVersion(4444, 4)) << fatal;
        expect(digestedData2.RolloutVersionValue == RolloutVersion(1338, 8999)) << fatal;
        expect(digestedData1.IsShared == true) << fatal;
        expect(digestedData2.IsShared == false) << fatal;
        expect(digestedData1.ContentChecksum == L"PlainChecksum") << fatal;
        expect(digestedData2.ContentChecksum == L"Not-PlainChecksum") << fatal;
        expect(digestedData1.DataPackage.Name == L"DigestedDataName1") << fatal;
        expect(digestedData2.DataPackage.Name == L"DigestedDataName2") << fatal;
        expect(digestedData1.DataPackage.Version == L"DigestedDataVersion1") << fatal;
        expect(digestedData2.DataPackage.Version == L"DigestedDataVersion2") << fatal;

        DigestedConfigPackageDescription configPackage = package.DigestedConfigPackages[0];
        ConfigOverrideDescription configOverride1 = configPackage.ConfigOverrides;
        ConfigSettingsOverride configSettingsOverride = configOverride1.SettingsOverride;
        ConfigSectionOverride configSectionOverride = configSettingsOverride.Sections[L"SectionOverride"];
        ConfigParameterOverride param1 = configSectionOverride.Parameters[L"Param1"];
        ConfigParameterOverride param2 = configSectionOverride.Parameters[L"Param2"]; 
        
        expect(configPackage.RolloutVersionValue == RolloutVersion(1, 11)) << fatal;
        expect(configPackage.ConfigPackage.Name == L"ConfigPackageName") << fatal;
        expect(configPackage.ConfigPackage.Version == L"ConfigPackageVersion") << fatal;
        expect(configPackage.IsShared == true) << fatal;
        expect(configPackage.ContentChecksum == L"SumCheck") << fatal;
        expect(configOverride1.ConfigPackageName == L"ConfigPackageName1") << fatal;
        expect(configSectionOverride.Name == L"SectionOverride") << fatal;
        expect(param1.Name == L"Param1") << fatal;
        expect(param1.Value == L"Value1") << fatal;
        expect(param1.IsEncrypted == true) << fatal;
        expect(param2.Name == L"Param2") << fatal;
        expect(param2.Value == L"Value2") << fatal;
        expect(param2.IsEncrypted == false) << fatal;
    }

    void ServiceModelSerializerTest::generateApplicationPackage(ApplicationPackageDescription & package)
    {
        DigestedCertificatesDescription digestedCertificates;
        SecretsCertificateDescription certif1;
        SecretsCertificateDescription certif2;

        digestedCertificates.RolloutVersionValue = RolloutVersion(17, 14);

        certif1.Name = L"certif1Name";
        certif1.X509StoreName = L"certif1StoreName";
        certif1.X509FindType = X509FindType::FindByThumbprint;
        certif1.X509FindValue = L"certif1Value";
        certif1.X509FindValueSecondary = L"certif1ValueSecondary";

        certif2.Name = L"certif2Name";
        certif2.X509StoreName = L"certif2StoreName";
        certif2.X509FindType = X509FindType::FindBySubjectName;
        certif2.X509FindValue = L"certif2Value";
        certif2.X509FindValueSecondary = L"certif2ValueSecondary";

        digestedCertificates.SecretsCertificate.push_back(certif1);
        digestedCertificates.SecretsCertificate.push_back(certif2);

        package.DigestedCertificates = digestedCertificates;

        DigestedEnvironmentDescription digestedEnvironment;

        DefaultRunAsPolicyDescription runPolicy;
        runPolicy.UserRef = L"RunAsPolicyUserRef";

        LogCollectionPolicyDescription logPolicy;
        logPolicy.Path = L"LogPath";

        SecurityAccessPolicyDescription securityPolicy;
        securityPolicy.PrincipalRef = L"PRef";
        securityPolicy.ResourceRef = L"URef";
        securityPolicy.ResourceType = SecurityAccessPolicyTypeResourceType::Endpoint;
        securityPolicy.Rights = GrantAccessType::Read;

        ApplicationHealthPolicy healthPolicy;
        ServiceTypeHealthPolicy defaultHealthPolicy;
        defaultHealthPolicy.MaxPercentUnhealthyPartitionsPerService = 5;
        defaultHealthPolicy.MaxPercentUnhealthyReplicasPerPartition = 4;
        defaultHealthPolicy.MaxPercentUnhealthyServices = 44;

        ServiceTypeHealthPolicy otherHealthPolicy;
        otherHealthPolicy.MaxPercentUnhealthyPartitionsPerService = 7;
        otherHealthPolicy.MaxPercentUnhealthyReplicasPerPartition = 8;
        otherHealthPolicy.MaxPercentUnhealthyServices = 49;
        healthPolicy.ServiceTypeHealthPolicies[L"OtherName"] = otherHealthPolicy;
        healthPolicy.DefaultServiceTypeHealthPolicy = defaultHealthPolicy;
        healthPolicy.ConsiderWarningAsError = true;
        digestedEnvironment.Policies.DefaultRunAs = runPolicy;
        digestedEnvironment.Policies.SecurityAccessPolicies.push_back(securityPolicy);
        digestedEnvironment.Policies.LogCollectionEntries.push_back(logPolicy);
        digestedEnvironment.Policies.HealthPolicy = healthPolicy;

        SecurityGroupDescription securityGroup;
        securityGroup.Name = L"SecurityGroupName";
        securityGroup.NTLMAuthenticationPolicy.IsEnabled = true;
        securityGroup.SystemGroupMembers.push_back(L"SystemGroupMember0");
        securityGroup.DomainGroupMembers.push_back(L"DomainGroupMember0");
        securityGroup.DomainGroupMembers.push_back(L"DomainGroupMember1");
        securityGroup.DomainUserMembers.push_back(L"DomainUserMember0");

        digestedEnvironment.Principals.Groups.push_back(securityGroup);
        SecurityUserDescription securityUser;
        securityUser.Name = L"SecurityUser";
        securityUser.AccountType = SecurityPrincipalAccountType::NetworkService;
        securityUser.LoadProfile = false;
        securityUser.PerformInteractiveLogon = true;
        securityUser.AccountName = L"SecurityUserAccountName";
        securityUser.Password = L"PlainTextPassword";
        securityUser.IsPasswordEncrypted = false;

        securityUser.NTLMAuthenticationPolicy.IsEnabled = true;
        securityUser.NTLMAuthenticationPolicy.PasswordSecret = L"NotPlainText";
        securityUser.NTLMAuthenticationPolicy.IsPasswordSecretEncrypted = true;

        securityUser.ParentSystemGroups.push_back(L"ParentSystemGroup");
        securityUser.ParentApplicationGroups.push_back(L"ApplicationGroup");
        digestedEnvironment.Principals.Users.push_back(securityUser);

        CrashDumpSourceDescription crashDump;
        crashDump.IsEnabled = L"true";

        ParameterDescription cparam1;
        cparam1.IsEncrypted = L"true";
        cparam1.Name = L"CParamName";
        cparam1.Value = L"CParamValue";
        crashDump.Parameters.Parameter.push_back(cparam1);

        LocalStoreDescription cLocalStore;
        cLocalStore.RelativeFolderPath = L"CrashDumpLocalStorePath";
        cLocalStore.DataDeletionAgeInDays = L"Days";

        ParameterDescription cLParam1;
        cLParam1.IsEncrypted = L"true";
        cLParam1.Name = L"CLParamName";
        cLParam1.Value = L"CLParamValue";
        cLocalStore.Parameters.Parameter.push_back(cLParam1);

        FileStoreDescription fileStore;
        fileStore.IsEnabled = L"true";
        fileStore.Path = L"FPath";
        fileStore.UploadIntervalInMinutes = L"5";
        fileStore.DataDeletionAgeInDays = L"6";
        fileStore.AccountType = L"FileStoreAccountType";
        fileStore.AccountName = L"FSAccountName";
        fileStore.Password = L"PlainTextPassword";
        fileStore.PasswordEncrypted = L"false";

        AzureBlobDescription cAzureBlob;
        cAzureBlob.IsEnabled = L"true";
        cAzureBlob.ConnectionString = L"PlainText";
        cAzureBlob.ConnectionStringIsEncrypted = L"no";

        crashDump.Destinations.LocalStore.push_back(cLocalStore);
        crashDump.Destinations.FileStore.push_back(fileStore);
        crashDump.Destinations.AzureBlob.push_back(cAzureBlob);

        digestedEnvironment.Diagnostics.CrashDumpSource = crashDump;

        ETWSourceDescription etw;

        LocalStoreETWDescription etwLocal;
        etwLocal.LevelFilter = L"ETWLevelFilter";
        etwLocal.RelativeFolderPath = L"ETWRelativePath";
        etwLocal.DataDeletionAgeInDays = L"5";

        FileStoreETWDescription etwFile;
        etwFile.DataDeletionAgeInDays = L"4";
        etwFile.LevelFilter = L"6";
        etwFile.Path = L"path";

        AzureBlobETWDescription etwAzure;
        etwAzure.ConnectionString = L"plaintext";
        etwAzure.ConnectionStringIsEncrypted = L"false";
        etwAzure.LevelFilter = L"AzureLevelFilter";

        etw.Destinations.LocalStore.push_back(etwLocal);
        etw.Destinations.FileStore.push_back(etwFile);
        etw.Destinations.AzureBlob.push_back(etwAzure);

        digestedEnvironment.Diagnostics.ETWSource = etw;

        FolderSourceDescription folder;
        LocalStoreDescription fLocal;
        folder.RelativeFolderPath = L"RelFolPath";
        folder.IsEnabled = L"no";
        folder.DataDeletionAgeInDays = L"4";
        fLocal.RelativeFolderPath = L"relativePath";
        folder.Destinations.LocalStore.push_back(fLocal);
        digestedEnvironment.Diagnostics.FolderSource.push_back(folder);

        package.DigestedEnvironment = digestedEnvironment;
    }

    void ServiceModelSerializerTest::validateApplicationPackage(ApplicationPackageDescription & package)
    {
        DigestedCertificatesDescription digestedCertificates = package.DigestedCertificates;
        SecretsCertificateDescription certif1 = digestedCertificates.SecretsCertificate[0];
        SecretsCertificateDescription certif2 = digestedCertificates.SecretsCertificate[1];

        digestedCertificates.RolloutVersionValue = RolloutVersion(17, 14);

        expect(certif1.Name == L"certif1Name") << fatal;
        expect(certif1.X509StoreName == L"certif1StoreName") << fatal;
        expect(certif1.X509FindType == X509FindType::FindByThumbprint) << fatal;
        expect(certif1.X509FindValue == L"certif1Value") << fatal;
        expect(certif1.X509FindValueSecondary == L"certif1ValueSecondary") << fatal;

        expect(certif2.Name == L"certif2Name") << fatal;
        expect(certif2.X509StoreName == L"certif2StoreName") << fatal;
        expect(certif2.X509FindType == X509FindType::FindBySubjectName) << fatal;
        expect(certif2.X509FindValue == L"certif2Value") << fatal;
        expect(certif2.X509FindValueSecondary == L"certif2ValueSecondary") << fatal;
        
        DigestedEnvironmentDescription digestedEnvironment = package.DigestedEnvironment;
        DefaultRunAsPolicyDescription runPolicy = digestedEnvironment.Policies.DefaultRunAs;
        LogCollectionPolicyDescription logPolicy = digestedEnvironment.Policies.LogCollectionEntries[0];
        SecurityAccessPolicyDescription securityPolicy = digestedEnvironment.Policies.SecurityAccessPolicies[0];
        ApplicationHealthPolicy healthPolicy = digestedEnvironment.Policies.HealthPolicy;
        ServiceTypeHealthPolicy defaultHealthPolicy = healthPolicy.DefaultServiceTypeHealthPolicy;
        ServiceTypeHealthPolicy otherHealthPolicy = healthPolicy.ServiceTypeHealthPolicies[L"OtherName"];
        expect(runPolicy.UserRef == L"RunAsPolicyUserRef") << fatal;
        expect(logPolicy.Path == L"LogPath") << fatal;
        expect(securityPolicy.PrincipalRef == L"PRef") << fatal;
        expect(securityPolicy.ResourceRef == L"URef") << fatal;
        expect(securityPolicy.ResourceType == SecurityAccessPolicyTypeResourceType::Endpoint) << fatal;
        expect(securityPolicy.Rights == GrantAccessType::Read) << fatal;
        expect(defaultHealthPolicy.MaxPercentUnhealthyPartitionsPerService == 5) << fatal;
        expect(defaultHealthPolicy.MaxPercentUnhealthyReplicasPerPartition == 4) << fatal;
        expect(defaultHealthPolicy.MaxPercentUnhealthyServices == 44) << fatal;
        expect(otherHealthPolicy.MaxPercentUnhealthyPartitionsPerService == 7) << fatal;
        expect(otherHealthPolicy.MaxPercentUnhealthyReplicasPerPartition == 8) << fatal;
        expect(otherHealthPolicy.MaxPercentUnhealthyServices == 49) << fatal;
        expect(healthPolicy.ConsiderWarningAsError == true) << fatal;

        SecurityGroupDescription securityGroup = digestedEnvironment.Principals.Groups[0];
        SecurityUserDescription securityUser = digestedEnvironment.Principals.Users[0];
        expect(securityGroup.Name == L"SecurityGroupName") << fatal;
        expect(securityGroup.NTLMAuthenticationPolicy.IsEnabled == true) << fatal;
        expect(securityGroup.SystemGroupMembers[0] == (L"SystemGroupMember0")) << fatal;
        expect(securityGroup.DomainGroupMembers[0] == (L"DomainGroupMember0")) << fatal;
        expect(securityGroup.DomainGroupMembers[1] == (L"DomainGroupMember1")) << fatal;
        expect(securityGroup.DomainUserMembers[0] == (L"DomainUserMember0")) << fatal;

        expect(securityUser.Name == L"SecurityUser") << fatal;
        expect(securityUser.AccountType == SecurityPrincipalAccountType::NetworkService) << fatal;
        expect(securityUser.LoadProfile == false) << fatal;
        expect(securityUser.PerformInteractiveLogon == true) << fatal;
        expect(securityUser.AccountName == L"SecurityUserAccountName") << fatal;
        expect(securityUser.Password == L"PlainTextPassword") << fatal;
        expect(securityUser.IsPasswordEncrypted == false) << fatal;

        expect(securityUser.NTLMAuthenticationPolicy.IsEnabled == true) << fatal;
        expect(securityUser.NTLMAuthenticationPolicy.PasswordSecret == L"NotPlainText") << fatal;
        expect(securityUser.NTLMAuthenticationPolicy.IsPasswordSecretEncrypted == true) << fatal;

        expect(securityUser.ParentSystemGroups[0] == (L"ParentSystemGroup")) << fatal;
        expect(securityUser.ParentApplicationGroups[0] == (L"ApplicationGroup")) << fatal;

        CrashDumpSourceDescription crashDump = digestedEnvironment.Diagnostics.CrashDumpSource;
        ParameterDescription cparam1 = crashDump.Parameters.Parameter[0] ;
        LocalStoreDescription cLocalStore = crashDump.Destinations.LocalStore[0];
        ParameterDescription cLParam1 = cLocalStore.Parameters.Parameter[0];
        FileStoreDescription fileStore = crashDump.Destinations.FileStore[0];
        AzureBlobDescription cAzureBlob = crashDump.Destinations.AzureBlob[0];
        ETWSourceDescription etw = digestedEnvironment.Diagnostics.ETWSource;
        LocalStoreETWDescription etwLocal = etw.Destinations.LocalStore[0];
        FileStoreETWDescription etwFile = etw.Destinations.FileStore[0];
        AzureBlobETWDescription etwAzure = etw.Destinations.AzureBlob[0];
        FolderSourceDescription folder = digestedEnvironment.Diagnostics.FolderSource[0];
        LocalStoreDescription fLocal = folder.Destinations.LocalStore[0];
        
        expect(crashDump.IsEnabled == L"true") << fatal;
        expect(cparam1.IsEncrypted == L"true") << fatal;
        expect(cparam1.Name == L"CParamName") << fatal;
        expect(cparam1.Value == L"CParamValue") << fatal;
        expect(cLocalStore.RelativeFolderPath == L"CrashDumpLocalStorePath") << fatal;
        expect(cLocalStore.DataDeletionAgeInDays == L"Days") << fatal;
        expect(cLParam1.IsEncrypted == L"true") << fatal;
        expect(cLParam1.Name == L"CLParamName") << fatal;
        expect(cLParam1.Value == L"CLParamValue") << fatal;
        expect(fileStore.IsEnabled == L"true") << fatal;
        expect(fileStore.Path == L"FPath") << fatal;
        expect(fileStore.UploadIntervalInMinutes == L"5") << fatal;
        expect(fileStore.DataDeletionAgeInDays == L"6") << fatal;
        expect(fileStore.AccountType == L"FileStoreAccountType") << fatal;
        expect(fileStore.AccountName == L"FSAccountName") << fatal;
        expect(fileStore.Password == L"PlainTextPassword") << fatal;
        expect(fileStore.PasswordEncrypted == L"false") << fatal;
        expect(cAzureBlob.IsEnabled == L"true") << fatal;
        expect(cAzureBlob.ConnectionString == L"PlainText") << fatal;
        expect(cAzureBlob.ConnectionStringIsEncrypted == L"no") << fatal;
        expect(etwLocal.LevelFilter == L"ETWLevelFilter") << fatal;
        expect(etwLocal.RelativeFolderPath == L"ETWRelativePath") << fatal;
        expect(etwLocal.DataDeletionAgeInDays == L"5") << fatal;
        expect(etwFile.DataDeletionAgeInDays == L"4") << fatal;
        expect(etwFile.LevelFilter == L"6") << fatal;
        expect(etwFile.Path == L"path") << fatal;
        expect(etwAzure.ConnectionString == L"plaintext") << fatal;
        expect(etwAzure.ConnectionStringIsEncrypted == L"false") << fatal;
        expect(etwAzure.LevelFilter == L"AzureLevelFilter") << fatal;
        expect(folder.RelativeFolderPath == L"RelFolPath") << fatal;
        expect(folder.IsEnabled == L"no") << fatal;
        expect(folder.DataDeletionAgeInDays == L"4") << fatal;
        expect(fLocal.RelativeFolderPath == L"relativePath") << fatal;
    }

    void ServiceModelSerializerTest::generateApplicationInstance(ApplicationInstanceDescription & instance)
    {
        ApplicationPackageReference appReference;
        ServicePackageReference servicePack1, servicePack2;
        instance.Version = 4;
        instance.NameUri = L"NewNameui";
        instance.ApplicationId = L"AppInstanceId";
        instance.ApplicationTypeName = L"AppTypeName";
        instance.ApplicationTypeVersion = L"AppTypeVer";
        appReference.RolloutVersionValue = RolloutVersion(44, 44);
        servicePack1.Name = L"ServicePack1";
        servicePack2.Name = L"ServicePack2";
        servicePack1.RolloutVersionValue = RolloutVersion(1, 0);
        servicePack2.RolloutVersionValue = RolloutVersion(5, 6);

        instance.ApplicationPackageReference = appReference;
        instance.ServicePackageReferences.push_back(servicePack1);
        instance.ServicePackageReferences.push_back(servicePack2);

        ApplicationServiceDescription statelessService;
        ServiceLoadMetricDescription loadMetric;
        ServiceCorrelationDescription correlation;
        
        statelessService.IsServiceGroup = false;
        statelessService.IsStateful = false;
        statelessService.ServiceTypeName = L"StatelessServiceName";
        statelessService.DefaultMoveCost = FABRIC_MOVE_COST_HIGH;
        statelessService.InstanceCount = 4;
        statelessService.Partition.Scheme = PartitionSchemeDescription::UniformInt64Range;
        statelessService.Partition.PartitionCount = 7;
        statelessService.Partition.LowKey = 11;
        statelessService.Partition.HighKey = 111;
        loadMetric.Name = L"SecondLoadMetric";
        loadMetric.PrimaryDefaultLoad = 5;
        loadMetric.SecondaryDefaultLoad = 6;
        loadMetric.Weight = WeightType::High;
        statelessService.PlacementConstraints = L"PlacementConstraintsForStatelessService";
        correlation.ServiceName = L"CorrelatedToXService";
        correlation.Scheme = ServiceCorrelationScheme::AlignedAffinity;
        statelessService.LoadMetrics.push_back(loadMetric);
        statelessService.ServiceCorrelations.push_back(correlation);
        
        ApplicationServiceDescription statefulGroupService;
        ServicePlacementPolicyDescription servicePlacement;
        ServiceGroupMemberDescription serviceMember;
        statefulGroupService.IsServiceGroup = true;
        statefulGroupService.IsStateful = true;
        statefulGroupService.ServiceTypeName = L"StatefulServiceGroupName";
        statefulGroupService.DefaultMoveCost = FABRIC_MOVE_COST_MEDIUM;
        statefulGroupService.TargetReplicaSetSize = 4;
        statefulGroupService.MinReplicaSetSize = 3;
        statefulGroupService.ReplicaRestartWaitDuration = TimeSpan::FromSeconds(1);
        statefulGroupService.QuorumLossWaitDuration = TimeSpan::FromSeconds(2);
        statefulGroupService.StandByReplicaKeepDuration = TimeSpan::FromSeconds(3);
        statefulGroupService.Partition.Scheme = PartitionSchemeDescription::Named;
        statefulGroupService.Partition.PartitionNames.push_back(L"PartitionName");
        servicePlacement.domainName_ = L"MyDomainName";
        servicePlacement.type_ = FABRIC_PLACEMENT_POLICY_TYPE::FABRIC_PLACEMENT_POLICY_PREFERRED_PRIMARY_DOMAIN;
        statefulGroupService.ServicePlacementPolicies.push_back(servicePlacement);
        serviceMember.ServiceTypeName = L"TypeName";
        serviceMember.MemberName = L"memberName";
        statefulGroupService.ServiceGroupMembers.push_back(serviceMember);

        instance.ServiceTemplates.push_back(statelessService);
        instance.ServiceTemplates.push_back(statefulGroupService);

        DefaultServiceDescription defaultService1;
        ApplicationServiceDescription app1;
        DefaultServiceDescription defaultService2;
        ApplicationServiceDescription app2;
        ServiceGroupMemberDescription defaultMember;
        DefaultServiceDescription defaultService3;
        ApplicationServiceDescription app3;

        app1.ServiceTypeName = L"StatefulService";
        app1.IsStateful = true;
        app1.IsServiceGroup = false;
        app1.Partition.Scheme = PartitionSchemeDescription::Singleton;
        defaultService1.Name = L"DefaultServiceName1";
        defaultService1.DefaultService = app1;

        app2.IsStateful = false;
        app2.IsServiceGroup = true;
        app2.ServiceTypeName = L"ServiceName";
        app2.InstanceCount = 4;
        app2.Partition.Scheme = PartitionSchemeDescription::Singleton;
        defaultMember.MemberName = L"DefaultMemberName";
        defaultMember.ServiceTypeName = L"DefaultServiceName";
        defaultService2.Name = L"DefaultServiceName2";
        defaultService2.PackageActivationMode = ServicePackageActivationMode::SharedProcess;
        app2.ServiceGroupMembers.push_back(defaultMember);
        defaultService2.DefaultService = app2;
        
        app3.ServiceTypeName = L"StatefulService";
        app3.IsStateful = true;
        app3.IsServiceGroup = false;
        app3.Partition.Scheme = PartitionSchemeDescription::Singleton;
        defaultService3.Name = L"DefaultServiceName3";
        defaultService3.ServiceDnsName = L"Default.Service.Name3";
        defaultService3.PackageActivationMode = ServicePackageActivationMode::ExclusiveProcess;
        defaultService3.DefaultService = app3;

        instance.DefaultServices.push_back(defaultService1);
        instance.DefaultServices.push_back(defaultService2);
        instance.DefaultServices.push_back(defaultService3);
    }

    void ServiceModelSerializerTest::validateApplicationInstance(ApplicationInstanceDescription & instance)
    {
        ApplicationPackageReference appReference = instance.ApplicationPackageReference;
        ServicePackageReference servicePack1 = instance.ServicePackageReferences[0];
        ServicePackageReference servicePack2 = instance.ServicePackageReferences[1];
        expect(instance.Version == 4) << fatal;
        expect(instance.NameUri == L"NewNameui") << fatal;
        expect(instance.ApplicationId == L"AppInstanceId") << fatal;
        expect(instance.ApplicationTypeName == L"AppTypeName") << fatal;
        expect(instance.ApplicationTypeVersion == L"AppTypeVer") << fatal;
        expect(appReference.RolloutVersionValue == RolloutVersion(44, 44)) << fatal;
        expect(servicePack1.Name == L"ServicePack1") << fatal;
        expect(servicePack2.Name == L"ServicePack2") << fatal;
        expect(servicePack1.RolloutVersionValue == RolloutVersion(1, 0)) << fatal;
        expect(servicePack2.RolloutVersionValue == RolloutVersion(5, 6)) << fatal;

        ApplicationServiceDescription statelessService = instance.ServiceTemplates[0];
        ServiceLoadMetricDescription loadMetric = statelessService.LoadMetrics[0];
        ServiceCorrelationDescription correlation = statelessService.ServiceCorrelations[0];

        expect(statelessService.IsServiceGroup == false) << fatal;
        expect(statelessService.IsStateful == false) << fatal;
        expect(statelessService.ServiceTypeName == L"StatelessServiceName") << fatal;
        expect(statelessService.DefaultMoveCost == FABRIC_MOVE_COST_HIGH) << fatal;
        expect(statelessService.InstanceCount == 4) << fatal;
        expect(statelessService.Partition.Scheme == PartitionSchemeDescription::UniformInt64Range) << fatal;
        expect(statelessService.Partition.PartitionCount == 7) << fatal;
        expect(statelessService.Partition.LowKey == 11) << fatal;
        expect(statelessService.Partition.HighKey == 111) << fatal;
        expect(loadMetric.Name == L"SecondLoadMetric") << fatal;
        expect(loadMetric.PrimaryDefaultLoad == 5) << fatal;
        expect(loadMetric.SecondaryDefaultLoad == 6) << fatal;
        expect(loadMetric.Weight == WeightType::High) << fatal;
        expect(statelessService.PlacementConstraints == L"PlacementConstraintsForStatelessService") << fatal;
        expect(correlation.ServiceName == L"CorrelatedToXService") << fatal;
        expect(correlation.Scheme == ServiceCorrelationScheme::AlignedAffinity) << fatal;

        ApplicationServiceDescription statefulGroupService = instance.ServiceTemplates[1];
        ServicePlacementPolicyDescription servicePlacement = statefulGroupService.ServicePlacementPolicies[0];
        ServiceGroupMemberDescription serviceMember = statefulGroupService.ServiceGroupMembers[0];

        expect(statefulGroupService.IsServiceGroup == true) << fatal;
        expect(statefulGroupService.IsStateful == true) << fatal;
        expect(statefulGroupService.ServiceTypeName == L"StatefulServiceGroupName") << fatal;
        expect(statefulGroupService.DefaultMoveCost == FABRIC_MOVE_COST_MEDIUM) << fatal;
        expect(statefulGroupService.TargetReplicaSetSize == 4) << fatal;
        expect(statefulGroupService.MinReplicaSetSize == 3) << fatal;
        expect(statefulGroupService.ReplicaRestartWaitDuration == TimeSpan::FromSeconds(1)) << fatal;
        expect(statefulGroupService.QuorumLossWaitDuration == TimeSpan::FromSeconds(2)) << fatal;
        expect(statefulGroupService.StandByReplicaKeepDuration == TimeSpan::FromSeconds(3)) << fatal;
        expect(statefulGroupService.Partition.Scheme == PartitionSchemeDescription::Named) << fatal;
        expect(statefulGroupService.Partition.PartitionNames[0] == L"PartitionName") << fatal;
        expect(servicePlacement.domainName_ == L"MyDomainName") << fatal;
        expect(servicePlacement.type_ == FABRIC_PLACEMENT_POLICY_TYPE::FABRIC_PLACEMENT_POLICY_PREFERRED_PRIMARY_DOMAIN) << fatal;
        expect(serviceMember.ServiceTypeName == L"TypeName") << fatal;
        expect(serviceMember.MemberName == L"memberName") << fatal;

        DefaultServiceDescription defaultService1 = instance.DefaultServices[0];
        ApplicationServiceDescription app1 = defaultService1.DefaultService;
        DefaultServiceDescription defaultService2 = instance.DefaultServices[1];
        ApplicationServiceDescription app2 = defaultService2.DefaultService;
        ServiceGroupMemberDescription defaultMember = app2.ServiceGroupMembers[0];
        DefaultServiceDescription defaultService3 = instance.DefaultServices[2];
        ApplicationServiceDescription app3 = defaultService3.DefaultService;

        expect(app1.ServiceTypeName == L"StatefulService") << fatal;
        expect(app1.IsStateful == true) << fatal;
        expect(app1.IsServiceGroup == false) << fatal;
        expect(app1.Partition.Scheme == PartitionSchemeDescription::Singleton) << fatal;
        expect(defaultService1.Name == L"DefaultServiceName1") << fatal;
        expect(defaultService1.PackageActivationMode == ServicePackageActivationMode::Enum::SharedProcess) << fatal;

        expect(app2.IsStateful == false) << fatal;
        expect(app2.IsServiceGroup == true) << fatal;
        expect(app2.ServiceTypeName == L"ServiceName") << fatal;
        expect(app2.InstanceCount == 4) << fatal;
        expect(app2.Partition.Scheme == PartitionSchemeDescription::Singleton) << fatal;
        expect(defaultMember.MemberName == L"DefaultMemberName") << fatal;
        expect(defaultMember.ServiceTypeName == L"DefaultServiceName") << fatal;
        expect(defaultService2.Name == L"DefaultServiceName2") << fatal;
        expect(defaultService2.PackageActivationMode == ServicePackageActivationMode::Enum::SharedProcess) << fatal;

        expect(app3.ServiceTypeName == L"StatefulService") << fatal;
        expect(app3.IsStateful == true) << fatal;
        expect(app3.IsServiceGroup == false) << fatal;
        expect(app3.Partition.Scheme == PartitionSchemeDescription::Singleton) << fatal;
        expect(defaultService3.Name == L"DefaultServiceName3") << fatal;
        expect(defaultService3.ServiceDnsName == L"Default.Service.Name3") << fatal;
        expect(defaultService3.PackageActivationMode == ServicePackageActivationMode::Enum::ExclusiveProcess) << fatal;
    }

    namespace ServiceModelSerializerTestSuite
    {
    struct Cases : ServiceModelSerializerTest
    {
        void ApplicationTypeContinuationTokenRoundTrip();
        void PagingArgumentsPreserveLimitsAndContinuation();
        void ImageStorePreservesLargeCountsAndSizes();
        void HealthStatisticsPreserveEntityCounts();
        void UpgradeProgressJsonToPublicApi();
        void ApplicationHealthPolicyJsonRoundTrip();
        void NestedHealthFiltersPreserveDefaultSelection();
        void ClusterHealthQueryPreservesPublicFilters();
        void NodeHealthQueryRequiresName();
        void HealthChunkPreservesTotalCount();
        void ReplicaHealthStatePublicRoundTrip();
        void HealthSequenceStreamRoundTrip();
        void ReplicatorQueueStatusRoundTrip();
        void NodeHealthEvaluationRoundTrip();
        void FaultAnalysisNamedPartitionRoundTrip();
        void NodeStopTransitionPublicRoundTrip();
        void ChaosContextPublicRoundTrip();
        void ResourceMeasurementMapRoundTrip();
        void ResourcePolicyPreservesUnsignedLimits();
        void ContainerHealthEventRoundTrip();
        void ChaosStoppedEventRoundTrip();
        void ServiceManifestSanity();
        void ServiceManifestAllServiceTypes();
        void ServiceManifestManyCodeConfigData();
        void ServiceManifestDiagnostics();
        void ServiceManifestResoruces();
        void ApplicationManifestSanity();
        void ApplicationManifestManyServices();
        void ApplicationManifestParam();
        void ApplicationManifestPolicies();
        void ApplicationManifestDiagnostics();
        void ApplicationManifestCertificates();
        void ApplicationManifestPrincipals();
        void ServicePackageSanity();
        void ServicePackageConfigData();
        void ApplicationPackageTest();
        void ApplicationInstanceTest();
    };

    void Cases::ApplicationTypeContinuationTokenRoundTrip()
    {
        ApplicationTypeQueryResult result(
            L"App+Type", L"1.0+build", {}, ApplicationTypeStatus::Available, L"");
        ApplicationTypeQueryContinuationToken token;
        expect(Parser::ParseContinuationToken(result.CreateContinuationToken(), token).IsSuccess()) << fatal;
        expect(token.ApplicationTypeName == L"App+Type");
        expect(token.ApplicationTypeVersion == L"1.0+build");
    }

    void Cases::PagingArgumentsPreserveLimitsAndContinuation()
    {
        FABRIC_QUERY_PAGING_DESCRIPTION input{};
        input.ContinuationToken = L"node+partition";
        input.MaxResults = 27;
        QueryPagingDescription paging;
        expect(paging.FromPublicApi(input).IsSuccess()) << fatal;
        QueryArgumentMap arguments;
        paging.SetQueryArguments(arguments);
        QueryPagingDescription restored;
        expect(restored.GetFromArgumentMap(arguments).IsSuccess()) << fatal;
        expect(restored.ContinuationToken == input.ContinuationToken);
        expect(restored.MaxResults == input.MaxResults);

        QueryArgumentMap invalid;
        invalid.Insert(Query::QueryResourceProperties::QueryMetadata::MaxResults, L"0");
        expect(restored.GetFromArgumentMap(invalid).IsError(ErrorCodeValue::InvalidArgument));
    }

    void Cases::ImageStorePreservesLargeCountsAndSizes()
    {
        constexpr auto count = std::numeric_limits<std::uint64_t>::max();
        Management::FileStoreService::StoreFolderInfo folder(L"app/packages", count);
        std::wstring json;
        expect(opensf::serialize_json(folder, json).IsSuccess()) << fatal;
        Management::FileStoreService::StoreFolderInfo restored;
        expect(opensf::deserialize_json(restored, json).IsSuccess()) << fatal;
        expect(restored.FileCount == count) << fatal;
        ScopedHeap heap;
        FABRIC_IMAGE_STORE_FOLDER_INFO_QUERY_RESULT_ITEM value{};
        restored.ToPublicApi(heap, value);
        expect(std::wstring(value.StoreRelativePath) == L"app/packages");
        expect(std::wstring(value.FileCount) == L"18446744073709551615");

        Management::FileStoreService::StoreFileInfo file(
            L"app/packages/data", Management::FileStoreService::StoreFileVersion(), 8589934593ULL, DateTime::Now());
        FABRIC_IMAGE_STORE_FILE_INFO_QUERY_RESULT_ITEM fileValue{};
        file.ToPublicApi(heap, fileValue);
        expect(std::wstring(fileValue.FileSize) == L"8589934593");
    }

    void Cases::HealthStatisticsPreserveEntityCounts()
    {
        using namespace Management::HealthManager;
        HealthStatistics stats;
        stats.Add(EntityKind::Node, FABRIC_HEALTH_STATE_OK);
        stats.Add(EntityKind::Service, FABRIC_HEALTH_STATE_WARNING);
        stats.Add(EntityKind::Node, FABRIC_HEALTH_STATE_ERROR);
        stats.Add(EntityKind::Node, HealthStateCount(0x80000000u, 0, 0));

        ScopedHeap heap;
        FABRIC_HEALTH_STATISTICS value{};
        expect(stats.ToPublicApi(heap, value).IsSuccess()) << fatal;
        HealthStatistics restored;
        expect(restored.FromPublicApi(&value).IsSuccess()) << fatal;
        auto counts = restored.GetHealthCountMap();
        expect(counts.size() == 2u) << fatal;
        expect(counts.at(EntityKind::Node).OkCount == 0x80000001u);
        expect(counts.at(EntityKind::Node).ErrorCount == 1u);
        expect(counts.at(EntityKind::Service).WarningCount == 1u);
    }

    void Cases::UpgradeProgressJsonToPublicApi()
    {
        std::vector<Reliability::NodeUpgradeProgress> nodes;
        nodes.emplace_back(Federation::NodeId::MinNodeId, L"node0", Reliability::NodeUpgradePhase::Upgrading);
        Reliability::UpgradeDomainProgress progress(L"UD0", nodes);
        std::wstring json;
        expect(opensf::serialize_json(progress, json).IsSuccess()) << fatal;
        Reliability::UpgradeDomainProgress restored;
        expect(Reliability::UpgradeDomainProgress::FromString(json, restored).IsSuccess()) << fatal;
        ScopedHeap heap;
        FABRIC_UPGRADE_DOMAIN_PROGRESS value{};
        restored.ToPublicApi(heap, value);
        expect(std::wstring(value.UpgradeDomainName) == L"UD0");
        expect(value.NodeProgressList != nullptr) << fatal;
        expect(value.NodeProgressList->Count == 1u) << fatal;
        expect(std::wstring(value.NodeProgressList->Items[0].NodeName) == L"node0");
        expect(value.NodeProgressList->Items[0].UpgradePhase == FABRIC_NODE_UPGRADE_PHASE_UPGRADING);
    }

    void Cases::ApplicationHealthPolicyJsonRoundTrip()
    {
        ApplicationHealthPolicy policy;
        policy.ConsiderWarningAsError = true;
        policy.DefaultServiceTypeHealthPolicy = ServiceTypeHealthPolicy(11, 12, 13);
        policy.ServiceTypeHealthPolicies.emplace(L"Worker", ServiceTypeHealthPolicy(21, 22, 23));

        ApplicationHealthPolicy restored;
        expect(ApplicationHealthPolicy::FromString(policy.ToString(), restored).IsSuccess()) << fatal;
        expect(restored.ConsiderWarningAsError);
        expect(restored.GetServiceTypeHealthPolicy(L"Other") == policy.DefaultServiceTypeHealthPolicy);
        expect(restored.GetServiceTypeHealthPolicy(L"Worker") == ServiceTypeHealthPolicy(21, 22, 23));
        expect(!ApplicationHealthPolicy::FromString(L"{", restored).IsSuccess());
    }

    void Cases::NestedHealthFiltersPreserveDefaultSelection()
    {
        ApplicationHealthStatesFilter query;
        ApplicationHealthStateFilter chunk;
        expect(query.IsRespected(FABRIC_HEALTH_STATE_OK));
        expect(!chunk.IsRespected(FABRIC_HEALTH_STATE_OK));

        ServiceHealthStateFilter service(FABRIC_HEALTH_STATE_FILTER_ERROR);
        service.ServiceNameFilter = L"fabric:/app/service";
        chunk.AddServiceHealthStateFilter(std::move(service));

        ApplicationHealthStateFilter restored;
        expect(ApplicationHealthStateFilter::FromJsonString(chunk.ToJsonString(), restored).IsSuccess()) << fatal;
        expect(restored.IsRespected(FABRIC_HEALTH_STATE_OK));
        expect(restored.ServiceFilters.size() == 1u) << fatal;
        auto const & child = restored.ServiceFilters.front();
        expect(child.ServiceNameFilter == L"fabric:/app/service");
        expect(child.IsRespected(FABRIC_HEALTH_STATE_ERROR));
        expect(!child.IsRespected(FABRIC_HEALTH_STATE_WARNING));

        FABRIC_NODE_HEALTH_STATE_FILTER input{0x80000000u | FABRIC_HEALTH_STATE_FILTER_WARNING, L"node-1", nullptr};
        NodeHealthStateFilter node;
        expect(node.FromPublicApi(input).IsSuccess()) << fatal;
        expect(node.IsRespected(FABRIC_HEALTH_STATE_WARNING));
        expect(!node.IsRespected(FABRIC_HEALTH_STATE_ERROR));
        ScopedHeap heap;
        FABRIC_NODE_HEALTH_STATE_FILTER output{};
        expect(node.ToPublicApi(heap, output).IsSuccess()) << fatal;
        expect(output.HealthStateFilter == input.HealthStateFilter);
        expect(std::wstring(output.NodeNameFilter) == L"node-1");
    }

    void Cases::ClusterHealthQueryPreservesPublicFilters()
    {
        FABRIC_HEALTH_EVENTS_FILTER events{
            FABRIC_HEALTH_STATE_FILTER_WARNING | FABRIC_HEALTH_STATE_FILTER_ERROR, nullptr};
        FABRIC_CLUSTER_HEALTH_STATISTICS_FILTER stats{false, true, nullptr};
        FABRIC_CLUSTER_HEALTH_QUERY_DESCRIPTION_EX1 extension{&stats, nullptr};
        FABRIC_CLUSTER_HEALTH_QUERY_DESCRIPTION input{};
        input.EventsFilter = &events;
        input.Reserved = &extension;

        ClusterHealthQueryDescription query;
        expect(query.FromPublicApi(input).IsSuccess()) << fatal;
        expect(query.EventsFilter != nullptr) << fatal;
        expect(query.StatisticsFilter != nullptr) << fatal;
        expect(!query.StatisticsFilter->ExcludeHealthStatistics);
        expect(query.StatisticsFilter->IncludeSystemApplicationHealthStatistics);

        HealthEventsFilter restored;
        expect(HealthEventsFilter::FromString(query.EventsFilter->ToString(), restored).IsSuccess()) << fatal;
        expect(!restored.IsRespected(FABRIC_HEALTH_STATE_OK));
        expect(restored.IsRespected(FABRIC_HEALTH_STATE_WARNING));
        expect(restored.IsRespected(FABRIC_HEALTH_STATE_ERROR));
    }

    void Cases::NodeHealthQueryRequiresName()
    {
        FABRIC_NODE_HEALTH_QUERY_DESCRIPTION input{};
        NodeHealthQueryDescription query;
        expect(query.FromPublicApi(input).IsError(ErrorCodeValue::ArgumentNull));
        input.NodeName = L"node1";
        expect(query.FromPublicApi(input).IsSuccess()) << fatal;
        expect(query.NodeName == L"node1");
    }

    void Cases::HealthChunkPreservesTotalCount()
    {
        std::vector<NodeHealthStateChunk> nodes;
        nodes.emplace_back(L"node-1", FABRIC_HEALTH_STATE_WARNING);
        NodeHealthStateChunkList input(3, std::move(nodes));
        std::vector<std::byte> buffer;
        expect(FabricSerializer::Serialize(&input, buffer).IsSuccess()) << fatal;
        NodeHealthStateChunkList restored;
        expect(FabricSerializer::Deserialize(restored, buffer).IsSuccess()) << fatal;
        expect(restored.TotalCount == 3u);
        expect(restored.Count == 1u) << fatal;
        expect(restored.Items.front().NodeName == L"node-1");
        expect(restored.Items.front().HealthState == FABRIC_HEALTH_STATE_WARNING);

        std::vector<ApplicationHealthStateChunk> apps;
        apps.emplace_back(L"fabric:/app", L"AppType", FABRIC_HEALTH_STATE_OK,
            ServiceHealthStateChunkList{}, DeployedApplicationHealthStateChunkList{});
        ClusterHealthChunk cluster(FABRIC_HEALTH_STATE_WARNING, std::move(restored),
            ApplicationHealthStateChunkList(1, std::move(apps)));
        ScopedHeap heap;
        FABRIC_CLUSTER_HEALTH_CHUNK output{};
        expect(cluster.ToPublicApi(heap, output).IsSuccess()) << fatal;
        expect(output.NodeHealthStateChunks != nullptr) << fatal;
        expect(output.NodeHealthStateChunks->Count == 1u);
        expect(output.NodeHealthStateChunks->TotalCount == 3u);

        ClusterHealthChunk roundTrip;
        expect(roundTrip.FromPublicApi(output).IsSuccess()) << fatal;
        expect(roundTrip.NodeHealthStateChunks.TotalCount == 3u);
        expect(roundTrip.NodeHealthStateChunks.Count == 1u) << fatal;
        expect(roundTrip.NodeHealthStateChunks.Items.front().NodeName == L"node-1");
        expect(roundTrip.ApplicationHealthStateChunks.Count == 1u) << fatal;
        expect(roundTrip.ApplicationHealthStateChunks.Items.front().ApplicationTypeName == L"AppType");
    }

    void Cases::ReplicaHealthStatePublicRoundTrip()
    {
        auto partition = Guid::NewGuid();
        constexpr FABRIC_REPLICA_ID id = 0x100000001LL;
        for (auto kind : {FABRIC_SERVICE_KIND_STATEFUL, FABRIC_SERVICE_KIND_STATELESS})
        {
            ReplicaAggregatedHealthState input(kind, partition, id, FABRIC_HEALTH_STATE_ERROR);
            ScopedHeap heap;
            FABRIC_REPLICA_HEALTH_STATE output{};
            expect(input.ToPublicApi(heap, output).IsSuccess()) << fatal;
            expect(output.Value != nullptr) << fatal;
            ReplicaAggregatedHealthState restored;
            expect(restored.FromPublicApi(output).IsSuccess()) << fatal;
            expect(restored.Kind == kind);
            expect(restored.PartitionId == partition);
            expect(restored.ReplicaId == id);
            expect(restored.AggregatedHealthState == FABRIC_HEALTH_STATE_ERROR);
        }
    }

    void Cases::HealthSequenceStreamRoundTrip()
    {
        using Management::HealthManager::SequenceStreamInformation;
        constexpr FABRIC_INSTANCE_ID instance = 0x100000001LL;
        SequenceStreamInformation update(FABRIC_HEALTH_REPORT_KIND_NODE, L"source", instance);
        std::vector<std::byte> buffer;
        expect(FabricSerializer::Serialize(&update, buffer).IsSuccess()) << fatal;
        SequenceStreamInformation restored;
        expect(FabricSerializer::Deserialize(restored, buffer).IsSuccess()) << fatal;
        expect(restored.IsForInstanceUpdate());
        expect(restored.Instance == instance);
        expect(restored.FromLsn == FABRIC_INVALID_SEQUENCE_NUMBER);
        expect(restored.UpToLsn == FABRIC_INVALID_SEQUENCE_NUMBER);
        expect(restored.InvalidateLsn == FABRIC_INVALID_SEQUENCE_NUMBER);

        SequenceStreamInformation range(FABRIC_HEALTH_REPORT_KIND_NODE, L"source", instance, 0, 1, 1, 0);
        expect(!range.IsForInstanceUpdate());
    }

    void Cases::ReplicatorQueueStatusRoundTrip()
    {
        FABRIC_REPLICATOR_QUEUE_STATUS input{};
        input.QueueUtilizationPercentage = 73;
        input.QueueMemorySize = 0x100000001LL;
        input.FirstSequenceNumber = FABRIC_INVALID_SEQUENCE_NUMBER;
        input.CompletedSequenceNumber = 0x100000002LL;
        input.CommittedSequenceNumber = 0x100000003LL;
        input.LastSequenceNumber = 0x100000004LL;
        ReplicatorQueueStatus queue;
        expect(queue.FromPublicApi(input).IsSuccess()) << fatal;
        std::vector<std::byte> bytes;
        expect(FabricSerializer::Serialize(&queue, bytes).IsSuccess()) << fatal;
        ReplicatorQueueStatus restored;
        expect(FabricSerializer::Deserialize(restored, bytes).IsSuccess()) << fatal;
        ScopedHeap heap;
        FABRIC_REPLICATOR_QUEUE_STATUS output{};
        expect(restored.ToPublicApi(heap, output).IsSuccess()) << fatal;
        expect(output.QueueUtilizationPercentage == input.QueueUtilizationPercentage);
        expect(output.QueueMemorySize == input.QueueMemorySize);
        expect(output.FirstSequenceNumber == input.FirstSequenceNumber);
        expect(output.CompletedSequenceNumber == input.CompletedSequenceNumber);
        expect(output.CommittedSequenceNumber == input.CommittedSequenceNumber);
        expect(output.LastSequenceNumber == input.LastSequenceNumber);
    }

    void Cases::NodeHealthEvaluationRoundTrip()
    {
        HealthEvaluation input(std::make_shared<NodeHealthEvaluation>(
            L"node-1", FABRIC_HEALTH_STATE_ERROR, HealthEvaluationList{}));
        std::vector<std::byte> buffer;
        expect(FabricSerializer::Serialize(&input, buffer).IsSuccess()) << fatal;
        HealthEvaluation restored;
        expect(FabricSerializer::Deserialize(restored, buffer).IsSuccess()) << fatal;
        ScopedHeap heap;
        FABRIC_HEALTH_EVALUATION output{};
        expect(restored.ToPublicApi(heap, output).IsSuccess()) << fatal;
        expect(output.Kind == FABRIC_HEALTH_EVALUATION_KIND_NODE && output.Value != nullptr) << fatal;
        auto node = static_cast<FABRIC_NODE_HEALTH_EVALUATION const *>(output.Value);
        expect(node->NodeName != nullptr) << fatal;
        expect(std::wstring(node->NodeName) == L"node-1");
        expect(node->AggregatedHealthState == FABRIC_HEALTH_STATE_ERROR);

        HealthEvaluationList children;
        children.push_back(std::move(restored));
        NodesHealthEvaluation nodes(FABRIC_HEALTH_STATE_ERROR, std::move(children), 500u, 15);
        nodes.GenerateDescription();
        FABRIC_HEALTH_EVALUATION group{};
        expect(nodes.ToPublicApi(heap, group).IsSuccess()) << fatal;
        HealthEvaluation roundTrip;
        expect(roundTrip.FromPublicApi(group).IsSuccess()) << fatal;
        FABRIC_HEALTH_EVALUATION nested{};
        expect(roundTrip.ToPublicApi(heap, nested).IsSuccess()) << fatal;
        expect(nested.Kind == FABRIC_HEALTH_EVALUATION_KIND_NODES && nested.Value != nullptr) << fatal;
        auto result = static_cast<FABRIC_NODES_HEALTH_EVALUATION const *>(nested.Value);
        expect(result->TotalCount == 500u && result->MaxPercentUnhealthyNodes == 15);
        expect(result->UnhealthyEvaluations != nullptr) << fatal;
        expect(result->UnhealthyEvaluations->Count == 1u && result->UnhealthyEvaluations->Items != nullptr) << fatal;
        expect(result->UnhealthyEvaluations->Items[0].Kind == FABRIC_HEALTH_EVALUATION_KIND_NODE);
    }

    void Cases::FaultAnalysisNamedPartitionRoundTrip()
    {
        using Management::FaultAnalysisService::InvokeDataLossDescription;
        FABRIC_PARTITION_SELECTOR selector{};
        selector.ServiceName = L"fabric:/app/service";
        selector.PartitionSelectorType = FABRIC_PARTITION_SELECTOR_TYPE_NAMED;
        selector.PartitionKey = L"blue";
        FABRIC_START_PARTITION_DATA_LOSS_DESCRIPTION input{};
        input.OperationId = Guid::NewGuid().AsGUID();
        input.PartitionSelector = &selector;
        input.DataLossMode = FABRIC_DATA_LOSS_MODE_PARTIAL;

        InvokeDataLossDescription description;
        expect(description.FromPublicApi(input).IsSuccess()) << fatal;
        std::vector<std::byte> buffer;
        expect(FabricSerializer::Serialize(&description, buffer).IsSuccess()) << fatal;
        InvokeDataLossDescription restored;
        expect(FabricSerializer::Deserialize(restored, buffer).IsSuccess()) << fatal;
        expect(restored.Selector) << fatal;

        ScopedHeap heap;
        FABRIC_START_PARTITION_DATA_LOSS_DESCRIPTION output{};
        restored.ToPublicApi(heap, output);
        expect(Guid(output.OperationId) == Guid(input.OperationId));
        expect(output.DataLossMode == input.DataLossMode);
        expect(output.PartitionSelector != nullptr) << fatal;
        expect(output.PartitionSelector->PartitionSelectorType == selector.PartitionSelectorType);
        expect(output.PartitionSelector->ServiceName != nullptr) << fatal;
        expect(output.PartitionSelector->PartitionKey != nullptr) << fatal;
        expect(std::wstring(output.PartitionSelector->ServiceName) == selector.ServiceName);
        expect(std::wstring(output.PartitionSelector->PartitionKey) == selector.PartitionKey);
    }

    void Cases::NodeStopTransitionPublicRoundTrip()
    {
        using Management::FaultAnalysisService::StartNodeTransitionDescription;
        FABRIC_NODE_STOP_DESCRIPTION stop{};
        stop.OperationId = Guid::NewGuid().AsGUID();
        stop.NodeInstanceId = 0x100000001ULL;
        stop.StopDurationInSeconds = 0x80000001u;
        FABRIC_NODE_TRANSITION_DESCRIPTION input{FABRIC_NODE_TRANSITION_TYPE_STOP, &stop};
        StartNodeTransitionDescription transition;
        expect(transition.FromPublicApi(input).IsError(ErrorCodeValue::InvalidNameUri));

        stop.NodeName = L"node-1";
        expect(transition.FromPublicApi(input).IsSuccess()) << fatal;
        ScopedHeap heap;
        FABRIC_NODE_TRANSITION_DESCRIPTION output{};
        transition.ToPublicApi(heap, output);
        expect(output.NodeTransitionType == input.NodeTransitionType && output.Value != nullptr) << fatal;
        auto restored = static_cast<FABRIC_NODE_STOP_DESCRIPTION const *>(output.Value);
        expect(Guid(restored->OperationId) == Guid(stop.OperationId));
        expect(restored->NodeName != nullptr) << fatal;
        expect(std::wstring(restored->NodeName) == stop.NodeName);
        expect(restored->NodeInstanceId == stop.NodeInstanceId);
        expect(restored->StopDurationInSeconds == stop.StopDurationInSeconds);
    }

    void Cases::ChaosContextPublicRoundTrip()
    {
        using Management::FaultAnalysisService::EventContextMap;
        using Management::FaultAnalysisService::FASResource;
        FABRIC_EVENT_CONTEXT_MAP_ITEM item{};
        item.Key = L"run";
        FABRIC_EVENT_CONTEXT_MAP input{1, &item};
        EventContextMap context;
        auto error = context.FromPublicApi(input);
        expect(error.IsError(ErrorCodeValue::InvalidArgument));
        expect(error.Message == FASResource::GetResources().ChaosContextNullKeyOrValue);

        item.Value = L"nightly";
        expect(context.FromPublicApi(input).IsSuccess()) << fatal;
        ScopedHeap heap;
        FABRIC_EVENT_CONTEXT_MAP output{};
        expect(context.ToPublicApi(heap, output).IsSuccess()) << fatal;
        expect(output.Count == 1u && output.Items != nullptr) << fatal;
        expect(output.Items[0].Key != nullptr && output.Items[0].Value != nullptr) << fatal;
        expect(std::wstring(output.Items[0].Key) == item.Key);
        expect(std::wstring(output.Items[0].Value) == item.Value);
    }

    void Cases::ResourcePolicyPreservesUnsignedLimits()
    {
        ResourceGovernancePolicyDescription policy;
        policy.MemoryInMB = 0x80000001u;
        policy.NanoCpus = 0x100000002ULL;
        policy.DiskQuotaInMB = 0x80000003u;
        policy.KernelMemoryInMB = 0x80000004u;
        policy.ShmSizeInMB = 0x80000005u;
        ScopedHeap heap;
        FABRIC_RESOURCE_GOVERNANCE_POLICY_DESCRIPTION output{};
        expect(policy.ToPublicApi(heap, output).IsSuccess()) << fatal;
        expect(output.MemoryInMB == policy.MemoryInMB);
        expect(output.NanoCpus == policy.NanoCpus);
        expect(output.Reserved != nullptr) << fatal;
        auto extension = static_cast<FABRIC_RESOURCE_GOVERNANCE_POLICY_DESCRIPTION_EX1 const *>(output.Reserved);
        expect(extension->DiskQuotaInMB == policy.DiskQuotaInMB);
        expect(extension->KernelMemoryInMB == policy.KernelMemoryInMB);
        expect(extension->ShmSizeInMB == policy.ShmSizeInMB);
    }

    void Cases::ResourceMeasurementMapRoundTrip()
    {
        using namespace Management::ResourceMonitor;
        auto now = DateTime::Now();
        ResourceMeasurementResponse input({{L"host", ResourceMeasurement(4096, 12345, now)}});
        std::vector<std::byte> buffer;
        expect(FabricSerializer::Serialize(&input, buffer).IsSuccess()) << fatal;
        ResourceMeasurementResponse restored;
        expect(FabricSerializer::Deserialize(restored, buffer).IsSuccess()) << fatal;
        auto entry = restored.Measurements.find(L"host");
        expect(entry != restored.Measurements.end()) << fatal;
        expect(entry->second.MemoryUsage == 4096u);
        expect(entry->second.TotalCpuTime == 12345u);
        expect(entry->second.TimeRead == now);
    }

    void Cases::ContainerHealthEventRoundTrip()
    {
        FABRIC_CONTAINER_EVENT_DESCRIPTION input{};
        input.EventType = FABRIC_CONTAINER_EVENT_TYPE_HEALTH;
        input.ContainerId = L"container-id";
        input.ContainerName = L"web";
        input.IsHealthy = true;
        Hosting2::ContainerEventDescription event;
        expect(event.FromPublicApi(input).IsSuccess()) << fatal;
        std::vector<std::byte> buffer;
        expect(FabricSerializer::Serialize(&event, buffer).IsSuccess()) << fatal;
        Hosting2::ContainerEventDescription restored;
        expect(FabricSerializer::Deserialize(restored, buffer).IsSuccess()) << fatal;
        expect(restored.IsHealthEvent && restored.IsHealthy);
        expect(restored.ContainerName == input.ContainerName);
        expect(restored.ContainerId == input.ContainerId);
    }

    void Cases::ChaosStoppedEventRoundTrip()
    {
        using Management::FaultAnalysisService::ChaosEvent;
        FABRIC_STOPPED_EVENT stopped{};
        stopped.TimeStampUtc = Common::DateTimeInterop::ToFileTime(DateTime::Now());
        stopped.Reason = L"schedule finished";
        FABRIC_CHAOS_EVENT input{FABRIC_CHAOS_EVENT_KIND_STOPPED, &stopped};
        ChaosEvent event;
        expect(event.FromPublicApi(input).IsSuccess()) << fatal;

        std::vector<std::byte> buffer;
        expect(FabricSerializer::Serialize(&event, buffer).IsSuccess()) << fatal;
        ChaosEvent restored;
        expect(FabricSerializer::Deserialize(restored, buffer).IsSuccess()) << fatal;

        ScopedHeap heap;
        FABRIC_CHAOS_EVENT output{};
        expect(restored.ToPublicApi(heap, output).IsSuccess()) << fatal;
        expect(output.Kind == input.Kind && output.Value != nullptr) << fatal;
        auto result = static_cast<FABRIC_STOPPED_EVENT const *>(output.Value);
        expect(result->Reason != nullptr) << fatal;
        expect(std::wstring(result->Reason) == stopped.Reason);
        expect(Common::DateTimeInterop::FromFileTime(result->TimeStampUtc) == Common::DateTimeInterop::FromFileTime(stopped.TimeStampUtc));
    }

    void Cases::ServiceManifestSanity()
    {
        ServiceManifestDescription inputManifest;
        generateBaseServiceManifest(inputManifest);
        validateBaseServiceManifest(inputManifest);
        std::wstring fileName = L"SanityServiceManifest.xml";
        ErrorCode er = Serializer::WriteServiceManifest(fileName, inputManifest);
        expect(er.IsSuccess()) << fatal;
        ServiceManifestDescription outputManifest;
        er = Parser::ParseServiceManifest(fileName, outputManifest);
        expect(er.IsSuccess()) << fatal;
        validateBaseServiceManifest(outputManifest);
    }

    void Cases::ServiceManifestAllServiceTypes()
    {
        ServiceManifestDescription inputManifest;
        generateAllServiceType(inputManifest);
        validateAllServiceType(inputManifest);
        std::wstring fileName = L"AllServiceTypeServiceManifest.xml";
        ErrorCode er = Serializer::WriteServiceManifest(fileName, inputManifest);
        expect(er.IsSuccess()) << fatal;
        ServiceManifestDescription outputManifest;
        er = Parser::ParseServiceManifest(fileName, outputManifest);
        expect(er.IsSuccess()) << fatal;
        validateAllServiceType(outputManifest);
    }

    void Cases::ServiceManifestManyCodeConfigData()
    {
        ServiceManifestDescription inputManifest;
        generateManyCodeConfigData(inputManifest);
        validateManyCodeConfigData(inputManifest);
        std::wstring fileName = L"ManyCodeConfigDataServiceManifest.xml";
        ErrorCode er = Serializer::WriteServiceManifest(fileName, inputManifest);
        expect(er.IsSuccess()) << fatal;
        ServiceManifestDescription outputManifest;
        er = Parser::ParseServiceManifest(fileName, outputManifest);
        expect(er.IsSuccess()) << fatal;
        validateManyCodeConfigData(outputManifest);
    }

    void Cases::ServiceManifestDiagnostics()
    {
        ServiceManifestDescription inputManifest;
        generateServiceDiagnostics(inputManifest);
        validateServiceDiagnostics(inputManifest);
        std::wstring fileName = L"DiagnosticsServiceManifest.xml";
        ErrorCode er = Serializer::WriteServiceManifest(fileName, inputManifest);
        expect(er.IsSuccess()) << fatal;
        ServiceManifestDescription outputManifest;
        er = Parser::ParseServiceManifest(fileName, outputManifest);
        expect(er.IsSuccess()) << fatal;
        validateServiceDiagnostics(outputManifest);
    }
    
    void Cases::ServiceManifestResoruces()
    {
        ServiceManifestDescription inputManifest;
        generateServiceResources(inputManifest);
        validateServiceResources(inputManifest);
        std::wstring fileName = L"ResourcesServiceManifest.xml";
        ErrorCode er = Serializer::WriteServiceManifest(fileName, inputManifest);
        expect(er.IsSuccess()) << fatal;
        ServiceManifestDescription outputManifest;
        er = Parser::ParseServiceManifest(fileName, outputManifest);
        expect(er.IsSuccess()) << fatal;
        validateServiceResources(outputManifest);
    }

    void Cases::ApplicationManifestSanity()
    {
        ApplicationManifestDescription inputManifest;
        generateBaseApplicationManifest(inputManifest);
        validateBaseApplicationManifest(inputManifest);
        std::wstring fileName = L"BaseApplicationManifest.xml";
        ErrorCode er = Serializer::WriteApplicationManifest(fileName, inputManifest);
        expect(er.IsSuccess()) << fatal;
        ApplicationManifestDescription outputManifest;
        er = Parser::ParseApplicationManifest(fileName, outputManifest);
        Trace.WriteNoise(TestSource, "ParseApplicationPackage-ApplicationSanity={0}", er);
        expect(er.IsSuccess()) << fatal;
        validateBaseApplicationManifest(outputManifest);
    }

    void Cases::ApplicationManifestManyServices()
    {
        ApplicationManifestDescription inputManifest;
        generateApplicationServices(inputManifest);
        validateApplicationServices(inputManifest);
        std::wstring fileName = L"ServicesApplicationManifest.xml";
        ErrorCode er = Serializer::WriteApplicationManifest(fileName, inputManifest);
        Trace.WriteNoise(TestSource, "ParseApplicationManifest-ApplicationServices={0}", er);
        expect(er.IsSuccess()) << fatal;
        ApplicationManifestDescription outputManifest;
        er = Parser::ParseApplicationManifest(fileName, outputManifest);
        Trace.WriteNoise(TestSource, "ParseApplicationManifest-ApplicationServies={0}", er);
        expect(er.IsSuccess()) << fatal;
        validateApplicationServices(outputManifest);
    }

    void Cases::ApplicationManifestParam()
    {
        ApplicationManifestDescription inputManifest;
        generateParametersApplication(inputManifest);
        validateParametersApplication(inputManifest);
        std::wstring fileName = L"ParametersApplicationManifest.xml";
        ErrorCode er = Serializer::WriteApplicationManifest(fileName, inputManifest);
        expect(er.IsSuccess()) << fatal;
        ApplicationManifestDescription outputManifest;
        er = Parser::ParseApplicationManifest(fileName, outputManifest);
        Trace.WriteNoise(TestSource, "ParseApplicationManifest-ApplicationParam={0}", er);
        expect(er.IsSuccess()) << fatal;
        validateParametersApplication(outputManifest);
    }

    void Cases::ApplicationManifestPolicies()
    {
        ApplicationManifestDescription inputManifest;
        generatePoliciesApplication(inputManifest);
        validatePoliciesApplication(inputManifest);
        std::wstring fileName = L"PoliciesApplicationManifest.xml";
        ErrorCode er = Serializer::WriteApplicationManifest(fileName, inputManifest);
        Trace.WriteNoise(TestSource, "PoliciesApplicationManifest-ApplicationPolicies{0}", er);
        expect(er.IsSuccess()) << fatal;
        ApplicationManifestDescription outputManifest;
        er = Parser::ParseApplicationManifest(fileName, outputManifest);
        Trace.WriteNoise(TestSource, "PoliciesApplicationManifest-ApplicationPolicies{0}", er);
        expect(er.IsSuccess()) << fatal;
        validatePoliciesApplication(outputManifest);
    }

    void Cases::ApplicationManifestDiagnostics()
    {
        ApplicationManifestDescription inputManifest;
        generateDiagnosticsApplication(inputManifest);
        validateDiagnosticsApplication(inputManifest);
        std::wstring fileName = L"DiagnosticsApplicationManifest.xml";
        ErrorCode er = Serializer::WriteApplicationManifest(fileName, inputManifest);
        Trace.WriteNoise(TestSource, "DiagnosticsApplicationManifest-ApplicationPolicies{0}", er);
        expect(er.IsSuccess()) << fatal;
        ApplicationManifestDescription outputManifest;
        er = Parser::ParseApplicationManifest(fileName, outputManifest);
        Trace.WriteNoise(TestSource, "DiagnosticsApplicationManifest-ApplicationPolicies{0}", er);
        expect(er.IsSuccess()) << fatal;
        validateDiagnosticsApplication(outputManifest);
    }

    void Cases::ApplicationManifestCertificates()
    {
        ApplicationManifestDescription inputManifest;
        generateCertificatesApplication(inputManifest);
        validateCertificatesApplication(inputManifest);
        std::wstring fileName = L"CertificatesApplicationManifest.xml";
        ErrorCode er = Serializer::WriteApplicationManifest(fileName, inputManifest);
        Trace.WriteNoise(TestSource, "CertificatesApplicationManifest-ApplicationPolicies{0}", er);
        expect(er.IsSuccess()) << fatal;
        ApplicationManifestDescription outputManifest;
        er = Parser::ParseApplicationManifest(fileName, outputManifest);
        Trace.WriteNoise(TestSource, "CertificatesApplicationManifest-ApplicationPolicies{0}", er);
        expect(er.IsSuccess()) << fatal;
        validateCertificatesApplication(outputManifest);
    }

    void Cases::ApplicationManifestPrincipals()
    {
        ApplicationManifestDescription inputManifest;
        generatePrincipalsApplication(inputManifest);
        validatePrincipalsApplication(inputManifest);
        std::wstring fileName = L"PrincipalsApplicationManifest.xml";
        ErrorCode er = Serializer::WriteApplicationManifest(fileName, inputManifest);
        Trace.WriteNoise(TestSource, "PrincipalsApplicationManifest-ApplicationPolicies{0}", er);
        expect(er.IsSuccess()) << fatal;
        ApplicationManifestDescription outputManifest;
        er = Parser::ParseApplicationManifest(fileName, outputManifest);
        Trace.WriteNoise(TestSource, "PrincipalsApplicationManifest-ApplicationPolicies{0}", er);
        expect(er.IsSuccess()) << fatal;
        validatePrincipalsApplication(outputManifest);
    }

    void Cases::ServicePackageSanity()
    {
        ServicePackageDescription inputManifest;
        generateBaseServicePackage(inputManifest);
        validateBaseServicePackage(inputManifest);
        std::wstring fileName = L"BaseServicePackage.xml";
        ErrorCode er = Serializer::WriteServicePackage(fileName, inputManifest);
        Trace.WriteNoise(TestSource, "BaseServicePackage-ServicePackage{0}", er);
        expect(er.IsSuccess()) << fatal;
        ServicePackageDescription outputManifest;
        er = Parser::ParseServicePackage(fileName, outputManifest);
        Trace.WriteNoise(TestSource, "BaseServicePackage-ServicePackage{0}", er);
        expect(er.IsSuccess()) << fatal;
        validateBaseServicePackage(outputManifest);
    }

    void Cases::ServicePackageConfigData()
    {
        ServicePackageDescription inputManifest;
        generateConfigDataServicePackage(inputManifest);
        validateConfigDataServicePackage(inputManifest);
        std::wstring fileName = L"ConfigDataServicePackage.xml";
        ErrorCode er = Serializer::WriteServicePackage(fileName, inputManifest);
        Trace.WriteNoise(TestSource, "ConfigDataServicePackage-ServicePackage{0}", er);
        expect(er.IsSuccess()) << fatal;
        ServicePackageDescription outputManifest;
        er = Parser::ParseServicePackage(fileName, outputManifest);
        Trace.WriteNoise(TestSource, "ConfigDataServicePackage-ServicePackage{0}", er);
        expect(er.IsSuccess()) << fatal;
        validateConfigDataServicePackage(outputManifest);
    }

    void Cases::ApplicationPackageTest()
    {
        ApplicationPackageDescription inputManifest;
        generateApplicationPackage(inputManifest);
        validateApplicationPackage(inputManifest);
        std::wstring fileName = L"ApplicationPackage.xml";
        ErrorCode er = Serializer::WriteApplicationPackage(fileName, inputManifest);
        Trace.WriteNoise(TestSource, "ParseApplicationPackage-ApplicationPackage{0}", er);
        expect(er.IsSuccess()) << fatal;
        ApplicationPackageDescription outputManifest;
        er = Parser::ParseApplicationPackage(fileName, outputManifest);
        Trace.WriteNoise(TestSource, "ParseApplicationPackage-ApplicationPackage{0}", er);
        expect(er.IsSuccess()) << fatal;
        validateApplicationPackage(outputManifest);
    }

    void Cases::ApplicationInstanceTest()
    {
        ApplicationInstanceDescription inputManifest;
        generateApplicationInstance(inputManifest);
        validateApplicationInstance(inputManifest);
        std::wstring fileName = L"ApplicationInstance.xml";
        ErrorCode er = Serializer::WriteApplicationInstance(fileName, inputManifest);
        Trace.WriteNoise(TestSource, "ParseApplicationInstance-ApplicationInstance{0}", er);
        expect(er.IsSuccess()) << fatal;
        ApplicationInstanceDescription outputManifest;
        er = Parser::ParseApplicationInstance(fileName, outputManifest);
        Trace.WriteNoise(TestSource, "ParseApplicationInstance-ApplicationInstance{0}", er);
        expect(er.IsSuccess()) << fatal;
        validateApplicationInstance(outputManifest);
    }
    static const boost::ut::suite<"ServiceModelSerializerTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "ServiceModelSerializerTestSuite/ApplicationTypeContinuationTokenRoundTrip"_test = [] { Cases().ApplicationTypeContinuationTokenRoundTrip(); };
        "ServiceModelSerializerTestSuite/PagingArgumentsPreserveLimitsAndContinuation"_test = [] { Cases().PagingArgumentsPreserveLimitsAndContinuation(); };
        "ServiceModelSerializerTestSuite/ImageStorePreservesLargeCountsAndSizes"_test = [] { Cases().ImageStorePreservesLargeCountsAndSizes(); };
        "ServiceModelSerializerTestSuite/HealthStatisticsPreserveEntityCounts"_test = [] { Cases().HealthStatisticsPreserveEntityCounts(); };
        "ServiceModelSerializerTestSuite/UpgradeProgressJsonToPublicApi"_test = [] { Cases().UpgradeProgressJsonToPublicApi(); };
        "ServiceModelSerializerTestSuite/ApplicationHealthPolicyJsonRoundTrip"_test = [] { Cases().ApplicationHealthPolicyJsonRoundTrip(); };
        "ServiceModelSerializerTestSuite/NestedHealthFiltersPreserveDefaultSelection"_test = [] { Cases().NestedHealthFiltersPreserveDefaultSelection(); };
        "ServiceModelSerializerTestSuite/ClusterHealthQueryPreservesPublicFilters"_test = [] { Cases().ClusterHealthQueryPreservesPublicFilters(); };
        "ServiceModelSerializerTestSuite/NodeHealthQueryRequiresName"_test = [] { Cases().NodeHealthQueryRequiresName(); };
        "ServiceModelSerializerTestSuite/HealthChunkPreservesTotalCount"_test = [] { Cases().HealthChunkPreservesTotalCount(); };
        "ServiceModelSerializerTestSuite/ReplicaHealthStatePublicRoundTrip"_test = [] { Cases().ReplicaHealthStatePublicRoundTrip(); };
        "ServiceModelSerializerTestSuite/HealthSequenceStreamRoundTrip"_test = [] { Cases().HealthSequenceStreamRoundTrip(); };
        "ServiceModelSerializerTestSuite/ReplicatorQueueStatusRoundTrip"_test = [] { Cases().ReplicatorQueueStatusRoundTrip(); };
        "ServiceModelSerializerTestSuite/NodeHealthEvaluationRoundTrip"_test = [] { Cases().NodeHealthEvaluationRoundTrip(); };
        "ServiceModelSerializerTestSuite/FaultAnalysisNamedPartitionRoundTrip"_test = [] { Cases().FaultAnalysisNamedPartitionRoundTrip(); };
        "ServiceModelSerializerTestSuite/NodeStopTransitionPublicRoundTrip"_test = [] { Cases().NodeStopTransitionPublicRoundTrip(); };
        "ServiceModelSerializerTestSuite/ChaosContextPublicRoundTrip"_test = [] { Cases().ChaosContextPublicRoundTrip(); };
        "ServiceModelSerializerTestSuite/ResourceMeasurementMapRoundTrip"_test = [] { Cases().ResourceMeasurementMapRoundTrip(); };
        "ServiceModelSerializerTestSuite/ResourcePolicyPreservesUnsignedLimits"_test = [] { Cases().ResourcePolicyPreservesUnsignedLimits(); };
        "ServiceModelSerializerTestSuite/ContainerHealthEventRoundTrip"_test = [] { Cases().ContainerHealthEventRoundTrip(); };
        "ServiceModelSerializerTestSuite/ChaosStoppedEventRoundTrip"_test = [] { Cases().ChaosStoppedEventRoundTrip(); };
        "ServiceModelSerializerTestSuite/ServiceManifestSanity"_test = [] { Cases().ServiceManifestSanity(); };
        "ServiceModelSerializerTestSuite/ServiceManifestAllServiceTypes"_test = [] { Cases().ServiceManifestAllServiceTypes(); };
        "ServiceModelSerializerTestSuite/ServiceManifestManyCodeConfigData"_test = [] { Cases().ServiceManifestManyCodeConfigData(); };
        "ServiceModelSerializerTestSuite/ServiceManifestDiagnostics"_test = [] { Cases().ServiceManifestDiagnostics(); };
        "ServiceModelSerializerTestSuite/ServiceManifestResoruces"_test = [] { Cases().ServiceManifestResoruces(); };
        "ServiceModelSerializerTestSuite/ApplicationManifestSanity"_test = [] { Cases().ApplicationManifestSanity(); };
        "ServiceModelSerializerTestSuite/ApplicationManifestManyServices"_test = [] { Cases().ApplicationManifestManyServices(); };
        "ServiceModelSerializerTestSuite/ApplicationManifestParam"_test = [] { Cases().ApplicationManifestParam(); };
        "ServiceModelSerializerTestSuite/ApplicationManifestPolicies"_test = [] { Cases().ApplicationManifestPolicies(); };
        "ServiceModelSerializerTestSuite/ApplicationManifestDiagnostics"_test = [] { Cases().ApplicationManifestDiagnostics(); };
        "ServiceModelSerializerTestSuite/ApplicationManifestCertificates"_test = [] { Cases().ApplicationManifestCertificates(); };
        "ServiceModelSerializerTestSuite/ApplicationManifestPrincipals"_test = [] { Cases().ApplicationManifestPrincipals(); };
        "ServiceModelSerializerTestSuite/ServicePackageSanity"_test = [] { Cases().ServicePackageSanity(); };
        "ServiceModelSerializerTestSuite/ServicePackageConfigData"_test = [] { Cases().ServicePackageConfigData(); };
        "ServiceModelSerializerTestSuite/ApplicationPackageTest"_test = [] { Cases().ApplicationPackageTest(); };
        "ServiceModelSerializerTestSuite/ApplicationInstanceTest"_test = [] { Cases().ApplicationInstanceTest(); };
    };
    }
}


