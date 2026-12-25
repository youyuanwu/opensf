#pragma once

#include <filesystem>

namespace OpenSF
{
    class NativeImageBuilder
    {
    public:
        Common::ErrorCode Load(std::wstring const & buildPath);
        Common::ErrorCode Publish(std::wstring const & name, std::wstring const & version, Common::TimeSpan timeout);

        ServiceModel::ApplicationManifestDescription Manifest;
        Management::ImageModel::StoreLayoutSpecification Store;

    private:
        Common::ErrorCode LoadService(Management::ImageModel::BuildLayoutSpecification const & layout,
            ServiceModel::ServiceManifestImportDescription const & import);
        bool AddArtifact(std::wstring const & source, std::wstring const & destination);

        std::map<std::wstring, bool> serviceTypes_;
        std::vector<std::pair<std::filesystem::path, std::filesystem::path>> artifacts_;
    };
}
