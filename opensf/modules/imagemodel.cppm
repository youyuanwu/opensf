module;

#include <vector>
#include <windows.h>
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

export namespace Management::ImageModel
{
    using ::Management::ImageModel::ImageModelUtility;
    using ::Management::ImageModel::BuildLayoutSpecification;
    using ::Management::ImageModel::StoreLayoutSpecification;
    using ::Management::ImageModel::RunLayoutSpecification;
    using ::Management::ImageModel::WinFabStoreLayoutSpecification;
    using ::Management::ImageModel::WinFabRunLayoutSpecification;
    using ::Management::ImageModel::FabricDeploymentSpecification;

    HRESULT CreateBuildLayoutSpecification(REFIID riid, void ** result);
    HRESULT CreateStoreLayoutSpecification(REFIID riid, void ** result);
    HRESULT CreateRunLayoutSpecification(REFIID riid, void ** result);
    HRESULT CreateWinFabStoreLayoutSpecification(REFIID riid, void ** result);
    HRESULT CreateWinFabRunLayoutSpecification(REFIID riid, void ** result);
    HRESULT CreateFabricDeploymentSpecification(REFIID riid, void ** result);
}
