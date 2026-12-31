// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Config.h"
#include "Common/ConfigSettings.h"
#include "Common/Directory.h"
#include "Common/Environment.h"
#include "Common/File.h"
#include "Common/Path.h"
#include "Common/ScopedHeap.h"
#include "ServiceModel/ManifestTypes.h"
#include "ServiceModel/DeploymentTypes.h"
#include "ServiceModel/Parser.h"

import std;
import boost.ut;
import opensf.fabrictypes;
import opensf.common.tracing;
import opensf.servicemodel.configstores;

using boost::ut::expect;
using boost::ut::fatal;

namespace ServiceModelTests
{
    using namespace Common;
    using namespace ServiceModel;
    using namespace Reliability;

    StringLiteral const TestSource("ServiceModelParserTest");

    class ServiceModelParserTest
    {
    protected:
        static std::wstring GetTestFilePath(std::wstring const & testFileName);
        static void ParseConfigSettings(std::wstring const & testFileName);
        static void ParseAndValidateTargetInformationFile(std::wstring const & fileName, bool expectValidCurrentInstallation, bool expectValidTargetInstallation);
        void ApplicationHealthPolicyTestInternal(std::wstring const & testFileName, ApplicationHealthPolicy const & expectedPolicy);
        void ApplicationPoliciesTestInternal(std::wstring const & testFileName, ApplicationPoliciesDescription const & appPoliciesDescription);
    };

    namespace ServiceModelParserTestSuite
    {
    struct Cases : ServiceModelParserTest
    {
        void ApplicationHealthPolicyTest();
        void ApplicationPoliciesTest();
        void ServicePackageTest();
        void ServicePackageWithDiagnosticsTest();
        void ServiceManifestTest();
        void ServiceManifestWithServiceGroupTest();
        void ServiceManifestWithRunFrequencyAndConsoleRedirection();
        void ServiceManifestNegtiveTest();
        void ApplicationManifestTest();
        void ApplicationManifestTestWithContainerHostPolicies();
        void ApplicationManifestWithEmptyPolicyTest();
        void ApplicationInstanceTest();
        void ApplicationInstanceWithDefaultServiceGroupTest();
        void ApplicationPackageTest();
        void ApplicationPackageWithDiagnosticsTest();
        void ConfigSettingsBasicTest();
        void ConfigStoresLoadSettings();
        void TargetInformationFileTest();
    };

    void Cases::ApplicationHealthPolicyTest()
    {
        {
            // Test 1: ApplicationHealthPolicy is not specified, parse default
            ApplicationHealthPolicy expectedPolicy;
            this->ApplicationHealthPolicyTestInternal(
                GetTestFilePath(L"ApplicationPackage-HealthPolicy-1.1.0.xml"),
                expectedPolicy);
        }

        {
            // Test 2: Empty health policy element, should parse default
            ApplicationHealthPolicy expectedPolicy;
            this->ApplicationHealthPolicyTestInternal(
                GetTestFilePath(L"ApplicationPackage-HealthPolicy-2.1.0.xml"),
                expectedPolicy);
        }

        {
            // Test 3: ApplicationHealthPolicy specified, no ServiceTypeHealthPolicies
            ApplicationHealthPolicy expectedPolicy;
            expectedPolicy.ConsiderWarningAsError = true;
            expectedPolicy.MaxPercentUnhealthyDeployedApplications = 20;
            this->ApplicationHealthPolicyTestInternal(
                GetTestFilePath(L"ApplicationPackage-HealthPolicy-3.1.0.xml"),
                expectedPolicy);
        }

        {
            // Test 4: ApplicationHealthPolicy specified, non empty element
            ApplicationHealthPolicy expectedPolicy;
            expectedPolicy.ConsiderWarningAsError = true;
            expectedPolicy.MaxPercentUnhealthyDeployedApplications = 20;
            this->ApplicationHealthPolicyTestInternal(
                GetTestFilePath(L"ApplicationPackage-HealthPolicy-4.1.0.xml"),
                expectedPolicy);
        }

        {
            // Test 5: Default DefaultServiceTypeHealthPolicy, default ServiceTypeHealthPolicy
            ApplicationHealthPolicy expectedPolicy;
            expectedPolicy.ConsiderWarningAsError = true;
            expectedPolicy.MaxPercentUnhealthyDeployedApplications = 20;
            expectedPolicy.ServiceTypeHealthPolicies.insert(
                std::make_pair(L"HealthPolicyServiceTypeName", ServiceTypeHealthPolicy()));

            this->ApplicationHealthPolicyTestInternal(
                GetTestFilePath(L"ApplicationPackage-HealthPolicy-5.1.0.xml"),
                expectedPolicy);
        }

        {
            // Test 6: all policies specified
            ApplicationHealthPolicy expectedPolicy;
            expectedPolicy.ConsiderWarningAsError = true;
            expectedPolicy.MaxPercentUnhealthyDeployedApplications = 20;

            expectedPolicy.DefaultServiceTypeHealthPolicy.MaxPercentUnhealthyServices = 30;
            expectedPolicy.DefaultServiceTypeHealthPolicy.MaxPercentUnhealthyPartitionsPerService = 100;
            expectedPolicy.DefaultServiceTypeHealthPolicy.MaxPercentUnhealthyReplicasPerPartition = 0;

            expectedPolicy.ServiceTypeHealthPolicies.insert(
                std::make_pair(L"HealthPolicyServiceTypeName1", ServiceTypeHealthPolicy(30, 40, 50)));
            expectedPolicy.ServiceTypeHealthPolicies.insert(
                std::make_pair(L"HealthPolicyServiceTypeName2", ServiceTypeHealthPolicy(0, 10, 20)));

            this->ApplicationHealthPolicyTestInternal(
                GetTestFilePath(L"ApplicationPackage-HealthPolicy-6.1.0.xml"),
                expectedPolicy);
        }
    }


