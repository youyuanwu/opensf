module;

#include <vector>
#include "Common/Global.h"
#include "Common/macro.h"
#include "Common/Path.h"
#include "Management/ImageModel/ImageModelUtility.h"
#include "Management/ImageModel/BuildLayoutSpecification.h"
#include "Management/ImageModel/StoreLayoutSpecification.h"
#include "Management/ImageModel/RunLayoutSpecification.h"
#include "Management/ImageModel/WinFabLayoutSpecification.h"
#include "Management/ImageModel/WinFabRunLayoutSpecification.h"
#include "Management/ImageModel/FabricDeploymentSpecification.h"

export module opensf.imagemodel;
import opensf.win32.scalars;

export namespace Management::ImageModel
{
    using ::Management::ImageModel::ImageModelUtility;
    using ::Management::ImageModel::BuildLayoutSpecification;
    using ::Management::ImageModel::StoreLayoutSpecification;
    using ::Management::ImageModel::RunLayoutSpecification;
    using ::Management::ImageModel::WinFabStoreLayoutSpecification;
    using ::Management::ImageModel::WinFabRunLayoutSpecification;
    using ::Management::ImageModel::FabricDeploymentSpecification;

    HRESULT CreateBuildLayoutSpecification(IID const & riid, void ** result);
    HRESULT CreateStoreLayoutSpecification(IID const & riid, void ** result);
    HRESULT CreateRunLayoutSpecification(IID const & riid, void ** result);
    HRESULT CreateWinFabStoreLayoutSpecification(IID const & riid, void ** result);
    HRESULT CreateWinFabRunLayoutSpecification(IID const & riid, void ** result);
    HRESULT CreateFabricDeploymentSpecification(IID const & riid, void ** result);
}
