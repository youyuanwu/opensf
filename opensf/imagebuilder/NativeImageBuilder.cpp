#include "Management/ClusterManager/ManifestTypes.h"
#include "Common/TimeoutHelper.h"
#include "ServiceModel/ReplicationConfigTypes.h"
#include "ServiceModel/ClusterHealthPolicy.h"
#include "ServiceModel/ClusterUpgradeHealthPolicy.h"
#include "Management/Common/ManagementConfig.h"
#include "NativeImageBuilder.h"
#include <fstream>
#include <fcntl.h>
#include <stdio.h>

import std;
import opensf.common.tracing;
import opensf.ktl.scope_exit;

using namespace Common;
using namespace Management;
using namespace Management::ImageModel;
using namespace ServiceModel;

namespace
{
    namespace fs = std::filesystem;

    fs::path PathOf(std::wstring const & value)
    {
        return StringUtility::Utf16ToUtf8(value);
    }

    bool IsComponent(std::wstring const & name)
    {
        return !name.empty() && name != L"." && name != L".." &&
            name.find_first_of(L"/\\:|") == std::wstring::npos && name.find(L'\0') == std::wstring::npos;
    }

    ErrorCode Invalid(std::wstring message)
    {
        Trace.WriteWarning("NativeImageBuilder", "{0}", message);
        return ErrorCode(ErrorCodeValue::ImageBuilderValidationError, std::move(message));
    }

    bool ValidInstanceCount(std::wstring const & value)
    {
        int count;
        return value == L"-1" || (!value.empty() && value.find_first_not_of(L"0123456789") == std::wstring::npos &&
            StringUtility::TryFromWString<int>(value, count) && count > 0);
    }

    bool IsProgram(fs::path const & code, ExeEntryPointDescription const & entry)
    {
        auto program = PathOf(entry.Program);
        return !entry.IsExternalExecutable && !program.empty() && !program.is_absolute() &&
            entry.Program.find(L'\\') == std::wstring::npos &&
            std::find(program.begin(), program.end(), "..") == program.end() &&
            fs::is_regular_file(code / program);
    }

    // A recovered rollout or a new type version can refer to an existing package.
    // Never replace a version already published with different contents.
    bool SameContent(fs::path const & source, fs::path const & destination)
    {
        if (fs::is_symlink(destination) || fs::status(source).type() != fs::status(destination).type())
        {
            return false;
        }
        if (fs::is_directory(source))
        {
            for (auto const & entry : fs::directory_iterator(source))
            {
                if (!SameContent(entry.path(), destination / entry.path().filename()))
                {
                    return false;
                }
            }
            for (auto const & entry : fs::directory_iterator(destination))
            {
                if (!fs::exists(source / entry.path().filename()))
                {
                    return false;
                }
            }
            return true;
        }
        std::ifstream left(source, std::ios::binary);
        std::ifstream right(destination, std::ios::binary);
        char a[16384], b[16384];
        while (left && right)
        {
            left.read(a, sizeof(a));
            right.read(b, sizeof(b));
            if (left.gcount() != right.gcount() || std::memcmp(a, b, left.gcount()) != 0)
            {
                return false;
            }
        }
        return left.eof() && right.eof() && !left.bad() && !right.bad();
    }
}

bool OpenSF::NativeImageBuilder::AddArtifact(std::wstring const & source, std::wstring const & destination)
{
    auto target = PathOf(destination);
    for (auto const & artifact : artifacts_)
    {
        if (artifact.second == target)
        {
            return false;
        }
    }
    artifacts_.emplace_back(PathOf(source), std::move(target));
    return true;
}

