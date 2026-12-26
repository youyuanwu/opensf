// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "ServiceModel/InternalFabricTypes.h"
#include <FabricRuntime.h>
#include "Common/ComPointer.h"
#include "Common/ComUnknownBase.h"
#include "Common/ScopedHeap.h"
#include "ServiceModel/ManifestTypes.h"

module opensf.hosting.packages;

import std;

using namespace std;
using namespace Common;
using namespace ServiceModel;
namespace Hosting2
{
    class ComCodePackage :
        public IFabricCodePackage2,
        private Common::ComUnknownBase
    {
        DENY_COPY(ComCodePackage)

        BEGIN_COM_INTERFACE_LIST(ComCodePackage)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricCodePackage)
            COM_INTERFACE_ITEM(IID_IFabricCodePackage, IFabricCodePackage)
            COM_INTERFACE_ITEM(IID_IFabricCodePackage2, IFabricCodePackage2)
        END_COM_INTERFACE_LIST()

    public:
        ComCodePackage(
            ServiceModel::CodePackageDescription const & codePackageDescription,
            std::wstring const& serviceManifestName,
            std::wstring const& serviceManifestVersion,
            std::wstring const& path,
            ServiceModel::RunAsPolicyDescription const & setupRunAsPolicyDescription,
            ServiceModel::RunAsPolicyDescription const & runAsPolicyDescription);
        virtual ~ComCodePackage();

        const FABRIC_CODE_PACKAGE_DESCRIPTION * STDMETHODCALLTYPE get_Description(void);

        const FABRIC_RUNAS_POLICY_DESCRIPTION * STDMETHODCALLTYPE get_SetupEntryPointRunAsPolicy(void);

        const FABRIC_RUNAS_POLICY_DESCRIPTION * STDMETHODCALLTYPE get_EntryPointRunAsPolicy(void);

        LPCWSTR STDMETHODCALLTYPE get_Path(void);

    private:
        Common::ScopedHeap heap_;
        Common::ReferencePointer<FABRIC_CODE_PACKAGE_DESCRIPTION> codePackageDescription_;
        Common::ReferencePointer<FABRIC_RUNAS_POLICY_DESCRIPTION> setupRunAsPolicy_;
        Common::ReferencePointer<FABRIC_RUNAS_POLICY_DESCRIPTION> runAsPolicy_;
        std::wstring path_;
    };
}

using namespace Hosting2;

ComPointer<IFabricCodePackage> Hosting2::CreateCodePackage(
    DigestedCodePackageDescription const & package,
    wstring const & manifestName,
    wstring const & manifestVersion,
    wstring const & path)
{
    return make_com<ComCodePackage, IFabricCodePackage>(
        package.CodePackage, manifestName, manifestVersion, path, package.SetupRunAsPolicy, package.RunAsPolicy);
}

ComCodePackage::ComCodePackage(
    ServiceModel::CodePackageDescription const & codePackageDescription,
    std::wstring const& serviceManifestName,
    std::wstring const& serviceManifestVersion,
    std::wstring const& path,
    ServiceModel::RunAsPolicyDescription const & setupRunAsPolicyDescription,
    ServiceModel::RunAsPolicyDescription const & runAsPolicyDescription)
    : heap_(),
    codePackageDescription_(),
    runAsPolicy_(),
    setupRunAsPolicy_(),
    path_(path)
{
    codePackageDescription_ = heap_.AddItem<FABRIC_CODE_PACKAGE_DESCRIPTION>();
    codePackageDescription.ToPublicApi(heap_, serviceManifestName, serviceManifestVersion, *codePackageDescription_);

    if (!setupRunAsPolicyDescription.UserRef.empty())
    {
        setupRunAsPolicy_ = heap_.AddItem<FABRIC_RUNAS_POLICY_DESCRIPTION>();
        setupRunAsPolicyDescription.ToPublicApi(heap_, *setupRunAsPolicy_);
    }

    if (!runAsPolicyDescription.UserRef.empty())
    {
        runAsPolicy_ = heap_.AddItem<FABRIC_RUNAS_POLICY_DESCRIPTION>();
        runAsPolicyDescription.ToPublicApi(heap_, *runAsPolicy_);
    }
}

ComCodePackage::~ComCodePackage()
{
}

const FABRIC_CODE_PACKAGE_DESCRIPTION * ComCodePackage::get_Description(void)
{
    return codePackageDescription_.GetRawPointer();
}

LPCWSTR ComCodePackage::get_Path(void)
{
    return path_.c_str();
}

const FABRIC_RUNAS_POLICY_DESCRIPTION * ComCodePackage::get_SetupEntryPointRunAsPolicy(void)
{
    return setupRunAsPolicy_.GetRawPointer();
}

const FABRIC_RUNAS_POLICY_DESCRIPTION * ComCodePackage::get_EntryPointRunAsPolicy(void)
{
    return runAsPolicy_.GetRawPointer();
}
