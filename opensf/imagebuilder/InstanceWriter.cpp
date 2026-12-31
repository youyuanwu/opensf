#include "Management/ClusterManager/ManifestTypes.h"
#include "NativeImageBuilder.h"
#include <libxml/parser.h>
#include <libxml/tree.h>

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Management::ImageModel;

namespace
{
    using Document = std::unique_ptr<xmlDoc, decltype(&xmlFreeDoc)>;

    xmlChar const * Xml(char const * text)
    {
        return reinterpret_cast<xmlChar const *>(text);
    }

    Document Read(std::wstring const & file)
    {
        Document doc(xmlReadFile(StringUtility::Utf16ToUtf8(file).c_str(), nullptr,
            XML_PARSE_NONET | XML_PARSE_NOBLANKS), xmlFreeDoc);
        if (!doc || doc->intSubset || doc->extSubset || !xmlDocGetRootElement(doc.get()))
        {
            throw std::invalid_argument("Invalid provisioned manifest");
        }
        return doc;
    }

    Document Create(char const * element)
    {
        Document doc(xmlNewDoc(Xml("1.0")), xmlFreeDoc);
        if (!doc) { throw std::bad_alloc(); }
        auto root = xmlNewDocNode(doc.get(), nullptr, Xml(element), nullptr);
        if (!root) { throw std::bad_alloc(); }
        xmlDocSetRootElement(doc.get(), root);
        auto ns = xmlNewNs(root, Xml(StringUtility::Utf16ToUtf8(*ServiceModel::SchemaNames::Namespace).c_str()), nullptr);
        if (!ns) { throw std::bad_alloc(); }
        xmlSetNs(root, ns);
        return doc;
    }

    void Attribute(xmlNode * node, char const * key, std::wstring const & value)
    {
        if (!xmlNewProp(node, Xml(key), Xml(StringUtility::Utf16ToUtf8(value).c_str()))) { throw std::bad_alloc(); }
    }

    xmlNode * Child(xmlNode * parent, char const * name)
    {
        auto child = xmlNewChild(parent, parent->ns, Xml(name), nullptr);
        if (!child) { throw std::bad_alloc(); }
        return child;
    }

    xmlNode * Find(xmlNode * parent, char const * name)
    {
        for (auto item = xmlFirstElementChild(parent); item; item = xmlNextElementSibling(item))
        {
            if (xmlStrEqual(item->name, Xml(name))) { return item; }
        }
        return nullptr;
    }

    void Copy(xmlNode * parent, xmlNode * source)
    {
        auto copy = xmlDocCopyNode(source, parent->doc, 1);
        if (!copy || !xmlAddChild(parent, copy)) { throw std::bad_alloc(); }
    }

    // The instance schema requires these collections even if the input omitted them.
    void CopyOrEmpty(xmlNode * parent, xmlNode * manifest, char const * name)
    {
        if (auto element = Find(manifest, name)) { Copy(parent, element); }
        else { Child(parent, name); }
    }

    void ApplyInstanceCounts(xmlNode * collection, std::map<std::wstring, std::wstring> const & counts)
    {
        if (counts.empty()) { return; }
        for (auto item = xmlFirstElementChild(collection); item; item = xmlNextElementSibling(item))
        {
            auto service = xmlStrEqual(item->name, Xml("Service")) ? Find(item, "StatelessService") : item;
            if (!service || !xmlStrEqual(service->name, Xml("StatelessService"))) { continue; }
            std::unique_ptr<xmlChar, decltype(xmlFree)> count(xmlGetProp(service, Xml("InstanceCount")), xmlFree);
            if (!count) { continue; }
            auto value = counts.find(StringUtility::Utf8ToUtf16(reinterpret_cast<char const *>(count.get())));
            if (value == counts.end()) { continue; }
            if (!xmlSetProp(service, Xml("InstanceCount"), Xml(StringUtility::Utf16ToUtf8(value->second).c_str())))
            {
                throw std::bad_alloc();
            }
        }
    }

    ErrorCode Save(Document const & doc, std::wstring const & file)
    {
        if (xmlSaveFormatFileEnc(StringUtility::Utf16ToUtf8(file).c_str(), doc.get(), "UTF-8", 1) < 0)
        {
            return ErrorCode(ErrorCodeValue::OperationFailed, L"Cannot write deployment manifest: " + file);
        }
        return ErrorCode::Success();
    }

