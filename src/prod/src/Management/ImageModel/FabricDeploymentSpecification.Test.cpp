// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Config.h"

import std;
import boost.ut;
import opensf.common.strings;
import opensf.imagemodel;

using boost::ut::expect;
using boost::ut::fatal;

#if defined(PLATFORM_UNIX)
#define PATHSEP L"/"
#else
#define PATHSEP L"\\"
#endif

namespace ImageModelTests
{
    using namespace Common;
    using namespace Management;
    using namespace ImageModel;
    
    const StringLiteral TestSource = "ImageModelTest";

    class FabricDeploymentSpecificationTest
    {
    };


    namespace FabricDeploymentSpecificationTestSuite
    {
    struct Cases : FabricDeploymentSpecificationTest
    {
        void SpecifyingFabricDataRootOnlyOnConstructor();
        void SpecifyingFabricDataRootAndLogRootOnConstructor();
        void EmptyConstructorUsingFabricDataRootOnly();
        void EmptyConstructorUsingFabricDataRootAndLogRoot();
    };

    void Cases::SpecifyingFabricDataRootOnlyOnConstructor()
    {
        FabricDeploymentSpecification depSpec(L"DataRoot");
        
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.DataRoot, L"DataRoot")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.LogRoot, L"DataRoot" PATHSEP L"Log")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetAppInstanceDataFolder(), L"DataRoot" PATHSEP L"Log" PATHSEP L"AppInstanceData")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetAppInstanceEtlDataFolder(), L"DataRoot" PATHSEP L"Log" PATHSEP L"AppInstanceData" PATHSEP L"Etl")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetApplicationCrashDumpsFolder(), L"DataRoot" PATHSEP L"Log" PATHSEP L"ApplicationCrashDumps")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetCodeDeploymentFolder(L"Node1", L"Fabric"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"Fabric.Code")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetConfigurationDeploymentFolder(L"Node1", L"1.0"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"Fabric.Config.1.0")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetCrashDumpsFolder(), L"DataRoot" PATHSEP L"Log" PATHSEP L"CrashDumps")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetCurrentClusterManifestFile(L"Node1"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"ClusterManifest.Current.xml")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetCurrentFabricPackageFile(L"Node1"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"Fabric.Package.Current.xml")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetDataDeploymentFolder(L"Node1"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"Fabric.Data")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetFabricFolder(L"Node1"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetInfrastructureManfiestFile(L"Node1"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"Fabric.Data" PATHSEP L"InfrastructureManifest.xml")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetInstalledBinaryFolder(L"Install", L"Fabric"), L"Install" PATHSEP L"Fabric" PATHSEP L"Fabric.Code")) << fatal;
#if defined(PLATFORM_UNIX)          
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetInstallerScriptFile(L"Node1"), L"DataRoot" PATHSEP L"startservicefabricupdater.Node1.sh")) << fatal;
#else
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetInstallerScriptFile(L"Node1"), L"DataRoot" PATHSEP L"MsiInstaller.Node1.bat")) << fatal;
#endif        
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetLogFolder(), L"DataRoot" PATHSEP L"Log")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetNodeFolder(L"Node1"), L"DataRoot" PATHSEP L"Node1")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetPerformanceCountersBinaryFolder(), L"DataRoot" PATHSEP L"Log" PATHSEP L"PerformanceCountersBinary")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetTargetInformationFile(), L"DataRoot" PATHSEP L"TargetInformation.xml")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetTracesFolder(), L"DataRoot" PATHSEP L"Log" PATHSEP L"Traces")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetVersionedClusterManifestFile(L"Node1", L"1.0"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"ClusterManifest.1.0.xml")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetVersionedFabricPackageFile(L"Node1", L"1.0"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"Fabric.Package.1.0.xml")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetWorkFolder(L"Node1"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"work")) << fatal;
#if defined(PLATFORM_UNIX)  
        expect(StringUtility::StartsWithCaseInsensitive<std::wstring>(depSpec.GetInstallerLogFile(L"Node1", L"1.0"), L"DataRoot" PATHSEP L"Log" PATHSEP L"Traces" PATHSEP L"startservicefabricupdater_Node1_1.0_")) << fatal;
        expect(StringUtility::StartsWithCaseInsensitive<std::wstring>(depSpec.GetUpgradeScriptFile(L"Node1"), L"DataRoot" PATHSEP L"doupgrade.Node1.sh")) << fatal;