    void Cases::ApplicationPoliciesTest()
    {
        {
            // Test 1: Only log collection policies specified
            ApplicationPoliciesDescription expectedPolicy;
            expectedPolicy.LogCollectionEntries.push_back(LogCollectionPolicyDescription());
            LogCollectionPolicyDescription policyDes1, policyDes2;
            policyDes1.Path = L"innerFolder1";
            expectedPolicy.LogCollectionEntries.push_back(policyDes1);
            policyDes2.Path = L"innerFolder2";
            expectedPolicy.LogCollectionEntries.push_back(policyDes2);
            expectedPolicy.DefaultRunAs.UserRef = L"MyUser";
            this->ApplicationPoliciesTestInternal(
                GetTestFilePath(L"ApplicationPackage-Policies-1.1.0.xml"),
                expectedPolicy);
        }

        {
            // Test 2: LogCollectionPolicies, DefaultRunAs and Health
            ApplicationPoliciesDescription expectedPolicy;
            expectedPolicy.LogCollectionEntries.push_back(LogCollectionPolicyDescription());
            LogCollectionPolicyDescription policyDes1, policyDes2;
            policyDes1.Path = L"innerFolder1";
            expectedPolicy.LogCollectionEntries.push_back(policyDes1);
            policyDes2.Path = L"innerFolder2";
            expectedPolicy.LogCollectionEntries.push_back(policyDes2);
            expectedPolicy.DefaultRunAs.UserRef = L"MyUser";
            expectedPolicy.HealthPolicy.ConsiderWarningAsError = true;
            expectedPolicy.HealthPolicy.MaxPercentUnhealthyDeployedApplications = 20;
            this->ApplicationPoliciesTestInternal(
                GetTestFilePath(L"ApplicationPackage-Policies-2.1.0.xml"),
                expectedPolicy);
        }

        {
            // Test 3: Health and DefaultRunAs
            ApplicationPoliciesDescription expectedPolicy;
            expectedPolicy.DefaultRunAs.UserRef = L"MyUser";
            expectedPolicy.HealthPolicy.ConsiderWarningAsError = true;
            expectedPolicy.HealthPolicy.MaxPercentUnhealthyDeployedApplications = 20;
            this->ApplicationPoliciesTestInternal(
                GetTestFilePath(L"ApplicationPackage-Policies-3.1.0.xml"),
                expectedPolicy);
        }
    }


    void Cases::ServicePackageTest()
    {
        ServicePackageDescription servicePackage;

        auto error = Parser::ParseServicePackage(
            GetTestFilePath(L"CalculatorSample.Package.Bootstrap.xml"),
            servicePackage);

        Trace.WriteNoise(TestSource, "ParseServicePackage={0}", error);
        expect(error.IsSuccess()) << "ParseServicePackage.IsSuccess" << fatal;
    }

    void Cases::ServicePackageWithDiagnosticsTest()
    {
        ServicePackageDescription servicePackage;

        auto error = Parser::ParseServicePackage(
            GetTestFilePath(L"CalculatorSample.Package.WithDiagnostics.xml"),
            servicePackage);

        Trace.WriteNoise(TestSource, "ParseServicePackage={0}", error);
        expect(error.IsSuccess()) << "ParseServicePackage.IsSuccess" << fatal;
    }

    void Cases::ServiceManifestTest()
    {
        ServiceManifestDescription serviceManifest;

        auto error = Parser::ParseServiceManifest(
            GetTestFilePath(L"CalculatorSample.Manifest.1.0.xml"),
            serviceManifest);

        Trace.WriteNoise(TestSource, "ParseServiceManifest={0}", error);
        expect(error.IsSuccess()) << "ParseServiceManifest.IsSuccess" << fatal;

        std::wstring fileName(L"CalculatorSample.Manifest.Endpoints");
        expect(EndpointDescription::WriteToFile(fileName, serviceManifest.Resources.Endpoints)) << fatal;

        std::vector<EndpointDescription> endpointDescriptions;
        expect(EndpointDescription::ReadFromFile(fileName, endpointDescriptions)) << fatal;
        expect(endpointDescriptions.size() == serviceManifest.Resources.Endpoints.size()) << fatal;
        for(std::size_t i = 0; i < endpointDescriptions.size(); ++i)
        {
            expect(endpointDescriptions[i] == serviceManifest.Resources.Endpoints[i]) << fatal;
        }
    }

    void Cases::ServiceManifestWithServiceGroupTest()
    {
        ServiceManifestDescription serviceManifest;

        auto error = Parser::ParseServiceManifest(
            GetTestFilePath(L"ServiceGroupSample.Manifest.1.0.xml"),
            serviceManifest);

        Trace.WriteNoise(TestSource, "ParseServiceManifest={0}", error);
        expect(error.IsSuccess()) << "ParseServiceManifest.IsSuccess" << fatal;
    }

    void Cases::ServiceManifestWithRunFrequencyAndConsoleRedirection()
    {
        ServiceManifestDescription serviceManifest;

        auto error = Parser::ParseServiceManifest(
            GetTestFilePath(L"CalculatorSample.Manifest.2.0.xml"),
            serviceManifest);

        Trace.WriteNoise(TestSource, "ParseServiceManifest={0}", error);
        expect(error.IsSuccess()) << "ParseServiceManifest.IsSuccess" << fatal;
    }