    ErrorCode WriteService(xmlNode * manifest, ServiceModel::ServiceManifestReference const & ref,
        std::wstring const & rollout, std::wstring const & file)
    {
        auto doc = Create("ServicePackage");
        auto package = xmlDocGetRootElement(doc.get());
        Attribute(package, "Name", ref.Name);
        Attribute(package, "ManifestVersion", ref.Version);
        Attribute(package, "RolloutVersion", rollout);
        auto types = Child(package, "DigestedServiceTypes");
        Attribute(types, "RolloutVersion", rollout);
        auto serviceTypes = Find(manifest, "ServiceTypes");
        if (!serviceTypes) { return ErrorCodeValue::ImageBuilderValidationError; }
        Copy(types, serviceTypes);
        for (auto item = xmlFirstElementChild(manifest); item; item = xmlNextElementSibling(item))
        {
            char const * wrapper;
            if (xmlStrEqual(item->name, Xml("CodePackage"))) { wrapper = "DigestedCodePackage"; }
            else if (xmlStrEqual(item->name, Xml("ConfigPackage"))) { wrapper = "DigestedConfigPackage"; }
            else if (xmlStrEqual(item->name, Xml("DataPackage"))) { wrapper = "DigestedDataPackage"; }
            else { continue; }
            auto digested = Child(package, wrapper);
            Attribute(digested, "RolloutVersion", rollout);
            Copy(digested, item);
        }
        auto resources = Child(package, "DigestedResources");
        Attribute(resources, "RolloutVersion", rollout);
        if (auto source = Find(manifest, "Resources"))
        {
            auto endpoints = Find(source, "Endpoints");
            if (endpoints && xmlFirstElementChild(endpoints))
            {
                auto destination = Child(resources, "DigestedEndpoints");
                for (auto endpoint = xmlFirstElementChild(endpoints); endpoint; endpoint = xmlNextElementSibling(endpoint))
                {
                    Copy(Child(destination, "DigestedEndpoint"), endpoint);
                }
            }
        }
        if (auto diagnostics = Find(manifest, "Diagnostics")) { Copy(package, diagnostics); }
        return Save(doc, file);
    }
}

ErrorCode OpenSF::NativeImageBuilder::WriteInstance(StoreLayoutSpecification const & output)
try
{
    auto const & type = Manifest.Name;
    auto const version = Management::ClusterManager::Constants::InitialApplicationVersionInstance;
    auto const rollout = ServiceModel::RolloutVersion(static_cast<std::uint32_t>(version), 0).ToString();
    auto source = Read(Store.GetApplicationManifestFile(type, Manifest.Version));
    auto manifest = xmlDocGetRootElement(source.get());
    auto instance = Create("ApplicationInstance");
    auto app = Create("ApplicationPackage");
    auto root = xmlDocGetRootElement(instance.get());
    auto package = xmlDocGetRootElement(app.get());
    for (auto node : {root, package})
    {
        Attribute(node, "ApplicationId", instanceId_);
        Attribute(node, "ApplicationTypeName", type);
        Attribute(node, "NameUri", nameUri_);
    }
    Attribute(package, "RolloutVersion", rollout);
    auto environment = Child(package, "DigestedEnvironment");
    Attribute(environment, "RolloutVersion", rollout);
    CopyOrEmpty(environment, manifest, "Principals");
    CopyOrEmpty(environment, manifest, "Policies");
    CopyOrEmpty(environment, manifest, "Diagnostics");
    Attribute(Child(package, "DigestedCertificates"), "RolloutVersion", rollout);
    auto appFile = output.GetApplicationPackageFile(type, instanceId_, rollout);
    auto error = Save(app, appFile);
    if (!error.IsSuccess()) { return error; }
    ServiceModel::ApplicationPackageDescription parsed;
    error = ServiceModel::Parser::ParseApplicationPackage(appFile, parsed);
    if (!error.IsSuccess()) { return error; }

    auto const instanceVersion = wformatString("{0}", version);
    Attribute(root, "Version", instanceVersion);
    Attribute(root, "ApplicationTypeVersion", Manifest.Version);
    Attribute(Child(root, "ApplicationPackageRef"), "RolloutVersion", rollout);
    for (auto const & import : Manifest.ServiceManifestImports)
    {
        auto const & ref = import.ServiceManifestRef;
        auto reference = Child(root, "ServicePackageRef");
        Attribute(reference, "Name", ref.Name);
        Attribute(reference, "RolloutVersion", rollout);
        auto service = Read(Store.GetServiceManifestFile(type, ref.Name, ref.Version));
        error = WriteService(xmlDocGetRootElement(service.get()), ref, rollout,
            output.GetServicePackageFile(type, instanceId_, ref.Name, rollout));
        if (!error.IsSuccess()) { return error; }
    }
    for (auto collection : {"ServiceTemplates", "DefaultServices"})
    {
        CopyOrEmpty(root, manifest, collection);
        ApplyInstanceCounts(Find(root, collection), instanceCounts_);
    }
    error = Save(instance, output.GetApplicationInstanceFile(type, instanceId_, instanceVersion));
    if (!error.IsSuccess()) { return error; }
    // CM reads and validates the generated files before publishing the instance directory.
    if (!AddArtifact(output.GetApplicationInstanceFolder(type, instanceId_), Store.GetApplicationInstanceFolder(type, instanceId_)))
    {
        return ErrorCodeValue::AlreadyExists;
    }
    return ErrorCode::Success();
}
catch (std::invalid_argument const & error)
{
    return ErrorCode(ErrorCodeValue::ImageBuilderValidationError, StringUtility::Utf8ToUtf16(error.what()));
}
catch (std::bad_alloc const &)
{
    return ErrorCodeValue::OutOfMemory;
}
