// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/TextTraceWriter.h"
#include <format>
#include <span>
#include <string>
#include <string_view>
#include <windows.h>
#include "Common/CommonConfig.h"
#include "Common/FormatHandler.h"
#include "Common/LogLevel.h"
#include "Common/ParameterValidator.h"
#include "Common/StringLiteral.h"
#include "Common/StringUtility.h"
#include "Common/TextWriter.h"
#include "Common/TraceTaskCodes.h"
#include "Common/VariableArgument.h"

using namespace std;

namespace Common
{
	template <class Format>
	void TextTraceWriter::WriteIfEnabled(StringLiteral type, std::wstring const & id, Format format) const
	{
		bool const useETW = event_.IsETWSinkEnabled();
		bool const useFile = event_.IsFileSinkEnabled();
		bool const useConsole = event_.IsConsoleSinkEnabled();
		if (useETW || useFile || useConsole)
		{
			event_.WriteTextEvent(type, id, format(), useETW, useFile, useConsole);
		}
	}

	void TextTraceWriter::operator()(StringLiteral type, std::wstring const & id, StringLiteral text) const
	{
		WriteIfEnabled(type, id, [&] { return wformatString(text); });
	}

	void TextTraceWriter::WriteLegacy(StringLiteral type, std::wstring const & id, StringLiteral format, std::span<VariableArgument const> args) const
	{
		WriteIfEnabled(type, id, [&]
		{
			std::wstring text;
			StringWriter(text).WriteFormat(format, args);
			return text;
		});
	}

	void TextTraceWriter::WriteFormatted(StringLiteral type, std::wstring const & id, std::string_view format, std::format_args args) const
	{
		WriteIfEnabled(type, id, [&] { return StringUtility::Utf8ToUtf16(std::vformat(format, args)); });
	}

	void TextTraceWriter::WriteFormatted(StringLiteral type, std::wstring const & id, std::wstring_view format, std::wformat_args args) const
	{
		WriteIfEnabled(type, id, [&] { return std::vformat(format, args); });
	}

	TextTraceWriter const * TextLevelTraceWriter::Select(LogLevel::Enum level) const
	{
		switch (level)
		{
		case LogLevel::Error: return &errorEvent_;
		case LogLevel::Warning: return &warningEvent_;
		case LogLevel::Info: return &infoEvent_;
		case LogLevel::Noise: return &noiseEvent_;
		default: return nullptr;
		}
	}

	//
	// This is a callback that is used by KTL to include its traces
	// into the Service Fabric trace stream. Use
	// KtlSystem::RegisterServiceFabricKtlTraceCallback to pass this to
	// KTL
	//
	VOID ServiceFabricKtlTraceCallback(
		__in LPCWSTR typeText,
		__in USHORT level,
		__in LPCSTR textA)
	{
		wstring parsed_typeText;
		auto parseHResult = StringUtility::LpcwstrToWstring(typeText, false, parsed_typeText);
		if (FAILED(parseHResult))
		{
			return;
		}

		// TODO: Is there a better way to convert TextA. Can we pass that
		// to the Trace apis ?
		std::wstring textW = Common::StringUtility::ToWString(textA);
		LPCWSTR text = textW.c_str();

		std::wstring parsed_text;
		{
			auto parseHResult2 = StringUtility::LpcwstrToWstring(text, false, Common::ParameterValidator::MinStringSize, CommonConfig::GetConfig().MaxLongStringSize, parsed_text); \
				if (FAILED(parseHResult2))
				{
					return;
				}
		}

		LogLevel::Enum logLevel = (LogLevel::Enum)(level);
		std::wstring wsType = parsed_typeText;

		std::string sType(wsType.begin(), wsType.end());

		StringLiteral const type(sType.c_str(), sType.c_str() + sType.length());
		switch (logLevel)
		{
		case LogLevel::Enum::Critical:
		case LogLevel::Enum::Error:
			TraceError(TraceTaskCodes::Ktl, type, "{0}", parsed_text);
			break;
		case LogLevel::Enum::Info:
			TraceInfo(TraceTaskCodes::Ktl, type, "{0}", parsed_text);
			break;
		case LogLevel::Enum::Noise:
			TraceNoise(TraceTaskCodes::Ktl, type, "{0}", parsed_text);
			break;
		case LogLevel::Enum::Warning:
			TraceWarning(TraceTaskCodes::Ktl, type, "{0}", parsed_text);
			break;
		default:
			TraceInfo(TraceTaskCodes::Ktl, type, "{0}", parsed_text);
			break;
		};
	}
}