ErrorCode OpenSF::NativeImageBuilder::LoadService(BuildLayoutSpecification const & layout,
    ServiceManifestImportDescription const & import)
{
    auto const & ref = import.ServiceManifestRef;
    if (!IsComponent(ref.Name) || !IsComponent(ref.Version))
    {
        return Invalid(L"Invalid service manifest reference");
    }
    auto const & container = import.ServicePackageContainerPolicy;
    if (!import.ContainerHostPolicies.empty() || !import.EndpointBindingPolicies.empty() ||
        !container.PortBindings.empty() || !container.Hostname.empty() || !container.Isolation.empty())
    {
        return Invalid(L"Container and HTTP endpoint policies are not supported");
    }
    auto file = layout.GetServiceManifestFile(ref.Name);
    if (!fs::is_regular_file(PathOf(file)))
    {
        return Invalid(L"Missing service manifest: " + ref.Name);
    }
    ServiceManifestDescription service;
    auto error = service.FromXml(file);
    if (!error.IsSuccess() || service.Name != ref.Name || service.Version != ref.Version ||
        service.ServiceTypeNames.empty() || !service.ServiceGroupTypes.empty() || service.CodePackages.empty())
    {
        return Invalid(L"Invalid or mismatched process service manifest: " + ref.Name);
    }
    for (auto const & type : service.ServiceTypeNames)
    {
        if (type.ServiceTypeName.empty() ||
            type.ServiceTypeName.size() > static_cast<size_t>(ManagementConfig::GetConfig().MaxServiceTypeNameLength) ||
            !serviceTypes_.emplace(type.ServiceTypeName, type.IsStateful).second)
        {
            return Invalid(L"Invalid or duplicate service type: " + type.ServiceTypeName);
        }
    }
    for (auto const & endpoint : service.Resources.Endpoints)
    {
        if (endpoint.Protocol == ProtocolType::Http || endpoint.Protocol == ProtocolType::Https)
        {
            return Invalid(L"HTTP endpoints are not supported");
        }
    }
    for (auto const & code : service.CodePackages)
    {
        if (!IsComponent(code.Name) || !IsComponent(code.Version) || code.EntryPoint.EntryPointType != EntryPointType::Exe)
        {
            return Invalid(L"Expected an ExeHost code package: " + code.Name);
        }
        auto folder = layout.GetCodePackageFolder(service.Name, code.Name);
        if (!IsProgram(PathOf(folder), code.EntryPoint.ExeEntryPoint) ||
            (code.HasSetupEntryPoint && !IsProgram(PathOf(folder), code.SetupEntryPoint)) ||
            !AddArtifact(folder, Store.GetCodePackageFolder(Manifest.Name, service.Name, code.Name, code.Version)))
        {
            return Invalid(L"Missing executable or invalid code package: " + code.Name);
        }
    }
    for (auto const & config : service.ConfigPackages)
    {
        if (!IsComponent(config.Name) || !IsComponent(config.Version))
        {
            return Invalid(L"Invalid config package: " + config.Name);
        }
        auto folder = layout.GetConfigPackageFolder(service.Name, config.Name);
        if (!fs::is_directory(PathOf(folder)) ||
            !AddArtifact(folder, Store.GetConfigPackageFolder(Manifest.Name, service.Name, config.Name, config.Version)))
        {
            return Invalid(L"Missing or duplicate config package: " + config.Name);
        }
        auto settings = layout.GetSettingsFile(folder);
        ConfigSettings parsed;
        if (fs::exists(PathOf(settings)) && !ServiceModel::Parser::ParseConfigSettings(settings, parsed).IsSuccess())
        {
            return Invalid(L"Invalid Settings.xml in " + config.Name);
        }
    }
    for (auto const & data : service.DataPackages)
    {
        if (!IsComponent(data.Name) || !IsComponent(data.Version))
        {
            return Invalid(L"Invalid data package: " + data.Name);
        }
        auto folder = layout.GetDataPackageFolder(service.Name, data.Name);
        if (!fs::is_directory(PathOf(folder)) ||
            !AddArtifact(folder, Store.GetDataPackageFolder(Manifest.Name, service.Name, data.Name, data.Version)))
        {
            return Invalid(L"Missing or duplicate data package: " + data.Name);
        }
    }
    if (!AddArtifact(file, Store.GetServiceManifestFile(Manifest.Name, service.Name, service.Version)))
    {
        return Invalid(L"Duplicate service manifest: " + service.Name);
    }
    return ErrorCode::Success();
}