#else
        expect(StringUtility::StartsWithCaseInsensitive<std::wstring>(depSpec.GetInstallerLogFile(L"Node1", L"1.0"), L"DataRoot" PATHSEP L"Log" PATHSEP L"Traces" PATHSEP L"MsiInstaller_Node1_1.0_")) << fatal;
#endif 
    }

    void Cases::SpecifyingFabricDataRootAndLogRootOnConstructor()
    {
        FabricDeploymentSpecification depSpec(L"DataRoot", L"LogRoot");

        expect(StringUtility::AreEqualCaseInsensitive(depSpec.DataRoot, L"DataRoot")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.LogRoot, L"LogRoot")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetAppInstanceDataFolder(), L"LogRoot" PATHSEP L"AppInstanceData")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetAppInstanceEtlDataFolder(), L"LogRoot" PATHSEP L"AppInstanceData" PATHSEP L"Etl")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetApplicationCrashDumpsFolder(), L"LogRoot" PATHSEP L"ApplicationCrashDumps")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetCodeDeploymentFolder(L"Node1", L"Fabric"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"Fabric.Code")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetConfigurationDeploymentFolder(L"Node1", L"1.0"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"Fabric.Config.1.0")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetCrashDumpsFolder(), L"LogRoot" PATHSEP L"CrashDumps")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetCurrentClusterManifestFile(L"Node1"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"ClusterManifest.Current.xml")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetCurrentFabricPackageFile(L"Node1"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"Fabric.Package.Current.xml")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetDataDeploymentFolder(L"Node1"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"Fabric.Data")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetFabricFolder(L"Node1"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetInfrastructureManfiestFile(L"Node1"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"Fabric.Data" PATHSEP L"InfrastructureManifest.xml")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetInstalledBinaryFolder(L"Install", L"Fabric"), L"Install" PATHSEP L"Fabric" PATHSEP L"Fabric.Code")) << fatal;
#if defined(PLATFORM_UNIX)
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetInstallerScriptFile(L"Node1"), L"DataRoot" PATHSEP L"startservicefabricupdater.Node1.sh")) << fatal;
#else
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetInstallerScriptFile(L"Node1"), L"DataRoot" PATHSEP L"MsiInstaller.Node1.bat")) << fatal;
#endif
        
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetLogFolder(), L"LogRoot")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetNodeFolder(L"Node1"), L"DataRoot" PATHSEP L"Node1")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetPerformanceCountersBinaryFolder(), L"LogRoot" PATHSEP L"PerformanceCountersBinary")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetTargetInformationFile(), L"DataRoot" PATHSEP L"TargetInformation.xml")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetTracesFolder(), L"LogRoot" PATHSEP L"Traces")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetVersionedClusterManifestFile(L"Node1", L"1.0"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"ClusterManifest.1.0.xml")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetVersionedFabricPackageFile(L"Node1", L"1.0"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"Fabric.Package.1.0.xml")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetWorkFolder(L"Node1"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"work")) << fatal;

#if defined(PLATFORM_UNIX)  
        expect(StringUtility::StartsWithCaseInsensitive<std::wstring>(depSpec.GetInstallerLogFile(L"Node1", L"1.0"), L"LogRoot" PATHSEP L"Traces" PATHSEP L"startservicefabricupdater_Node1_1.0_")) << fatal;
        expect(StringUtility::StartsWithCaseInsensitive<std::wstring>(depSpec.GetUpgradeScriptFile(L"Node1"), L"DataRoot" PATHSEP L"doupgrade.Node1.sh")) << fatal;
#else
        expect(StringUtility::StartsWithCaseInsensitive<std::wstring>(depSpec.GetInstallerLogFile(L"Node1", L"1.0"), L"LogRoot" PATHSEP L"Traces" PATHSEP L"MsiInstaller_Node1_1.0_")) << fatal;
