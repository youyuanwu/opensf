module;

#include <string>
#include "Common/ComPointer.h"

struct IFabricCodePackage;
struct IFabricConfigurationPackage;
struct IFabricDataPackage;
namespace Common { struct ConfigSettings; }
namespace ServiceModel
{
    struct DigestedCodePackageDescription;
    struct ConfigPackageDescription;
    struct DataPackageDescription;
}

export module opensf.hosting.packages;

export namespace Hosting2
{
    Common::ComPointer<IFabricCodePackage> CreateCodePackage(
        ServiceModel::DigestedCodePackageDescription const & package,
        std::wstring const & manifestName,
        std::wstring const & manifestVersion,
        std::wstring const & path);

    Common::ComPointer<IFabricConfigurationPackage> CreateConfigPackage(
        ServiceModel::ConfigPackageDescription const & package,
        std::wstring const & manifestName,
        std::wstring const & manifestVersion,
        std::wstring const & path,
        Common::ConfigSettings const & settings);

    Common::ComPointer<IFabricDataPackage> CreateDataPackage(
        ServiceModel::DataPackageDescription const & package,
        std::wstring const & manifestName,
        std::wstring const & manifestVersion,
        std::wstring const & path);
}