ErrorCode OpenSF::NativeImageBuilder::OpenStore(std::wstring & root)
{
    auto const & config = ManagementConfig::GetConfig();
    if (config.ImageStoreConnectionStringEntry.IsEncrypted()) { return ErrorCodeValue::NotImplemented; }
    auto const uri = config.ImageStoreConnectionString.GetPlaintext();
    if (!uri.starts_with(L"file:") || uri.size() == 5 || uri.find(L'|') != std::wstring::npos)
    {
        return ErrorCodeValue::NotImplemented;
    }
    root = uri.substr(5);
    Store.Root = root;
    if (fs::is_symlink(PathOf(Store.Root))) { return Invalid(L"Invalid image store"); }
    return ErrorCode::Success();
}

ErrorCode OpenSF::NativeImageBuilder::Load(std::wstring const & buildPath)
try
{
    if (!IsComponent(buildPath) || StringUtility::AreEqualCaseInsensitive(buildPath, L"Store"))
    {
        return Invalid(L"Expected a single uploaded package name");
    }
    std::wstring root;
    auto open = OpenStore(root);
    if (!open.IsSuccess()) { return open; }
    BuildLayoutSpecification layout(Common::Path::Combine(root, buildPath));
    auto const package = PathOf(layout.Root);
    if (fs::is_symlink(package) || !fs::is_directory(package) ||
        !fs::is_regular_file(PathOf(layout.GetApplicationManifestFile())))
    {
        return Invalid(L"Missing or invalid uploaded package: " + buildPath);
    }
    for (auto const & entry : fs::recursive_directory_iterator(package))
    {
        if (entry.is_symlink() || (!entry.is_regular_file() && !entry.is_directory()))
        {
            return Invalid(L"Package contains a symbolic link or special file");
        }
    }
    auto file = layout.GetApplicationManifestFile();
    auto error = Manifest.FromXml(file);
    if (!error.IsSuccess() || !IsComponent(Manifest.Name) || !IsComponent(Manifest.Version) ||
        Manifest.ServiceManifestImports.empty() || fs::is_symlink(PathOf(Store.GetApplicationTypeFolder(Manifest.Name))))
    {
        return Invalid(L"Invalid application manifest in " + buildPath);
    }
    for (auto const & import : Manifest.ServiceManifestImports)
    {
        auto serviceError = LoadService(layout, import);
        if (!serviceError.IsSuccess()) { return serviceError; }
    }
    auto validType = [this](ApplicationServiceTemplateDescription const & description)
    {
        auto type = serviceTypes_.find(description.ServiceTypeName);
        return type != serviceTypes_.end() && type->second == description.IsStateful;
    };
    for (auto const & service : Manifest.DefaultServices)
    {
        if (!validType(service.DefaultService)) { return Invalid(L"Invalid default service type"); }
    }
    for (auto const & service : Manifest.ServiceTemplates)
    {
        if (!validType(service)) { return Invalid(L"Invalid service template type"); }
    }
    if (!AddArtifact(file, Store.GetApplicationManifestFile(Manifest.Name, Manifest.Version)))
    {
        return Invalid(L"Conflicting application manifest name");
    }
    // Reject conflicts before CM creates a pending rollout. The queue repeats
    // validation on recovery, when some artifacts may already be published.
    decltype(artifacts_) pending;
    for (auto & artifact : artifacts_)
    {
        auto const & [source, target] = artifact;
        if (!fs::is_symlink(target) && !fs::exists(target))
        {
            pending.push_back(std::move(artifact));
        }
        else if (!SameContent(source, target))
        {
            return Invalid(L"Conflicting published version: " + StringUtility::Utf8ToUtf16(target.filename().string()));
        }
    }
    artifacts_ = std::move(pending);
    return ErrorCode::Success();
}
catch (fs::filesystem_error const & error)
{
    return Invalid(L"Cannot read application package: " + StringUtility::Utf8ToUtf16(error.code().message()));
}
catch (std::range_error const &)
{
    return Invalid(L"Invalid character encoding in the application package");
}