    void Cases::ServiceManifestNegtiveTest()
    {
        ServiceManifestDescription serviceManifest;

        auto error = Parser::ParseServiceManifest(
            GetTestFilePath(L"CalculatorSample.Manifest.3.0.xml"),
            serviceManifest);

        Trace.WriteNoise(TestSource, "ParseServiceManifest={0}", error);
        expect(ErrorCodeValue::XmlInvalidContent == error.ReadValue()) << fatal;
        expect(serviceManifest.Resources.Endpoints.empty()) << fatal;
    }

    void Cases::ApplicationManifestTest()
    {
        ApplicationManifestDescription applicationManifest;

        auto error = Parser::ParseApplicationManifest(
            GetTestFilePath(L"ApplicationManifest.1.0.xml"),
            applicationManifest);

        Trace.WriteNoise(TestSource, "ParseApplicationManifest={0}", error);
        expect(error.IsSuccess()) << "ParseApplicationManifest.IsSuccess" << fatal;

        Trace.WriteNoise(TestSource, "{0}", applicationManifest);
        expect(applicationManifest.Name == L"CalculatorApp") << fatal;
        expect(applicationManifest.Version == L"1.0") << fatal;

        expect(applicationManifest.ServiceManifestImports.size() == 2) << fatal;

		expect(applicationManifest.ServiceManifestImports[0].ServiceManifestRef.Name == L"CalculatorServicePackage") << fatal;
		expect(applicationManifest.ServiceManifestImports[1].ServiceManifestRef.Name == L"CalculatorGatewayPackage") << fatal;

		expect(applicationManifest.ServiceManifestImports[0].ServiceManifestRef.Version == L"2.0") << fatal;
		expect(applicationManifest.ServiceManifestImports[1].ServiceManifestRef.Version == L"3.0") << fatal;

        expect(applicationManifest.ApplicationParameters.size() == 1) << fatal;
        expect(applicationManifest.ApplicationParameters.count(L"ServiceInstanceCount") == 1) << fatal;
        expect(applicationManifest.ApplicationParameters[L"ServiceInstanceCount"] == L"3") << fatal;

        expect(applicationManifest.DefaultServices.size() == 3) << "Default service count." << fatal;

        expect(applicationManifest.DefaultServices[0].Name == L"RequiredCalcService") << "Default service Name." << fatal;
        expect(applicationManifest.DefaultServices[0].PackageActivationMode == L"SharedProcess") << "Default service PackageActivationMode" << fatal;
		expect(applicationManifest.DefaultServices[0].ServiceDnsName == L"") << "Default service ServiceDnsName" << fatal;

        expect(applicationManifest.DefaultServices[1].Name == L"RequiredCalcServiceShared") << "Default service Name." << fatal;
        expect(applicationManifest.DefaultServices[1].PackageActivationMode == L"SharedProcess") << "Default service PackageActivationMode" << fatal;
		expect(applicationManifest.DefaultServices[1].ServiceDnsName == L"") << "Default service ServiceDnsName" << fatal;

        expect(applicationManifest.DefaultServices[2].Name == L"RequiredCalcServiceExclusive") << "Default service Name." << fatal;
        expect(applicationManifest.DefaultServices[2].PackageActivationMode == L"ExclusiveProcess") << "Default service PackageActivationMode" << fatal;
		expect(applicationManifest.DefaultServices[2].ServiceDnsName == L"Required.CalcService.Exclusive") << "Default service ServiceDnsName" << fatal;

        error = Parser::ParseApplicationManifest(
            GetTestFilePath(L"ApplicationManifest.2.0.xml"),
            applicationManifest);

        Trace.WriteNoise(TestSource, "ParseApplicationManifestWithEmptyPolicies={0}", error);
        expect(error.IsSuccess()) << "ParseApplicationManifestWithEmptyPolicies.IsSuccess" << fatal;

        expect(applicationManifest.DefaultServices.size() == 4) << "default service count" << fatal;

        expect(!(applicationManifest.DefaultServices[0].DefaultService.IsServiceGroup)) << "non-servicegroup service" << fatal;
        expect(applicationManifest.DefaultServices[1].DefaultService.IsServiceGroup) << "servicegroup service" << fatal;
        expect(applicationManifest.DefaultServices[2].DefaultService.IsServiceGroup) << "servicegroup service" << fatal;
        expect(applicationManifest.DefaultServices[3].DefaultService.IsServiceGroup) << "servicegroup service" << fatal;

        expect(applicationManifest.DefaultServices[0].Name == L"Service1") << "service name" << fatal;
        expect(applicationManifest.DefaultServices[0].PackageActivationMode == L"SharedProcess") << "service PackageActivationMode" << fatal;

        expect(applicationManifest.DefaultServices[1].Name == L"ServiceGroup1") << "servicegroup name" << fatal;
        expect(applicationManifest.DefaultServices[1].PackageActivationMode == L"SharedProcess") << "service group PackageActivationMode" << fatal;

        expect(applicationManifest.DefaultServices[2].Name == L"ServiceGroup2") << "servicegroup name" << fatal;
        expect(applicationManifest.DefaultServices[2].PackageActivationMode == L"SharedProcess") << "service group PackageActivationMode" << fatal;

        expect(applicationManifest.DefaultServices[3].Name == L"ServiceGroup3") << "servicegroup name" << fatal;
        expect(applicationManifest.DefaultServices[3].PackageActivationMode == L"ExclusiveProcess") << "service group PackageActivationMode" << fatal;

        expect(applicationManifest.DefaultServices[1].DefaultService.IsStateful) << "stateful servicegroup" << fatal;
        expect(!(applicationManifest.DefaultServices[2].DefaultService.IsStateful)) << "stateless servicegroup" << fatal;
        expect(!(applicationManifest.DefaultServices[3].DefaultService.IsStateful)) << "stateless servicegroup" << fatal;

        expect(applicationManifest.DefaultServices[1].DefaultService.ServiceGroupMembers.size() == 2) << "service group member count" << fatal;
        expect(applicationManifest.DefaultServices[2].DefaultService.ServiceGroupMembers.size() == 2) << "service group member count" << fatal;
        expect(applicationManifest.DefaultServices[3].DefaultService.ServiceGroupMembers.size() == 2) << "service group member count" << fatal;

        expect(applicationManifest.DefaultServices[1].DefaultService.ServiceGroupMembers[0].LoadMetrics.size() == 0) << "no load metrics" << fatal;
        expect(applicationManifest.DefaultServices[1].DefaultService.ServiceGroupMembers[1].LoadMetrics.size() == 0) << "no load metrics" << fatal;
        expect(applicationManifest.DefaultServices[2].DefaultService.ServiceGroupMembers[0].LoadMetrics.size() == 0) << "no load metrics" << fatal;
        expect(applicationManifest.DefaultServices[2].DefaultService.ServiceGroupMembers[1].LoadMetrics.size() == 1) << "load metrics" << fatal;
        expect(applicationManifest.DefaultServices[3].DefaultService.ServiceGroupMembers[0].LoadMetrics.size() == 0) << "no load metrics" << fatal;
        expect(applicationManifest.DefaultServices[3].DefaultService.ServiceGroupMembers[1].LoadMetrics.size() == 1) << "load metrics" << fatal;
    }

