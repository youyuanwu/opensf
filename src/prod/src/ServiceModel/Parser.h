// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <map>
#include "Common/ByteBufferTypes.h"
#include "Common/ComPointerFwd.h"
#include "Common/ErrorCode.h"
#include "Common/TimeSpan.h"
#include "Common/XmlFwd.h"

struct IFabricCodePackageActivationContext;
struct IFabricConfigurationPackage;
struct IFabricConfigurationPackage2;

namespace Common
{
    struct ConfigSettings;
}

namespace ServiceModel
{
    struct ApplicationInstanceDescription;
    struct ApplicationManifestDescription;
    struct ApplicationPackageDescription;
    struct InfrastructureDescription;
    struct ServiceManifestDescription;
    struct ServicePackageDescription;
    struct TargetInformationFileDescription;

    struct Parser :
        Common::TextTraceComponent<Common::TraceTaskCodes::ServiceModel>
    {
    public:
        static Common::ErrorCode ParseServicePackage(
            std::wstring const & fileName,
            /* [out] */ ServicePackageDescription & servicePackage);

        static Common::ErrorCode ParseServiceManifest(
            std::wstring const & fileName,
            /* [out] */ ServiceManifestDescription & serviceManifest);

        static Common::ErrorCode ParseConfigSettings(
            std::wstring const & fileName,
            /* [out] */ Common::ConfigSettings & configSettings);

        static Common::ErrorCode ParseApplicationManifest(
            std::wstring const & fileName,
            /* [out] */ ApplicationManifestDescription & applicationManifest);

        static Common::ErrorCode ParseApplicationPackage(
            std::wstring const & fileName,
            /* [out] */ ApplicationPackageDescription & applicationPackage);

        static Common::ErrorCode ParseApplicationInstance(
            std::wstring const & fileName,
            /* [out] */ ApplicationInstanceDescription & applicationInstance);

        static Common::ErrorCode ParseInfrastructureDescription(
            std::wstring const & fileName,
            /* [out] */ InfrastructureDescription & infrastructureDescription);

        static Common::ErrorCode ParseTargetInformationFileDescription(
            std::wstring const & fileName,
            /* [out] */ TargetInformationFileDescription & targetInformationFileDescription);

        static void ThrowInvalidContent(
            Common::XmlReaderUPtr const & xmlReader,
            std::wstring const & expectedContent,
            std::wstring const & actualContent);

        static void ThrowInvalidContent(
            Common::XmlReaderUPtr const & xmlReader,
            std::wstring const & expectedContent,
            std::wstring const & actualContent,
            std::wstring const & reason);

        static Common::SfResult ReadFromConfigurationPackage(
            /* [in] */ Common::ComPointer<IFabricCodePackageActivationContext> codePackageActivationContextCPtr,
            /* [in] */ Common::ComPointer<IFabricConfigurationPackage> configPackageCPtr,
            /* [in] */ std::wstring const & sectionName,
            /* [in] */ std::wstring const & hostName);

        static Common::ErrorCode ReadSettingsValue(
            /* [in] */ Common::ComPointer<IFabricConfigurationPackage> configPackageCPtr,
            /* [in] */ std::wstring const & sectionName,
            /* [in] */ std::wstring const & paramName,
            /* [out] */ std::wstring & value,
            /* [out] */ bool & hasValue);

        static Common::ErrorCode ReadSettingsValue(
            /* [in] */ Common::ComPointer<IFabricConfigurationPackage> configPackageCPtr,
            /* [in] */ std::wstring const & sectionName,
            /* [in] */ std::wstring const & paramName,
            /* [out] */ Common::TimeSpan & value,
            /* [out] */ bool & hasValue);

        static Common::ErrorCode ReadSettingsValue(
            /* [in] */ Common::ComPointer<IFabricConfigurationPackage> configPackageCPtr,
            /* [in] */ std::wstring const & sectionName,
            /* [in] */ std::wstring const & paramName,
            /* [out] */ std::int64_t & value,
            /* [out] */ bool & hasValue);

        static Common::ErrorCode ReadSettingsValue(
            /* [in] */ Common::ComPointer<IFabricConfigurationPackage> configPackageCPtr,
            /* [in] */ std::wstring const & sectionName,
            /* [in] */ std::wstring const & paramName,
            /* [out] */ int & value,
            /* [out] */ bool & hasValue);

        static Common::ErrorCode ReadSettingsValue(
            /* [in] */ Common::ComPointer<IFabricConfigurationPackage> configPackageCPtr,
            /* [in] */ std::wstring const & sectionName,
            /* [in] */ std::wstring const & paramName,
            /* [out] */ bool & value,
            /* [out] */ bool & hasValue);

        static Common::ErrorCode ReadSettingsValue(
            /* [in] */ Common::ComPointer<IFabricConfigurationPackage2> configPackageCPtr,
            /* [in] */ std::wstring const & sectionName,
            /* [in] */ std::wstring const & paramPrefix,
            /* [out] */ std::map<std::wstring, std::wstring> & values,
            /* [out] */ bool & hasValue);

        static Common::ErrorCode IsServiceManifestFile(
            std::wstring const & fileName,
            /* [out] */ bool & result);

        // Continuation tokens are string values passed into Service Fabric subsystems in order to aid with paging.
        // There are situations where continuationTokens are a compilation of different components, but are still passed
        // in as a string. In these cases, we want to take in a string and return a vector of separate parts
        // We use "+" as the designated separator OR a json object.
        // We check first to see if it's a json. If it's not, then we use "+" as a delimiter. Eventually, the "+" will be deprecated.
        //
        // Will return ArgumentNull error if the provided continuation token is empty.
        // Parser assumes that continuation token is URL encoded!
        template <class T>
        static Common::ErrorCode ParseContinuationToken(
            std::wstring const & continuationToken,
            /* [out] */ T & continuationTokenObj);

    public:
        struct Utility
        {
            static void ReadPercentageAttribute(
            Common::XmlReaderUPtr const & xmlReader,
            std::wstring const & attrName,
            std::uint8_t & value);
        };

    private:
        template <typename ElementType>
        static Common::ErrorCode ParseElement(
            std::wstring const & fileName,
            std::wstring const & elementTypeName,
            /* [out] */ ElementType & element);
    };
}