ErrorCode OpenSF::NativeImageBuilder::Publish(std::wstring const & name, std::wstring const & version, TimeSpan timeout)
try
{
    if (Manifest.Name != name || Manifest.Version != version)
    {
        return Invalid(L"Application type changed after the provisioning request was accepted");
    }
    TimeoutHelper deadline(timeout);
    for (auto const & [source, target] : artifacts_)
    {
        if (deadline.IsExpired) { return ErrorCodeValue::Timeout; }
        auto const folder = target.parent_path();
        fs::create_directories(folder);
        auto staging = folder / PathOf(Guid::NewGuid().ToString());
        if (!fs::create_directory(staging)) { return ErrorCodeValue::AlreadyExists; }
        ktl::ScopeExit cleanup([&] {
            std::error_code ec;
            fs::remove_all(staging, ec);
            if (ec) { Trace.WriteWarning("NativeImageBuilder", "Staging cleanup failed: {0}", ec.message()); }
        });
        // Stage on the same filesystem and publish the application manifest last.
        auto temp = staging / target.filename();
        fs::copy(source, temp, fs::copy_options::recursive);
        if (::renameat2(AT_FDCWD, temp.c_str(), AT_FDCWD, target.c_str(), RENAME_NOREPLACE) != 0)
        {
            if (errno != EEXIST) { return ErrorCode::FromErrno(); }
            if (!SameContent(temp, target))
            {
                return Invalid(L"Conflicting published version: " + StringUtility::Utf8ToUtf16(target.filename().string()));
            }
        }
    }
    return ErrorCode::Success();
}
catch (fs::filesystem_error const & error)
{
    return ErrorCode::FromErrno(error.code().value());
}

ErrorCode OpenSF::NativeImageBuilder::PrepareService(ServiceManifestImportDescription const & import)
{
    auto const & ref = import.ServiceManifestRef;
    if (!IsComponent(ref.Name) || !IsComponent(ref.Version) ||
        !import.RunAsPolicies.empty() || !import.SecurityAccessPolicies.empty() ||
        !import.PackageSharingPolicies.empty() || !import.ConfigOverrides.empty() ||
        !import.EnvironmentOverrides.empty() || !import.ResourceOverrides.Endpoints.empty() ||
        !import.ConfigPackagePolicies.empty() || import.ResourceGovernanceDescription.IsGoverned ||
        import.SFRuntimeAccessDescription.RemoveServiceFabricRuntimeAccess)
    {
        return Invalid(L"Unsupported service manifest policies or overrides: " + ref.Name);
    }
    ServiceManifestDescription service;
    auto file = Store.GetServiceManifestFile(Manifest.Name, ref.Name, ref.Version);
    if (fs::is_symlink(PathOf(file)) || !service.FromXml(file).IsSuccess() ||
        service.Name != ref.Name || service.Version != ref.Version)
    {
        return Invalid(L"Missing or invalid provisioned service manifest: " + ref.Name);
    }
    for (auto const & code : service.CodePackages)
    {
        auto folder = PathOf(Store.GetCodePackageFolder(Manifest.Name, ref.Name, code.Name, code.Version));
        if (!IsComponent(code.Name) || !IsComponent(code.Version) || code.IsShared || code.IsActivator ||
            code.EntryPoint.EntryPointType != EntryPointType::Exe || fs::is_symlink(folder) ||
            !IsProgram(folder, code.EntryPoint.ExeEntryPoint) ||
            (code.HasSetupEntryPoint && !IsProgram(folder, code.SetupEntryPoint)))
        {
            return Invalid(L"Invalid provisioned executable: " + code.Name);
        }
    }
    for (auto const & config : service.ConfigPackages)
    {
        if (!IsComponent(config.Name) || !IsComponent(config.Version) ||
            !fs::is_directory(PathOf(Store.GetConfigPackageFolder(Manifest.Name, ref.Name, config.Name, config.Version))))
        {
            return Invalid(L"Missing provisioned config package: " + config.Name);
        }
    }
    for (auto const & data : service.DataPackages)
    {
        if (!IsComponent(data.Name) || !IsComponent(data.Version) ||
            !fs::is_directory(PathOf(Store.GetDataPackageFolder(Manifest.Name, ref.Name, data.Name, data.Version))))
        {
            return Invalid(L"Missing provisioned data package: " + data.Name);
        }
    }
    return ErrorCode::Success();
}