    void Cases::ApplicationManifestTestWithContainerHostPolicies()
    {
        ApplicationManifestDescription applicationManifest;

        auto error = Parser::ParseApplicationManifest(
            GetTestFilePath(L"ApplicationManifest.3.0.xml"),
            applicationManifest);

        Trace.WriteNoise(TestSource, "ParseApplicationManifest={0}", error);
        expect(error.IsSuccess()) << "ParseApplicationManifest.IsSuccess" << fatal;

        Trace.WriteNoise(TestSource, "{0}", applicationManifest);
        expect(applicationManifest.Name == L"ContainerApplicationType") << fatal;
        expect(applicationManifest.Version == L"2.0.0") << fatal;

        expect(applicationManifest.ServiceManifestImports.size() == 1) << fatal;

        expect(applicationManifest.ServiceManifestImports[0].ServiceManifestRef.Name == L"ContainerServicePkg") << fatal;

        expect(applicationManifest.ServiceManifestImports[0].ServiceManifestRef.Version == L"2.0.0") << fatal;

        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies.size() == 1) << fatal;

        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].CodePackageRef == L"Code") << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].RepositoryCredentials.AccountName == L"sftestcontainerreg") << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].RepositoryCredentials.Password == L"[ContainerRepositoryPassword]") << fatal;

        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].HealthConfig.IncludeDockerHealthStatusInSystemHealthReport == false) << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].HealthConfig.RestartContainerOnUnhealthyDockerHealthStatus == true) << fatal;

        expect(applicationManifest.ApplicationParameters.size() == 1) << fatal;
        expect(applicationManifest.ApplicationParameters.count(L"ContainerRepositoryPassword") == 1) << fatal;
        expect(applicationManifest.ApplicationParameters[L"ContainerRepositoryPassword"] == L"") << fatal;

        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].PortBindings.size() == 1) << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].PortBindings[0].ContainerPort == 15243) << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].PortBindings[0].EndpointResourceRef == L"Endpoint") << fatal;

        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].CertificateRef.size() == 3) << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].CertificateRef[0].X509StoreName == L"My") << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].CertificateRef[0].X509FindValue == L"ad fc 91 97 13 16 8d 9f a8 ee 71 2b a2 f4 37 62 00 03 49 0d") << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].CertificateRef[0].Name == L"MyCert1") << fatal;

        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].CertificateRef[1].DataPackageRef == L"Data") << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].CertificateRef[1].DataPackageVersion == L"1.0") << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].CertificateRef[1].RelativePath == L"Certificate.pfx") << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].CertificateRef[1].Password == L"password") << fatal;
        expect(!(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].CertificateRef[1].IsPasswordEncrypted)) << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].CertificateRef[1].Name == L"MyCert2") << fatal;

        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].CertificateRef[2].DataPackageRef == L"Data") << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].CertificateRef[2].DataPackageVersion == L"2.0") << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].CertificateRef[2].RelativePath == L"Certificate.pfx") << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].CertificateRef[2].Password == L"password") << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].CertificateRef[2].IsPasswordEncrypted) << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].CertificateRef[2].Name == L"MyCert3") << fatal;

        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].LogConfig.Driver == L"etwlogs") << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].LogConfig.DriverOpts.size() == 1) << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].LogConfig.DriverOpts[0].Name == L"test") << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].LogConfig.DriverOpts[0].Value == L"value") << fatal;

        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].Volumes.size() == 3) << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].Volumes[0].Source == L"c:\\workspace") << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].Volumes[0].Destination == L"c:\\testmountlocation1") << fatal;
        expect(!(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].Volumes[0].IsReadOnly)) << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].Volumes[1].Source == L"d:\\myfolder") << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].Volumes[1].Destination == L"c:\\testmountlocation2") << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].Volumes[1].IsReadOnly) << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].Volumes[2].Source == L"myexternalvolume") << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].Volumes[2].Destination == L"c:\\testmountlocation3") << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].Volumes[2].IsReadOnly) << fatal;
        expect(applicationManifest.ServiceManifestImports[0].ContainerHostPolicies[0].Volumes[2].Driver == L"sf") << fatal;
    }

    void Cases::ApplicationManifestWithEmptyPolicyTest()
    {
        ApplicationManifestDescription applicationManifest;
        auto error = Parser::ParseApplicationManifest(
            GetTestFilePath(L"ApplicationManifest.2.0.xml"),
            applicationManifest);

        Trace.WriteNoise(TestSource, "ParseApplicationManifestWithEmptyPolicies={0}", error);
        expect(error.IsSuccess()) << "ParseApplicationManifestWithEmptyPolicies.IsSuccess" << fatal;
    }

    void Cases::ApplicationInstanceTest()
    {
        ApplicationInstanceDescription applicationInstance;

        auto error = Parser::ParseApplicationInstance(
            GetTestFilePath(L"ApplicationInstance.1.xml"),
            applicationInstance);

        Trace.WriteNoise(TestSource, "ParseApplicationInstance={0}", error);
        expect(error.IsSuccess()) << "ParseApplicationInstance.IsSuccess" << fatal;

        expect(applicationInstance.DefaultServices.size() == 4) << "Default service count" << fatal;

        expect(applicationInstance.DefaultServices[0].Name == L"Service1") << "Default service Name." << fatal;
        expect(applicationInstance.DefaultServices[0].PackageActivationMode == ServicePackageActivationMode::SharedProcess) << "Default service PackageActivationMode" << fatal;
		expect(applicationInstance.DefaultServices[0].ServiceDnsName == L"") << "Default service ServiceDnsName" << fatal;

        expect(applicationInstance.DefaultServices[1].Name == L"Service2") << "Default service Name." << fatal;
        expect(applicationInstance.DefaultServices[1].PackageActivationMode == ServicePackageActivationMode::SharedProcess) << "Default service PackageActivationMode" << fatal;
		expect(applicationInstance.DefaultServices[1].ServiceDnsName == L"") << "Default service ServiceDnsName" << fatal;
        expect(applicationInstance.DefaultServices[1].DefaultService.ScalingPolicies.size() == 0) << "ScalingPolicies" << fatal;

        expect(applicationInstance.DefaultServices[2].Name == L"Service3") << "Default service Name." << fatal;
        expect(applicationInstance.DefaultServices[2].PackageActivationMode == ServicePackageActivationMode::ExclusiveProcess) << "Default service PackageActivationMode" << fatal;
		expect(applicationInstance.DefaultServices[2].ServiceDnsName == L"Service3.Dns.Name") << "Default service ServiceDnsName" << fatal;

        expect(applicationInstance.DefaultServices[3].DefaultService.ScalingPolicies.size() == 1) << "ScalingPolicy" << fatal;
        expect(applicationInstance.DefaultServices[3].DefaultService.ScalingPolicies[0].Mechanism->Kind == ScalingMechanismKind::Enum::PartitionInstanceCount) << "ScalingPolicyMechanismKind" << fatal;
        expect(applicationInstance.DefaultServices[3].DefaultService.ScalingPolicies[0].Trigger->Kind == ScalingTriggerKind::Enum::AverageServiceLoad) << "ScalingPolicyTriggerKind" << fatal;

        auto averageLoadPolicy1 = (AveragePartitionLoadScalingTrigger const &)(*applicationInstance.DefaultServices[3].DefaultService.ScalingPolicies[0].Trigger);
        expect(averageLoadPolicy1.MetricName == L"MetricA") << "ScalingPolicyMetricName" << fatal;

        auto instanceCount = (InstanceCountScalingMechanism const &)(*applicationInstance.DefaultServices[3].DefaultService.ScalingPolicies[0].Mechanism);
        expect(instanceCount.ScaleIncrement == 1) << "ScalingPolicyIncrement" << fatal;

        expect(applicationInstance.ServiceTemplates.size() == 6) << "Service template count" << fatal;
        expect(applicationInstance.ServiceTemplates[1].ScalingPolicies.size() == 0) << "ScalingPolicy" << fatal;
        expect(applicationInstance.ServiceTemplates[2].ScalingPolicies.size() == 1) << "ScalingPolicy" << fatal;
        expect(applicationInstance.ServiceTemplates[2].ScalingPolicies[0].Trigger->Kind == ScalingTriggerKind::Enum::AveragePartitionLoad) << "ScalingPolicyTriggerKind" << fatal;

        auto averageLoadPolicy2 = (AverageServiceLoadScalingTrigger const &)(*applicationInstance.ServiceTemplates[2].ScalingPolicies[0].Trigger);
        expect(averageLoadPolicy2.MetricName == L"MetricB") << "ScalingPolicyMetricName" << fatal;
        expect(averageLoadPolicy2.ScaleIntervalInSeconds == 100) << "ScalingPolicyInterval" << fatal;
    }

    void Cases::ApplicationInstanceWithDefaultServiceGroupTest()
    {
        ApplicationInstanceDescription applicationInstance;

        auto error = Parser::ParseApplicationInstance(
            GetTestFilePath(L"ApplicationInstanceWithDefaultServiceGroup.1.xml"),
            applicationInstance);

        Trace.WriteNoise(TestSource, "ParseApplicationInstance={0}", error);
        expect(error.IsSuccess()) << "ParseApplicationInstance.IsSuccess" << fatal;

        expect(applicationInstance.DefaultServices.size() == 4) << "default service count" << fatal;

        expect(!(applicationInstance.DefaultServices[0].DefaultService.IsServiceGroup)) << "non-servicegroup service" << fatal;
        expect(applicationInstance.DefaultServices[1].DefaultService.IsServiceGroup) << "servicegroup service" << fatal;
        expect(applicationInstance.DefaultServices[2].DefaultService.IsServiceGroup) << "servicegroup service" << fatal;
        expect(applicationInstance.DefaultServices[3].DefaultService.IsServiceGroup) << "servicegroup service" << fatal;

        expect(applicationInstance.DefaultServices[0].Name == L"Service1") << "service name" << fatal;
        expect(applicationInstance.DefaultServices[0].PackageActivationMode == ServicePackageActivationMode::SharedProcess) << "service PackageActivationMode" << fatal;

        expect(applicationInstance.DefaultServices[1].Name == L"ServiceGroup1") << "servicegroup name" << fatal;
        expect(applicationInstance.DefaultServices[1].PackageActivationMode == ServicePackageActivationMode::SharedProcess) << "service group PackageActivationMode" << fatal;

        expect(applicationInstance.DefaultServices[2].Name == L"ServiceGroup2") << "servicegroup name" << fatal;
        expect(applicationInstance.DefaultServices[2].PackageActivationMode == ServicePackageActivationMode::SharedProcess) << "service group PackageActivationMode" << fatal;

        expect(applicationInstance.DefaultServices[3].Name == L"ServiceGroup3") << "servicegroup name" << fatal;
        expect(applicationInstance.DefaultServices[3].PackageActivationMode == ServicePackageActivationMode::ExclusiveProcess) << "service group PackageActivationMode" << fatal;

        expect(applicationInstance.DefaultServices[1].DefaultService.IsStateful) << "stateful servicegroup" << fatal;
        expect(!(applicationInstance.DefaultServices[2].DefaultService.IsStateful)) << "stateless servicegroup" << fatal;
        expect(!(applicationInstance.DefaultServices[3].DefaultService.IsStateful)) << "stateless servicegroup" << fatal;

        expect(applicationInstance.DefaultServices[1].DefaultService.ServiceGroupMembers.size() == 2) << "service group member count" << fatal;
        expect(applicationInstance.DefaultServices[2].DefaultService.ServiceGroupMembers.size() == 2) << "service group member count" << fatal;
        expect(applicationInstance.DefaultServices[3].DefaultService.ServiceGroupMembers.size() == 2) << "service group member count" << fatal;

        expect(applicationInstance.DefaultServices[1].DefaultService.ServiceGroupMembers[0].LoadMetrics.size() == 0) << "no load metrics" << fatal;
        expect(applicationInstance.DefaultServices[1].DefaultService.ServiceGroupMembers[1].LoadMetrics.size() == 0) << "no load metrics" << fatal;
        expect(applicationInstance.DefaultServices[2].DefaultService.ServiceGroupMembers[0].LoadMetrics.size() == 0) << "no load metrics" << fatal;
        expect(applicationInstance.DefaultServices[2].DefaultService.ServiceGroupMembers[1].LoadMetrics.size() == 1) << "load metrics" << fatal;
        expect(applicationInstance.DefaultServices[3].DefaultService.ServiceGroupMembers[0].LoadMetrics.size() == 0) << "no load metrics" << fatal;
        expect(applicationInstance.DefaultServices[3].DefaultService.ServiceGroupMembers[1].LoadMetrics.size() == 1) << "load metrics" << fatal;
    }

    void Cases::ApplicationPackageTest()
    {
        ApplicationPackageDescription applicationPackage;

        auto error = Parser::ParseApplicationPackage(
            GetTestFilePath(L"ApplicationPackage.1.0.xml"),
            applicationPackage);

        Trace.WriteNoise(TestSource, "ParseApplicationPackage={0}", error);
        expect(error.IsSuccess()) << "ParseApplicationPackage.IsSuccess" << fatal;
    }

    void Cases::ApplicationPackageWithDiagnosticsTest()
    {
        ApplicationPackageDescription applicationPackage;

        auto error = Parser::ParseApplicationPackage(
            GetTestFilePath(L"ApplicationPackageWithDiagnostics.1.xml"),
            applicationPackage);

        Trace.WriteNoise(TestSource, "ParseApplicationPackage={0}", error);
        expect(error.IsSuccess()) << "ParseApplicationPackage.IsSuccess" << fatal;
    }


    void Cases::ConfigSettingsBasicTest()
    {
        ParseConfigSettings(GetTestFilePath(L"ConfigSettings-BasicTest-1.xml"));
        ParseConfigSettings(GetTestFilePath(L"ConfigSettings-BasicTest-2.xml")); 
        ParseConfigSettings(GetTestFilePath(L"ConfigSettings-BasicTest-3.xml")); 
        ConfigSettings settings;
        auto error = Parser::ParseConfigSettings(GetTestFilePath(L"ConfigSettings-BasicTest-4.xml"), settings);
        expect(error.IsSuccess()) << fatal;

        ScopedHeap heap;
        FABRIC_CONFIGURATION_SETTINGS result{};
        settings.ToPublicApi(heap, result);
        expect(result.Sections && result.Sections->Count == 2 && result.Sections->Items) << fatal;
        auto const & section = result.Sections->Items[0];
        expect(std::wstring(section.Name) == L"Section1");
        expect(section.Parameters && section.Parameters->Count == 2 && section.Parameters->Items) << fatal;
        auto const & parameters = section.Parameters->Items;
        expect(std::wstring(parameters[0].Value) == L"Value1");
        expect(std::wstring(parameters[1].Name) == L"Param2" && parameters[1].MustOverride);
    }


    void Cases::ConfigStoresLoadSettings()
    {
        auto file = FileXmlSettingsStore::Create(GetTestFilePath(L"ConfigSettings-BasicTest-4.xml"), nullptr, true);
        bool encrypted = false;
        expect(file->ReadString(L"Section1", L"Param1", encrypted) == L"Value1") << fatal;

        PackageConfigStore package(
            GetTestFilePath(L"CalculatorSample.Package.Bootstrap.xml"),
            L"Calculator.Config",
            [](ConfigSettings & settings)
            {
                settings.Sections.at(L"Section1").Parameters.at(L"Param1").Value += L"-processed";
            });
        expect(package.ReadString(L"Section1", L"Param1", encrypted) == L"Value1-processed") << fatal;
    }

    void Cases::TargetInformationFileTest()
    {
        ParseAndValidateTargetInformationFile(GetTestFilePath(L"TargetInformation.Valid.xml"), true, true);
        ParseAndValidateTargetInformationFile(GetTestFilePath(L"TargetInformation.NoCurrentInstallation.xml"), false, true);
        ParseAndValidateTargetInformationFile(GetTestFilePath(L"TargetInformation.NoTargetInstallation.xml"), true, false);
        ParseAndValidateTargetInformationFile(GetTestFilePath(L"TargetInformation.Empty.xml"), false, false);
    }

    static const boost::ut::suite<"ServiceModelParserTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "ServiceModelParserTestSuite/ApplicationHealthPolicyTest"_test = [] { Cases().ApplicationHealthPolicyTest(); };
        "ServiceModelParserTestSuite/ApplicationPoliciesTest"_test = [] { Cases().ApplicationPoliciesTest(); };
        "ServiceModelParserTestSuite/ServicePackageTest"_test = [] { Cases().ServicePackageTest(); };
        "ServiceModelParserTestSuite/ServicePackageWithDiagnosticsTest"_test = [] { Cases().ServicePackageWithDiagnosticsTest(); };
        "ServiceModelParserTestSuite/ServiceManifestTest"_test = [] { Cases().ServiceManifestTest(); };
        "ServiceModelParserTestSuite/ServiceManifestWithServiceGroupTest"_test = [] { Cases().ServiceManifestWithServiceGroupTest(); };
        "ServiceModelParserTestSuite/ServiceManifestWithRunFrequencyAndConsoleRedirection"_test = [] { Cases().ServiceManifestWithRunFrequencyAndConsoleRedirection(); };
        "ServiceModelParserTestSuite/ServiceManifestNegtiveTest"_test = [] { Cases().ServiceManifestNegtiveTest(); };
        "ServiceModelParserTestSuite/ApplicationManifestTest"_test = [] { Cases().ApplicationManifestTest(); };
        "ServiceModelParserTestSuite/ApplicationManifestTestWithContainerHostPolicies"_test = [] { Cases().ApplicationManifestTestWithContainerHostPolicies(); };
        "ServiceModelParserTestSuite/ApplicationManifestWithEmptyPolicyTest"_test = [] { Cases().ApplicationManifestWithEmptyPolicyTest(); };
        "ServiceModelParserTestSuite/ApplicationInstanceTest"_test = [] { Cases().ApplicationInstanceTest(); };
        "ServiceModelParserTestSuite/ApplicationInstanceWithDefaultServiceGroupTest"_test = [] { Cases().ApplicationInstanceWithDefaultServiceGroupTest(); };
        "ServiceModelParserTestSuite/ApplicationPackageTest"_test = [] { Cases().ApplicationPackageTest(); };
        "ServiceModelParserTestSuite/ApplicationPackageWithDiagnosticsTest"_test = [] { Cases().ApplicationPackageWithDiagnosticsTest(); };
        "ServiceModelParserTestSuite/ConfigSettingsBasicTest"_test = [] { Cases().ConfigSettingsBasicTest(); };
        "ServiceModelParserTestSuite/ConfigStoresLoadSettings"_test = [] { Cases().ConfigStoresLoadSettings(); };
        "ServiceModelParserTestSuite/TargetInformationFileTest"_test = [] { Cases().TargetInformationFileTest(); };
    };
    }

    void ServiceModelParserTest::ApplicationHealthPolicyTestInternal(std::wstring const & testFileName, ApplicationHealthPolicy const & expectedPolicy)
    {
        Trace.WriteNoise(TestSource, "ApplicationHealthPolicyTest(TestFileName={0}, ExpectedHPolicy={1}", testFileName, expectedPolicy);

        ApplicationPackageDescription appPackage;
        auto error = Parser::ParseApplicationPackage(testFileName, appPackage);
        Trace.WriteNoise(TestSource, "ParseApplicationPackage={0}", error);
        expect(error.IsSuccess()) << "ParseApplicationPackage.IsSuccess" << fatal;

        Trace.WriteNoise(TestSource, "ParsedPolicy={0}", appPackage.DigestedEnvironment.Policies.HealthPolicy);
        Trace.WriteNoise(TestSource, "ExpectedPolicy={0}", expectedPolicy);
        expect(expectedPolicy == appPackage.DigestedEnvironment.Policies.HealthPolicy) << "Parsed Policy == Expected Policy" << fatal;
    }

    void ServiceModelParserTest::ApplicationPoliciesTestInternal(std::wstring const & testFileName, ApplicationPoliciesDescription const & expectedPolicy)
    {
        Trace.WriteNoise(TestSource, "ApplicationPoliciesTest(TestFileName={0}, ExpectedPoliciesDescription={1}", testFileName, expectedPolicy);

        ApplicationPackageDescription appPackage;
        auto error = Parser::ParseApplicationPackage(testFileName, appPackage);
        Trace.WriteNoise(TestSource, "ParseApplicationPackage={0}", error);
        expect(error.IsSuccess()) << "ParseApplicationPackage.IsSuccess" << fatal;

        Trace.WriteNoise(TestSource, "ParsedPolicy={0}", appPackage.DigestedEnvironment.Policies);
        Trace.WriteNoise(TestSource, "ExpectedPolicy={0}", expectedPolicy);
        expect(expectedPolicy == appPackage.DigestedEnvironment.Policies) << "Parsed Policy == Expected Policy" << fatal;
    }

    std::wstring ServiceModelParserTest::GetTestFilePath(std::wstring const & testFileName)
    {
        std::wstring folder = Directory::GetCurrentDirectoryW();
        std::wstring filePath = Path::Combine(folder, testFileName);

        if (!File::Exists(filePath))
        {
            std::wstring unitTestsFolder;
#if !defined(PLATFORM_UNIX)
            expect(Environment::ExpandEnvironmentStringsW(L"%_NTTREE%\\FabricUnitTests", unitTestsFolder)) << "ExpandEnvironmentStringsW" << fatal;
#else
            expect(Environment::ExpandEnvironmentStringsW(L"%_NTTREE%/FabricUnitTests", unitTestsFolder)) << "ExpandEnvironmentStringsW" << fatal;
#endif

            return Path::Combine(unitTestsFolder, testFileName);
        }
        else
        {
            return filePath;
        }
    }

    void ServiceModelParserTest::ParseConfigSettings(std::wstring const & testFileName)
    {
        Trace.WriteInfo(TestSource, "Parsing Config Settings from {0}", testFileName);

        // parse the config settings
        ConfigSettings parsedConfigSettings;
        auto error = Parser::ParseConfigSettings(testFileName, parsedConfigSettings);
        expect(error.IsSuccess()) << "ParseConfigSettings" << fatal;
    }


    void ServiceModelParserTest::ParseAndValidateTargetInformationFile(std::wstring const & fileName, bool expectValidCurrentInstallation, bool expectValidTargetInstallation)
    {
        Trace.WriteInfo(TestSource, "Parsing target information file {0}", fileName);

        // parse the config settings
        TargetInformationFileDescription desc;
        auto error = desc.FromXml(fileName);
        expect(error.IsSuccess()) << "ParseAndValidateTargetInformationFile" << fatal;
        expect(expectValidCurrentInstallation == desc.CurrentInstallation.IsValid) << fatal;
        if (expectValidCurrentInstallation)
        {
            expect(L"130575528337412373" == desc.CurrentInstallation.InstanceId) << fatal;
            expect(L"3.1.204.9488" == desc.CurrentInstallation.TargetVersion) << fatal;
            expect(L"C:\\ProgramData\\Windows Fabric\\Node3\\Fabric\\work\\FabricUpgrade\\WindowsFabric.3.1.204.9488" == desc.CurrentInstallation.MSILocation) << fatal;
            expect(L"C:\\ProgramData\\Windows Fabric\\Node3\\Fabric\\work\\FabricUpgrade\\ClusterManifest.1.0.xml" == desc.CurrentInstallation.ClusterManifestLocation) << fatal;
            expect(L"Node3" == desc.CurrentInstallation.NodeName) << fatal;
            expect(desc.CurrentInstallation.InfrastructureManifestLocation.empty()) << fatal;
            expect(L"FabricSetup.exe" == desc.CurrentInstallation.UpgradeEntryPointExe) << fatal;
            expect(L"/operation:upgrade" == desc.CurrentInstallation.UpgradeEntryPointExeParameters) << fatal;
            expect(L"FabricSetup.exe" == desc.CurrentInstallation.UndoUpgradeEntryPointExe) << fatal;
            expect(L"/operation:undoupgrade" == desc.CurrentInstallation.UndoUpgradeEntryPointExeParameters) << fatal;
        }

        expect(expectValidTargetInstallation == desc.TargetInstallation.IsValid) << fatal;
        if (expectValidTargetInstallation)
        {
            expect(L"130575528337412370" == desc.TargetInstallation.InstanceId) << fatal;
            expect(L"3.1.205.9488" == desc.TargetInstallation.TargetVersion) << fatal;
            expect(L"C:\\ProgramData\\Windows Fabric\\Node3\\Fabric\\work\\FabricUpgrade\\WindowsFabric.3.1.205.9488.msi" == desc.TargetInstallation.MSILocation) << fatal;
            expect(L"C:\\ProgramData\\Windows Fabric\\Node3\\Fabric\\work\\FabricUpgrade\\ClusterManifest.1.0.xml" == desc.TargetInstallation.ClusterManifestLocation) << fatal;
            expect(L"Node3" == desc.TargetInstallation.NodeName) << fatal;
            expect(L"TestIM" == desc.TargetInstallation.InfrastructureManifestLocation) << fatal;
            expect(desc.TargetInstallation.UpgradeEntryPointExe.empty()) << fatal;
            expect(desc.TargetInstallation.UpgradeEntryPointExeParameters.empty()) << fatal;
            expect(desc.TargetInstallation.UndoUpgradeEntryPointExe.empty()) << fatal;
            expect(desc.TargetInstallation.UndoUpgradeEntryPointExeParameters.empty()) << fatal;
        }
    }
}
