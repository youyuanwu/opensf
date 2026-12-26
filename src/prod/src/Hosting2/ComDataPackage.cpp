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
    class ComDataPackage :
        public IFabricDataPackage,
        private Common::ComUnknownBase
    {
        DENY_COPY(ComDataPackage)

        COM_INTERFACE_LIST1(
            ComDataPackage,
            IID_IFabricDataPackage,
            IFabricDataPackage)

    public:
        ComDataPackage(
            ServiceModel::DataPackageDescription const & dataPackageDescription,
            std::wstring const& serviceManifestName,
            std::wstring const& serviceManifestVersion,
            std::wstring const& path);
        ~ComDataPackage();

        const FABRIC_DATA_PACKAGE_DESCRIPTION * STDMETHODCALLTYPE get_Description(void);

        LPCWSTR STDMETHODCALLTYPE get_Path(void);

    private:
        Common::ScopedHeap heap_;
        Common::ReferencePointer<FABRIC_DATA_PACKAGE_DESCRIPTION> dataPackageDescription_;
        std::wstring path_;
    };
}

using namespace Hosting2;

ComPointer<IFabricDataPackage> Hosting2::CreateDataPackage(
    DataPackageDescription const & package,
    wstring const & manifestName,
    wstring const & manifestVersion,
    wstring const & path)
{
    return make_com<ComDataPackage, IFabricDataPackage>(
        package, manifestName, manifestVersion, path);
}

ComDataPackage::ComDataPackage(
    DataPackageDescription const & dataPackageDescription,
    wstring const& serviceManifestName,
    wstring const& serviceManifestVersion,
    wstring const& path)
    : heap_(),
    dataPackageDescription_(),
    path_(path)
{
    dataPackageDescription_ = heap_.AddItem<FABRIC_DATA_PACKAGE_DESCRIPTION>();
    dataPackageDescription.ToPublicApi(heap_, serviceManifestName, serviceManifestVersion, *dataPackageDescription_);
}

ComDataPackage::~ComDataPackage()
{
}

const FABRIC_DATA_PACKAGE_DESCRIPTION * ComDataPackage::get_Description(void)
{
    return dataPackageDescription_.GetRawPointer();
}

LPCWSTR ComDataPackage::get_Path(void)
{
    return path_.c_str();
}
