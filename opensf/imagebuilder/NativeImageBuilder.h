#pragma once

#include <filesystem>

namespace OpenSF
{
    class NativeImageBuilder
    {
    public:
        Common::ErrorCode Load(std::wstring const & buildPath);
        Common::ErrorCode Publish(std::wstring const & name, std::wstring const & version, Common::TimeSpan timeout);
        Common::ErrorCode PrepareInstance(std::wstring const & type, std::wstring const & version,
            std::wstring const & id, Common::NamingUri const & name);
        Common::ErrorCode WriteInstance(Management::ImageModel::StoreLayoutSpecification const & output);
        Common::ErrorCode CleanupInstance(std::wstring const & type, std::wstring const & id);

        ServiceModel::ApplicationManifestDescription Manifest;
        Management::ImageModel::StoreLayoutSpecification Store;

    private:
        Common::ErrorCode OpenStore(std::wstring & root);
        Common::ErrorCode PrepareService(ServiceModel::ServiceManifestImportDescription const & import);
        Common::ErrorCode LoadService(Management::ImageModel::BuildLayoutSpecification const & layout,
            ServiceModel::ServiceManifestImportDescription const & import);
        bool AddArtifact(std::wstring const & source, std::wstring const & destination);

        std::map<std::wstring, bool> serviceTypes_;
        std::wstring instanceId_;
        std::wstring nameUri_;
        std::vector<std::pair<std::filesystem::path, std::filesystem::path>> artifacts_;
    };
}
