// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/RegistryKey.h"
import opensf.win32.errors;
#include <cstdlib>
#include <ktl.h>
#include <stddef.h>
#include "Common/AssertWF.h"
#include "Common/Environment.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/FabricConstants.h"
#include "Common/File.h"
#include "Common/FileWriter.h"
#include "Common/Global.h"
#include "Common/Path.h"

import std;
import opensf.common.strings;
import opensf.common.formatting;

#define MAX_VALUE_NAME 16383

using namespace Common;

/*  Helper functions  */

ErrorCode SetEtcConfigValue(const std::wstring & name, const std::wstring & value)
{
	std::wstring pathToConfigSetting = Path::Combine(FabricConstants::FabricRegistryKeyPath, name);
	try
	{
		FileWriter fileWriter;
		auto error = fileWriter.TryOpen(pathToConfigSetting);
		if (!error.IsSuccess())
		{
			return ErrorCodeValue::OperationFailed;
		}

		std::string result;
		StringUtility::UnicodeToAnsi(value, result);
		fileWriter << result;
	}
	catch (std::exception const& e)
	{
		return ErrorCodeValue::OperationFailed;
	}

	return ErrorCodeValue::Success;
}

ErrorCode GetEtcConfigValue(const std::wstring & name, /* [out] */ std::wstring & value)
{
	std::wstring pathToConfigSetting = Path::Combine(FabricConstants::FabricRegistryKeyPath, name);
	if (!File::Exists(pathToConfigSetting))
	{
		return ErrorCodeValue::FileNotFound;
	}

	try
	{
		File fileReader;
		auto error = fileReader.TryOpen(pathToConfigSetting, Common::FileMode::Open, Common::FileAccess::Read, Common::FileShare::Read);
		if (!error.IsSuccess())
		{
			return ErrorCodeValue::OperationFailed;
		}

		std::int64_t fileSize = fileReader.size();
		std::size_t size = static_cast<std::size_t>(fileSize);

		std::string text;
		text.resize(size);
		fileReader.Read(&text[0], static_cast<int>(size));
		fileReader.Close();

		StringWriter(value).Write(text);
	}
	catch (std::exception const& e)
	{
		return ErrorCodeValue::OperationFailed;
	}

	return Environment::Expand(value, value);
}

ErrorCode DeleteEtcConfigValue(const std::wstring & name)
{
	std::wstring pathToConfigSetting = Path::Combine(FabricConstants::FabricRegistryKeyPath, name);
	if (!File::Exists(pathToConfigSetting))
	{
		return ErrorCodeValue::FileNotFound;
	}
	try
	{
		// FileWriter opens in create mode, truncating the existing setting.
		FileWriter fileWriter;
		auto error = fileWriter.TryOpen(pathToConfigSetting);
		if (!error.IsSuccess())
		{
			return ErrorCodeValue::OperationFailed;
		}
	}
	catch (std::exception const& e)
	{
		return ErrorCodeValue::OperationFailed;
	}
	return ErrorCodeValue::Success;
}

/*     Public functions exposed via RegistryKey.h		*/


RegistryKey::RegistryKey(std::wstring const & name, bool const readOnly, bool const openExisting)
{
	ErrorCode err = ErrorCodeValue::Success;
	ASSERT_IF(name.compare(FabricConstants::FabricRegistryKeyPath) != 0, "Registry path name did not match expected path.");

	error_ = opensf::win32::Success;
	initialized_ = error_ == opensf::win32::Success;
    existed_ = openExisting == true;
}

RegistryKey::RegistryKey(std::wstring const & name, wchar_t const * machineName, bool const readOnly, bool const openExisting)
{
	Assert::CodingError("Getting registry configuration from remote not supported in linux.");
}

bool RegistryKey::SetValue(std::wstring const & name, std::uint32_t value)
{
	std::wstring valuestr = wformatString("{0}", value);
	ErrorCode err = SetEtcConfigValue(name, valuestr);
	error_ = static_cast<std::uint32_t>(err.ReadValue());
	return IsValid;
}