#endif 
    }

    void Cases::EmptyConstructorUsingFabricDataRootOnly()
    {
        FabricDeploymentSpecification depSpec;
        depSpec.DataRoot = L"DataRoot";

        expect(StringUtility::AreEqualCaseInsensitive(depSpec.DataRoot, L"DataRoot")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.LogRoot, L"DataRoot" PATHSEP L"Log")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetAppInstanceDataFolder(), L"DataRoot" PATHSEP L"Log" PATHSEP L"AppInstanceData")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetAppInstanceEtlDataFolder(), L"DataRoot" PATHSEP L"Log" PATHSEP L"AppInstanceData" PATHSEP L"Etl")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetApplicationCrashDumpsFolder(), L"DataRoot" PATHSEP L"Log" PATHSEP L"ApplicationCrashDumps")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetCodeDeploymentFolder(L"Node1", L"Fabric"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"Fabric.Code")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetConfigurationDeploymentFolder(L"Node1", L"1.0"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"Fabric.Config.1.0")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetCrashDumpsFolder(), L"DataRoot" PATHSEP L"Log" PATHSEP L"CrashDumps")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetCurrentClusterManifestFile(L"Node1"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"ClusterManifest.Current.xml")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetCurrentFabricPackageFile(L"Node1"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"Fabric.Package.Current.xml")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetDataDeploymentFolder(L"Node1"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"Fabric.Data")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetFabricFolder(L"Node1"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetInfrastructureManfiestFile(L"Node1"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"Fabric.Data" PATHSEP L"InfrastructureManifest.xml")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetInstalledBinaryFolder(L"Install", L"Fabric"), L"Install" PATHSEP L"Fabric" PATHSEP L"Fabric.Code")) << fatal;
#if defined(PLATFORM_UNIX)
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetInstallerScriptFile(L"Node1"), L"DataRoot" PATHSEP L"startservicefabricupdater.Node1.sh")) << fatal;
#else
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetInstallerScriptFile(L"Node1"), L"DataRoot" PATHSEP L"MsiInstaller.Node1.bat")) << fatal;
#endif
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetLogFolder(), L"DataRoot" PATHSEP L"Log")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetNodeFolder(L"Node1"), L"DataRoot" PATHSEP L"Node1")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetPerformanceCountersBinaryFolder(), L"DataRoot" PATHSEP L"Log" PATHSEP L"PerformanceCountersBinary")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetTargetInformationFile(), L"DataRoot" PATHSEP L"TargetInformation.xml")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetTracesFolder(), L"DataRoot" PATHSEP L"Log" PATHSEP L"Traces")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetVersionedClusterManifestFile(L"Node1", L"1.0"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"ClusterManifest.1.0.xml")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetVersionedFabricPackageFile(L"Node1", L"1.0"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"Fabric.Package.1.0.xml")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetWorkFolder(L"Node1"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"work")) << fatal;

#if defined(PLATFORM_UNIX)  
        expect(StringUtility::StartsWithCaseInsensitive<std::wstring>(depSpec.GetInstallerLogFile(L"Node1", L"1.0"), L"DataRoot" PATHSEP L"Log" PATHSEP L"Traces" PATHSEP L"startservicefabricupdater_Node1_1.0_")) << fatal;
        expect(StringUtility::StartsWithCaseInsensitive<std::wstring>(depSpec.GetUpgradeScriptFile(L"Node1"), L"DataRoot" PATHSEP L"doupgrade.Node1.sh")) << fatal;
#else
        expect(StringUtility::StartsWithCaseInsensitive<std::wstring>(depSpec.GetInstallerLogFile(L"Node1", L"1.0"), L"DataRoot" PATHSEP L"Log" PATHSEP L"Traces" PATHSEP L"MsiInstaller_Node1_1.0_")) << fatal;
#endif 
    }

    void Cases::EmptyConstructorUsingFabricDataRootAndLogRoot()
    {
        FabricDeploymentSpecification depSpec;
        depSpec.DataRoot = L"DataRoot";
        depSpec.LogRoot = L"LogRoot";

        expect(StringUtility::AreEqualCaseInsensitive(depSpec.DataRoot, L"DataRoot")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.LogRoot, L"LogRoot")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetAppInstanceDataFolder(), L"LogRoot" PATHSEP L"AppInstanceData")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetAppInstanceEtlDataFolder(), L"LogRoot" PATHSEP L"AppInstanceData" PATHSEP L"Etl")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetApplicationCrashDumpsFolder(), L"LogRoot" PATHSEP L"ApplicationCrashDumps")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetCodeDeploymentFolder(L"Node1", L"Fabric"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"Fabric.Code")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetConfigurationDeploymentFolder(L"Node1", L"1.0"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"Fabric.Config.1.0")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetCrashDumpsFolder(), L"LogRoot" PATHSEP L"CrashDumps")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetCurrentClusterManifestFile(L"Node1"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"ClusterManifest.Current.xml")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetCurrentFabricPackageFile(L"Node1"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"Fabric.Package.Current.xml")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetDataDeploymentFolder(L"Node1"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"Fabric.Data")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetFabricFolder(L"Node1"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetInfrastructureManfiestFile(L"Node1"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"Fabric.Data" PATHSEP L"InfrastructureManifest.xml")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetInstalledBinaryFolder(L"Install", L"Fabric"), L"Install" PATHSEP L"Fabric" PATHSEP L"Fabric.Code")) << fatal;
