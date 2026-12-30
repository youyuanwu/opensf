// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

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
            ServicePackageDescription & servicePackage);

        static Common::ErrorCode ParseServiceManifest(
            std::wstring const & fileName,
            ServiceManifestDescription & serviceManifest);

        static Common::ErrorCode ParseConfigSettings(
            std::wstring const & fileName,
            Common::ConfigSettings & configSettings);

        static Common::ErrorCode ParseApplicationManifest(
            std::wstring const & fileName,
            ApplicationManifestDescription & applicationManifest);

        static Common::ErrorCode ParseApplicationPackage(
            std::wstring const & fileName,
            ApplicationPackageDescription & applicationPackage);

        static Common::ErrorCode ParseApplicationInstance(
            std::wstring const & fileName,
            ApplicationInstanceDescription & applicationInstance);

        static Common::ErrorCode ParseInfrastructureDescription(
            std::wstring const & fileName,
            InfrastructureDescription & infrastructureDescription);

        static Common::ErrorCode ParseTargetInformationFileDescription(
            std::wstring const & fileName,
            TargetInformationFileDescription & targetInformationFileDescription);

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
            Common::ComPointer<IFabricCodePackageActivationContext> codePackageActivationContextCPtr,
            Common::ComPointer<IFabricConfigurationPackage> configPackageCPtr,
            std::wstring const & sectionName,
            std::wstring const & hostName);

        static Common::ErrorCode ReadSettingsValue(
            Common::ComPointer<IFabricConfigurationPackage> configPackageCPtr,
            std::wstring const & sectionName,
            std::wstring const & paramName,
            std::wstring & value,
            bool & hasValue);

        static Common::ErrorCode ReadSettingsValue(
            Common::ComPointer<IFabricConfigurationPackage> configPackageCPtr,
            std::wstring const & sectionName,
            std::wstring const & paramName,
            Common::TimeSpan & value,
            bool & hasValue);

        static Common::ErrorCode ReadSettingsValue(
            Common::ComPointer<IFabricConfigurationPackage> configPackageCPtr,
            std::wstring const & sectionName,
            std::wstring const & paramName,
            int64 & value,
            bool & hasValue);

        static Common::ErrorCode ReadSettingsValue(
            Common::ComPointer<IFabricConfigurationPackage> configPackageCPtr,
            std::wstring const & sectionName,
            std::wstring const & paramName,
            int & value,
            bool & hasValue);

        static Common::ErrorCode ReadSettingsValue(
            Common::ComPointer<IFabricConfigurationPackage> configPackageCPtr,
            std::wstring const & sectionName,
            std::wstring const & paramName,
            bool & value,
            bool & hasValue);

        static Common::ErrorCode ReadSettingsValue(
            Common::ComPointer<IFabricConfigurationPackage2> configPackageCPtr,
            std::wstring const & sectionName,
            std::wstring const & paramPrefix,
            std::map<std::wstring, std::wstring> & values,
            bool & hasValue);

        static Common::ErrorCode IsServiceManifestFile(
            std::wstring const & fileName,
            bool & result);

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
            T & continuationTokenObj);

    public:
        struct Utility
        {
            static void ReadPercentageAttribute(
            Common::XmlReaderUPtr const & xmlReader,
            std::wstring const & attrName,
            ::byte & value);
        };

    private:
        template <typename ElementType>
        static Common::ErrorCode ParseElement(
            std::wstring const & fileName,
            std::wstring const & elementTypeName,
            ElementType & element);
    };
}