bool RegistryKey::SetValue(std::wstring const & name, std::wstring const & value, bool typeRegSZ)
{
  // TODO Option for REG_EXPAND_SZ is to be added. Bug 9012047
  (void)typeRegSZ;
  
	ErrorCode err = SetEtcConfigValue(name, value);
	error_ = static_cast<std::uint32_t>(err.ReadValue());
    return  IsValid;
}

bool RegistryKey::SetValue(std::wstring const & name, std::vector<std::wstring> const & value)
{
    std::size_t size = 0;
    for (auto const & item : value)
    {
        size += item.size() + 1;
    }
    size++;

    std::vector<wchar_t> registryValue(size);
    std::size_t index = 0;
    for (auto const & item : value)
    {
        KMemCpySafe(&registryValue[index], (registryValue.size() - index) * sizeof(wchar_t), item.c_str(), item.size() * sizeof(wchar_t));
        index += item.size();
        registryValue[index++] = L'\0';
    }

    registryValue[index++] = L'\0';
	std::wstring valuestr(registryValue.begin(), registryValue.end());
	ErrorCode err = SetEtcConfigValue(name, valuestr);
	error_ = static_cast<std::uint32_t>(err.ReadValue());
    return IsValid;
}

bool RegistryKey::GetValue(std::wstring const & name, std::uint32_t & value)
{
	std::wstring valuestr;
	ErrorCode err = GetEtcConfigValue(name, valuestr);
	error_ = static_cast<std::uint32_t>(err.ReadValue());
	auto text = StringUtility::Utf16ToUtf8(valuestr);
	value = static_cast<std::uint32_t>(std::strtol(text.c_str(), nullptr, 10));
    return  IsValid;
}

bool RegistryKey::GetValue(std::wstring const & name, std::wstring & value)
{
	ErrorCode err = GetEtcConfigValue(name,value);
	error_ = static_cast<std::uint32_t>(err.ReadValue());
    return IsValid;
}

bool RegistryKey::GetValue(std::wstring const & name, std::wstring & value, bool expandEnvironmentStrings)
{
	constexpr std::size_t size = MAX_VALUE_NAME;
	std::wstring val;
	val.resize(size / sizeof(wchar_t)+1);

	ErrorCode err = GetEtcConfigValue(name, val);
	error_ = static_cast<std::uint32_t>(err.ReadValue());

	val.resize(size / sizeof(wchar_t)-1);

	if (expandEnvironmentStrings)
	{
		std::wstring expandedVal;
		if (Environment::ExpandEnvironmentStrings(val, expandedVal))
		{
			val = std::move(expandedVal);
		}
		else
		{
			return false;
		}
	}
	value = val;
	return IsValid;
}

bool RegistryKey::GetValue(std::wstring const & name, std::vector<std::wstring> & value)
{
	std::wstring valuestr;
	ErrorCode err = GetEtcConfigValue(name, valuestr);
	error_ = static_cast<std::uint32_t>(err.ReadValue());

    std::vector<std::wstring> tempValue;
    std::size_t index = 0;
	std::wstring item = std::wstring(&valuestr[index]);
    while (item.size() > 0)
    {
        tempValue.push_back(item);
        index += item.size() + 1;
		item = std::wstring(&valuestr[index]);
    }

    value = std::move(tempValue);
    return true;
}

bool RegistryKey::DeleteValue(std::wstring const & name)
{
	ErrorCode err = DeleteEtcConfigValue(name);
	error_ = static_cast<std::uint32_t>(err.ReadValue());
    return IsValid || error_ == opensf::win32::FileNotFound;
}

bool RegistryKey::DeleteKey()
{
    // nothing to do here
    return IsValid;
}

RegistryKey::~RegistryKey()
{
	// nothing to do here
}