ErrorCode OpenSF::NativeImageBuilder::PrepareInstance(std::wstring const & type, std::wstring const & version,
    std::wstring const & id, NamingUri const & name, std::map<std::wstring, std::wstring> const & parameters)
try
{
    std::wstring root;
    auto error = OpenStore(root);
    if (!error.IsSuccess()) { return error; }
    if (!IsComponent(type) || !IsComponent(version) || !IsComponent(id) ||
        fs::is_symlink(PathOf(Store.GetApplicationTypeFolder(type))) ||
        fs::is_symlink(PathOf(Store.GetApplicationInstanceFolder(type, id)).parent_path()))
    {
        return Invalid(L"Invalid application instance path");
    }
    auto file = Store.GetApplicationManifestFile(type, version);
    if (fs::is_symlink(PathOf(file)) || !Manifest.FromXml(file).IsSuccess() ||
        Manifest.Name != type || Manifest.Version != version || Manifest.ServiceManifestImports.empty())
    {
        return Invalid(L"Invalid provisioned application manifest");
    }
    if (!Manifest.Principals.Users.empty() ||
        !Manifest.Principals.Groups.empty() || !Manifest.Policies.DefaultRunAs.UserRef.empty() ||
        !Manifest.Policies.SecurityAccessPolicies.empty() || !Manifest.Certificates.empty() ||
        !Manifest.EndpointCertificates.empty())
    {
        return Invalid(L"Onebox applications require default hosting identities and no certificates");
    }
    nameUri_ = name.ToString();
    instanceId_ = id;
    for (auto const & import : Manifest.ServiceManifestImports)
    {
        auto serviceError = PrepareService(import);
        if (!serviceError.IsSuccess()) { return serviceError; }
    }
    for (auto const & [key, value] : parameters)
    {
        if (!Manifest.ApplicationParameters.contains(key)) { return Invalid(L"Unknown application parameter: " + key); }
    }
    auto supported = [&](ApplicationServiceTemplateDescription const & service)
    {
        if (service.IsServiceGroup || service.Partition.Scheme != PartitionSchemeDescription::Singleton ||
            (service.PlacementConstraints.starts_with(L"[") && service.PlacementConstraints.ends_with(L"]")))
        {
            return false;
        }
        if (service.IsStateful)
        {
            int target = 1, minimum = 1;
            return (service.TargetReplicaSetSize.empty() || StringUtility::TryFromWString<int>(service.TargetReplicaSetSize, target)) &&
                (service.MinReplicaSetSize.empty() || StringUtility::TryFromWString<int>(service.MinReplicaSetSize, minimum)) &&
                minimum > 0 && minimum <= target && service.ReplicaRestartWaitDuration.empty() &&
                service.QuorumLossWaitDuration.empty() && service.StandByReplicaKeepDuration.empty();
        }
        auto const & count = service.InstanceCount;
        if (count.size() > 2 && count.front() == L'[' && count.back() == L']')
        {
            auto key = count.substr(1, count.size() - 2);
            auto declared = Manifest.ApplicationParameters.find(key);
            if (declared == Manifest.ApplicationParameters.end()) { return false; }
            auto overrideValue = parameters.find(key);
            auto const & value = overrideValue == parameters.end() ? declared->second : overrideValue->second;
            if (!ValidInstanceCount(value)) { return false; }
            instanceCounts_[count] = value;
        }
        else if (!count.empty() && !ValidInstanceCount(count)) { return false; }
        return true;
    };
    for (auto const & service : Manifest.ServiceTemplates)
    {
        if (!supported(service))
        {
            return Invalid(L"Expected a singleton service template with valid instance or replica counts");
        }
    }
    std::set<std::wstring> names;
    for (auto const & service : Manifest.DefaultServices)
    {
        NamingUri fullName;
        if (service.Name.empty() || !name.TryCombine(service.Name, fullName) || !names.insert(service.Name).second ||
            !service.ServiceDnsName.empty() || (!service.PackageActivationMode.empty() &&
                service.PackageActivationMode != L"SharedProcess") || !supported(service.DefaultService))
        {
            return Invalid(L"Expected a named singleton default service with valid instance or replica counts: " + service.Name);
        }
    }
    if (instanceCounts_.size() != Manifest.ApplicationParameters.size())
    {
        return Invalid(L"Only parameters for stateless service InstanceCount are supported");
    }
    return ErrorCode::Success();
}
catch (fs::filesystem_error const & error)
{
    return ErrorCode::FromErrno(error.code().value());
}

