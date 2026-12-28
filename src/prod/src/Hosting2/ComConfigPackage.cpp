// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <list>
#include "Common/StringUtility.h"
#include "Common/Win32Types.h"
#include "Common/ScopedHeap.h"

module opensf.hosting.packages;

import std;
import opensf.common.error;
import opensf.fabrictypes;
import opensf.servicemodel.manifest;
import opensf.servicemodel.security;

using namespace std;
using namespace Common;
using namespace ServiceModel;
using namespace Hosting2;

ComConfigPackage::ComConfigPackage(
    ConfigPackageDescription const & configPackageDescription,
    wstring const& serviceManifestName,
    wstring const& serviceManifestVersion,
    wstring const & path,
    ConfigSettings const & settings)
    : heap_(),
    configPackageDescription_(),
    path_(path),
    configSettings_()
{
    configPackageDescription_ = heap_.AddItem<FABRIC_CONFIGURATION_PACKAGE_DESCRIPTION>();
    configPackageDescription.ToPublicApi(heap_, serviceManifestName, serviceManifestVersion, *configPackageDescription_);

    configSettings_ = heap_.AddItem<FABRIC_CONFIGURATION_SETTINGS>();
    settings.ToPublicApi(heap_, *configSettings_);
}

ComConfigPackage::~ComConfigPackage()
{
}

const FABRIC_CONFIGURATION_PACKAGE_DESCRIPTION * ComConfigPackage::get_Description(void)
{
    return configPackageDescription_.GetRawPointer();
}

wchar_t const * ComConfigPackage::get_Path()
{
    return path_.c_str();
}

const FABRIC_CONFIGURATION_SETTINGS * ComConfigPackage::get_Settings(void)
{
    return configSettings_.GetRawPointer();
}

Win32Long ComConfigPackage::GetSection(
    /* [in] */ wchar_t const * sectionName,
    /* [retval][out] */ const FABRIC_CONFIGURATION_SECTION **bufferedValue)
{
    if ((sectionName == nullptr) || (bufferedValue == nullptr))
    {
        return ComUtility::OnPublicApiReturn(HResultValues::ArgumentNull);
    }

    return FindSection(configSettings_.GetRawPointer(), sectionName, bufferedValue);
}

Win32Long ComConfigPackage::GetValue(
    /* [in] */ wchar_t const * sectionName,
    /* [in] */ wchar_t const * parameterName,
    /* [out] */ uint8_t *isEncrypted,
    /* [retval][out] */ wchar_t const **bufferedValue)
{
    if ((sectionName == nullptr) || (parameterName == nullptr) || (bufferedValue == nullptr))
    {
        return ComUtility::OnPublicApiReturn(HResultValues::ArgumentNull);
    }

    const FABRIC_CONFIGURATION_SECTION * section;
    auto hr = FindSection(configSettings_.GetRawPointer(), sectionName, &section);
    if (hr < 0)
    {
        return hr;
    }

    const FABRIC_CONFIGURATION_PARAMETER * parameter;
    hr = FindParameter(section, parameterName, &parameter);
    if (hr < 0)
    {
        return hr;
    }

    *isEncrypted = parameter->IsEncrypted;
    *bufferedValue = parameter->Value;

    return HResultValues::Success;
}

Win32Long ComConfigPackage::GetValues(
    /* [in] */ wchar_t const * sectionName,
    /* [in] */ wchar_t const * parameterPrefix,
    /* [out, retval] */ FABRIC_CONFIGURATION_PARAMETER_LIST ** bufferedValue)
{
    if ((sectionName == nullptr) || (parameterPrefix == nullptr) || (bufferedValue == nullptr))
    {
        return ComUtility::OnPublicApiReturn(HResultValues::ArgumentNull);
    }

    const FABRIC_CONFIGURATION_SECTION * section;
    auto hr = FindSection(configSettings_.GetRawPointer(), sectionName, &section);
    if (hr < 0)
    {
        return hr;
    }

    std::list<FABRIC_CONFIGURATION_PARAMETER> values;

    for (size_t ix = 0; ix < section->Parameters->Count; ++ix)
    {
        if (StringUtility::StartsWithCaseInsensitive<wstring>(section->Parameters->Items[ix].Name, parameterPrefix))
        {
            values.emplace_back(section->Parameters->Items[ix]);
        }
    }

    if (values.empty())
    {
        return ::FABRIC_E_CONFIGURATION_PARAMETER_NOT_FOUND;
    }

    auto parameterList = heap_.AddItem<FABRIC_CONFIGURATION_PARAMETER_LIST>();
    parameterList->Count = static_cast<Win32ULong>(values.size());
    auto parameterItems = heap_.AddArray<FABRIC_CONFIGURATION_PARAMETER>(values.size());
    parameterList->Items = parameterItems.GetRawArray();
    int i = 0;
    for (auto iter = values.begin(); iter != values.end(); ++iter)
    {
        parameterItems[i] = *iter;
        i++;
    }

    *bufferedValue = parameterList.GetRawPointer();

    return HResultValues::Success;
}

Win32Long ComConfigPackage::DecryptValue(
    /* [in] */ wchar_t const * encryptedValue,
    /* [out, retval] */ IFabricStringResult ** decryptedValue)
{
    if(encryptedValue == nullptr)
    {
        return ComUtility::OnPublicApiReturn(HResultValues::ArgumentNull);
    }

    SecureString result;
    ErrorCode error = CryptoUtility::DecryptText(std::wstring(encryptedValue), result);

    if(error.IsSuccess())
    {
        return ComSecureStringResult::ReturnStringResult(result, decryptedValue);
    }
    else
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }
}

Win32Long ComConfigPackage::FindSection(
    const FABRIC_CONFIGURATION_SETTINGS * settings,
    wchar_t const * sectionName,
    const FABRIC_CONFIGURATION_SECTION **section)
{
    for(size_t ix = 0; ix < settings->Sections->Count; ++ix)
    {
        if (StringUtility::AreEqualCaseInsensitive(sectionName, settings->Sections->Items[ix].Name))
        {
            *section = &settings->Sections->Items[ix];
            return HResultValues::Success;
        }
    }

    return ::FABRIC_E_CONFIGURATION_SECTION_NOT_FOUND;
}

Win32Long ComConfigPackage::FindParameter(
    const FABRIC_CONFIGURATION_SECTION * section,
    wchar_t const * parameterName,
    const FABRIC_CONFIGURATION_PARAMETER **parameter)
{
    for(size_t ix = 0; ix < section->Parameters->Count; ++ix)
    {
        if (StringUtility::AreEqualCaseInsensitive(parameterName, section->Parameters->Items[ix].Name))
        {
            *parameter = &section->Parameters->Items[ix];
            return HResultValues::Success;
        }
    }

    return ::FABRIC_E_CONFIGURATION_PARAMETER_NOT_FOUND;
}

