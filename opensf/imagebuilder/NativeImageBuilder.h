#pragma once

#include <filesystem>

namespace Management::ClusterManager { class ServiceModelServiceManifestDescription; }

namespace OpenSF
{
    class NativeImageBuilder
    {
    public:
        Common::ErrorCode Load(std::wstring const & buildPath);
        Common::ErrorCode Publish(std::wstring const & name, std::wstring const & version, Common::TimeSpan timeout);
        Common::ErrorCode PrepareInstance(std::wstring const & type, std::wstring const & version,
            std::wstring const & id, Common::NamingUri const & name,
            std::map<std::wstring, std::wstring> const & parameters = {});
        Common::ErrorCode WriteInstance(Management::ImageModel::StoreLayoutSpecification const & output);
        Common::ErrorCode CleanupInstance(std::wstring const & type, std::wstring const & id);
        Common::ErrorCode CleanupType(std::wstring const & type, std::wstring const & version,
            std::vector<Management::ClusterManager::ServiceModelServiceManifestDescription> const & manifests,
            bool lastVersion, Common::TimeSpan timeout);

        ServiceModel::ApplicationManifestDescription Manifest;
        Management::ImageModel::StoreLayoutSpecification Store;

    private:
        Common::ErrorCode OpenStore(std::wstring & root);
        Common::ErrorCode PrepareService(ServiceModel::ServiceManifestImportDescription const & import);
        Common::ErrorCode LoadService(Management::ImageModel::BuildLayoutSpecification const & layout,
            ServiceModel::ServiceManifestImportDescription const & import);
        bool AddArtifact(std::wstring const & source, std::wstring const & destination);

        std::map<std::wstring, bool> serviceTypes_;
        std::map<std::wstring, std::wstring> instanceCounts_;
        std::wstring instanceId_;
        std::wstring nameUri_;
        std::vector<std::pair<std::filesystem::path, std::filesystem::path>> artifacts_;
    };
}
