// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "Common/ScopedHeap.h"

module opensf.hosting.packages;

import std;
import opensf.fabrictypes;
import opensf.servicemodel.manifest;

using namespace std;
using namespace Common;
using namespace ServiceModel;
using namespace Hosting2;

ComCodePackage::ComCodePackage(
    DigestedCodePackageDescription const & package,
    wstring const & serviceManifestName,
    wstring const & serviceManifestVersion,
    wstring const & path)
    : heap_(),
    codePackageDescription_(),
    runAsPolicy_(),
    setupRunAsPolicy_(),
    path_(path)
{
    codePackageDescription_ = heap_.AddItem<FABRIC_CODE_PACKAGE_DESCRIPTION>();
    package.CodePackage.ToPublicApi(heap_, serviceManifestName, serviceManifestVersion, *codePackageDescription_);

    if (!package.SetupRunAsPolicy.UserRef.empty())
    {
        setupRunAsPolicy_ = heap_.AddItem<FABRIC_RUNAS_POLICY_DESCRIPTION>();
        package.SetupRunAsPolicy.ToPublicApi(heap_, *setupRunAsPolicy_);
    }

    if (!package.RunAsPolicy.UserRef.empty())
    {
        runAsPolicy_ = heap_.AddItem<FABRIC_RUNAS_POLICY_DESCRIPTION>();
        package.RunAsPolicy.ToPublicApi(heap_, *runAsPolicy_);
    }
}

ComCodePackage::~ComCodePackage()
{
}

const FABRIC_CODE_PACKAGE_DESCRIPTION * ComCodePackage::get_Description(void)
{
    return codePackageDescription_.GetRawPointer();
}

wchar_t const * ComCodePackage::get_Path(void)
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