ErrorCode OpenSF::NativeImageBuilder::CleanupInstance(std::wstring const & type, std::wstring const & id)
try
{
    std::wstring root;
    auto error = OpenStore(root);
    if (!error.IsSuccess()) { return error; }
    if (!IsComponent(type) || !IsComponent(id) || !id.starts_with(type + L"_App"))
    {
        return Invalid(L"Invalid application instance identifier");
    }
    auto directory = PathOf(Store.GetApplicationInstanceFolder(type, id));
    if (fs::is_symlink(PathOf(Store.GetApplicationTypeFolder(type))) || fs::is_symlink(directory.parent_path()))
    {
        return Invalid(L"Invalid application instance directory");
    }
    fs::remove_all(directory);
    return ErrorCode::Success();
}
catch (fs::filesystem_error const & error)
{
    return ErrorCode::FromErrno(error.code().value());
}

ErrorCode OpenSF::NativeImageBuilder::CleanupType(std::wstring const & type, std::wstring const & version,
    std::vector<ClusterManager::ServiceModelServiceManifestDescription> const & manifests,
    bool lastVersion, TimeSpan timeout)
try
{
    TimeoutHelper deadline(timeout);
    std::wstring root;
    auto error = OpenStore(root);
    if (!error.IsSuccess()) { return error; }
    if (!IsComponent(type) || !IsComponent(version)) { return Invalid(L"Invalid application type or version"); }
    auto folder = PathOf(Store.GetApplicationTypeFolder(type));
    if (fs::is_symlink(folder)) { return Invalid(L"Invalid application type directory"); }

    // CM has removed references shared by other versions. Only delete the unpacked
    // artifacts we publish, not inferred archive or checksum names.
    std::vector<fs::path> targets;
    if (lastVersion)
    {
        targets.push_back(folder);
    }
    else
    {
        targets.push_back(PathOf(Store.GetApplicationManifestFile(type, version)));
        for (auto const & manifest : manifests)
        {
            targets.push_back(PathOf(Store.GetServiceManifestFile(type, manifest.Name, manifest.Version)));
            auto add = [&](auto const & packages, auto getFolder)
            {
                for (auto const & [name, packageVersion] : packages)
                {
                    targets.push_back(PathOf((Store.*getFolder)(type, manifest.Name, name, packageVersion)));
                }
            };
            add(manifest.CodePackages, &StoreLayoutSpecification::GetCodePackageFolder);
            add(manifest.ConfigPackages, &StoreLayoutSpecification::GetConfigPackageFolder);
            add(manifest.DataPackages, &StoreLayoutSpecification::GetDataPackageFolder);
        }
        for (auto const & target : targets)
        {
            if (target.parent_path() != folder || target.filename() == ".." || target.filename() == ".")
            {
                return Invalid(L"Invalid application type artifact path");
            }
        }
    }
    for (auto const & target : targets)
    {
        if (deadline.IsExpired) { return ErrorCodeValue::Timeout; }
        fs::remove_all(target);
    }
    return ErrorCode::Success();
}
catch (fs::filesystem_error const & error)
{
    return ErrorCode::FromErrno(error.code().value());
}