#if defined(PLATFORM_UNIX)
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetInstallerScriptFile(L"Node1"), L"DataRoot" PATHSEP L"startservicefabricupdater.Node1.sh")) << fatal;
#else
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetInstallerScriptFile(L"Node1"), L"DataRoot" PATHSEP L"MsiInstaller.Node1.bat")) << fatal;
#endif
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetLogFolder(), L"LogRoot")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetNodeFolder(L"Node1"), L"DataRoot" PATHSEP L"Node1")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetPerformanceCountersBinaryFolder(), L"LogRoot" PATHSEP L"PerformanceCountersBinary")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetTargetInformationFile(), L"DataRoot" PATHSEP L"TargetInformation.xml")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetTracesFolder(), L"LogRoot" PATHSEP L"Traces")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetVersionedClusterManifestFile(L"Node1", L"1.0"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"ClusterManifest.1.0.xml")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetVersionedFabricPackageFile(L"Node1", L"1.0"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"Fabric.Package.1.0.xml")) << fatal;
        expect(StringUtility::AreEqualCaseInsensitive(depSpec.GetWorkFolder(L"Node1"), L"DataRoot" PATHSEP L"Node1" PATHSEP L"Fabric" PATHSEP L"work")) << fatal;

#if defined(PLATFORM_UNIX)  
        expect(StringUtility::StartsWithCaseInsensitive<std::wstring>(depSpec.GetInstallerLogFile(L"Node1", L"1.0"), L"LogRoot" PATHSEP L"Traces" PATHSEP L"startservicefabricupdater_Node1_1.0_")) << fatal;
        expect(StringUtility::StartsWithCaseInsensitive<std::wstring>(depSpec.GetUpgradeScriptFile(L"Node1"), L"DataRoot" PATHSEP L"doupgrade.Node1.sh")) << fatal;
#else
        expect(StringUtility::StartsWithCaseInsensitive<std::wstring>(depSpec.GetInstallerLogFile(L"Node1", L"1.0"), L"LogRoot" PATHSEP L"Traces" PATHSEP L"MsiInstaller_Node1_1.0_")) << fatal;
#endif 
    }

    static const boost::ut::suite<"FabricDeploymentSpecificationTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "FabricDeploymentSpecificationTestSuite/CircularTraceSettingIsCopied"_test = []
        {
            FabricDeploymentSpecification original;
            expect(!original.EnableCircularTraceSession);
            original.EnableCircularTraceSession = true;
            FabricDeploymentSpecification copy(original);
            FabricDeploymentSpecification assigned;
            assigned = original;
            original.EnableCircularTraceSession = false;
            expect(copy.EnableCircularTraceSession);
            expect(assigned.EnableCircularTraceSession);
        };
        "FabricDeploymentSpecificationTestSuite/SpecifyingFabricDataRootOnlyOnConstructor"_test = [] { Cases().SpecifyingFabricDataRootOnlyOnConstructor(); };
        "FabricDeploymentSpecificationTestSuite/SpecifyingFabricDataRootAndLogRootOnConstructor"_test = [] { Cases().SpecifyingFabricDataRootAndLogRootOnConstructor(); };
        "FabricDeploymentSpecificationTestSuite/EmptyConstructorUsingFabricDataRootOnly"_test = [] { Cases().EmptyConstructorUsingFabricDataRootOnly(); };
        "FabricDeploymentSpecificationTestSuite/EmptyConstructorUsingFabricDataRootAndLogRoot"_test = [] { Cases().EmptyConstructorUsingFabricDataRootAndLogRoot(); };
    };
    }
}
