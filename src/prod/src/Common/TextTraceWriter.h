// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <array>
#include <format>
#include <span>
#include <string>
#include <string_view>
#include "Common/LogLevel.h"
#include "Common/macro.h"
#include "Common/StringLiteral.h"
#include "Common/Trace.h"
#include "Common/TraceEvent.h"
#include "Common/TraceTaskCodes.h"
#include "Common/VariableArgument.h"

namespace Common
{
	class TextTraceWriter
	{
		DENY_COPY_ASSIGNMENT(TextTraceWriter);

	public:
		TextTraceWriter(TraceEvent & textEvent)
			: event_(textEvent)
		{
		}

		TextTraceWriter(TraceTaskCodes::Enum taskId, LogLevel::Enum level)
			: event_(TraceProvider::StaticInit_Singleton()->GetTextEvent(taskId, level))
		{
		}

		void operator()(StringLiteral type, StringLiteral format) const
		{
			// The no-id overload historically supplies an empty first insertion.
			operator()(type, std::wstring(), format, std::wstring());
		}

		template <class... Args>
		void operator()(StringLiteral type, StringLiteral format, Args const &... args) const
		{
			operator()(type, std::wstring(), format, args...);
		}

		template <class... Args>
		void operator()(StringLiteral type, std::wstring const & id, StringLiteral format, Args const &... args) const
		{
			// Legacy conversions (notably ErrorCode::ReadValue) precede sink filtering.
			std::array<VariableArgument, sizeof...(Args)> arguments{args...};
			WriteLegacy(type, id, format, arguments);
		}

		template <class... Args>
		void Fmt(StringLiteral type, std::format_string<Args...> format, Args &&... args) const
		{
			WriteFormatted(type, {}, format.get(), std::make_format_args(args...));
		}

		template <class... Args>
		void Fmt(StringLiteral type, std::wstring const & id, std::format_string<Args...> format, Args &&... args) const
		{
			WriteFormatted(type, id, format.get(), std::make_format_args(args...));
		}

		// A wide literal can be either the ID or the format, so name the ID form explicitly.
		template <class... Args>
		void FmtWide(StringLiteral type, std::wformat_string<Args...> format, Args &&... args) const
		{
			WriteFormatted(type, {}, format.get(), std::make_wformat_args(args...));
		}

		template <class... Args>
		void FmtWideWithId(StringLiteral type, std::wstring const & id, std::wformat_string<Args...> format, Args &&... args) const
		{
			WriteFormatted(type, id, format.get(), std::make_wformat_args(args...));
		}

	private:
		void WriteLegacy(StringLiteral type, std::wstring const & id, StringLiteral format, std::span<VariableArgument const> args) const;
		void WriteFormatted(StringLiteral type, std::wstring const & id, std::string_view format, std::format_args args) const;
		void WriteFormatted(StringLiteral type, std::wstring const & id, std::wstring_view format, std::wformat_args args) const;

		template <class Format>
		void WriteIfEnabled(StringLiteral type, std::wstring const & id, Format format) const;

		TraceEvent & event_;
	};

	class TextLevelTraceWriter
	{
		DENY_COPY(TextLevelTraceWriter);

	public:
		TextLevelTraceWriter(TraceTaskCodes::Enum taskId)
			: errorEvent_(TraceProvider::StaticInit_Singleton()->GetTextEventWriter(taskId, LogLevel::Error)),
			warningEvent_(TraceProvider::StaticInit_Singleton()->GetTextEventWriter(taskId, LogLevel::Warning)),
			infoEvent_(TraceProvider::StaticInit_Singleton()->GetTextEventWriter(taskId, LogLevel::Info)),
			noiseEvent_(TraceProvider::StaticInit_Singleton()->GetTextEventWriter(taskId, LogLevel::Noise))
		{
		}

		void operator()(
			LogLevel::Enum level,
			StringLiteral type,
			StringLiteral format,
			VariableArgument const & a0 = VariableArgument(),
			VariableArgument const & a1 = VariableArgument(),
			VariableArgument const & a2 = VariableArgument(),
			VariableArgument const & a3 = VariableArgument(),
			VariableArgument const & a4 = VariableArgument(),
			VariableArgument const & a5 = VariableArgument(),
			VariableArgument const & a6 = VariableArgument(),
			VariableArgument const & a7 = VariableArgument(),
			VariableArgument const & a8 = VariableArgument()) const
		{
			switch (level)
			{
			case LogLevel::Error: errorEvent_(type, std::wstring(), format, a0, a1, a2, a3, a4, a5, a6, a7, a8); break;
			case LogLevel::Warning: warningEvent_(type, std::wstring(), format, a0, a1, a2, a3, a4, a5, a6, a7, a8); break;
			case LogLevel::Info: infoEvent_(type, std::wstring(), format, a0, a1, a2, a3, a4, a5, a6, a7, a8); break;
			case LogLevel::Noise: noiseEvent_(type, std::wstring(), format, a0, a1, a2, a3, a4, a5, a6, a7, a8); break;
			}
		}

		void operator()(
			LogLevel::Enum level,
			StringLiteral type,
			std::wstring const & id,
			StringLiteral format,
			VariableArgument const & a0 = VariableArgument(),
			VariableArgument const & a1 = VariableArgument(),
			VariableArgument const & a2 = VariableArgument(),
			VariableArgument const & a3 = VariableArgument(),
			VariableArgument const & a4 = VariableArgument(),
			VariableArgument const & a5 = VariableArgument(),
			VariableArgument const & a6 = VariableArgument(),
			VariableArgument const & a7 = VariableArgument(),
			VariableArgument const & a8 = VariableArgument()) const
		{
			switch (level)
			{
			case LogLevel::Error: errorEvent_(type, id, format, a0, a1, a2, a3, a4, a5, a6, a7, a8); break;
			case LogLevel::Warning: warningEvent_(type, id, format, a0, a1, a2, a3, a4, a5, a6, a7, a8); break;
			case LogLevel::Info: infoEvent_(type, id, format, a0, a1, a2, a3, a4, a5, a6, a7, a8); break;
			case LogLevel::Noise: noiseEvent_(type, id, format, a0, a1, a2, a3, a4, a5, a6, a7, a8); break;
			}
		}

	private:
		TextTraceWriter errorEvent_;
		TextTraceWriter warningEvent_;
		TextTraceWriter infoEvent_;
		TextTraceWriter noiseEvent_;
	};


#pragma region ( TextTraceComponent )
	template <TraceTaskCodes::Enum id>
	class TextTraceComponent
	{
	public:
		static const TextTraceWriter WriteError;
		static const TextTraceWriter WriteWarning;
		static const TextTraceWriter WriteInfo;
		static const TextTraceWriter WriteNoise;
		static const TextLevelTraceWriter WriteTrace;
	};

	template <TraceTaskCodes::Enum id> const TextTraceWriter TextTraceComponent<id>::WriteError(id, LogLevel::Error);
	template <TraceTaskCodes::Enum id> const TextTraceWriter TextTraceComponent<id>::WriteWarning(id, LogLevel::Warning);
	template <TraceTaskCodes::Enum id> const TextTraceWriter TextTraceComponent<id>::WriteInfo(id, LogLevel::Info);
	template <TraceTaskCodes::Enum id> const TextTraceWriter TextTraceComponent<id>::WriteNoise(id, LogLevel::Noise);
	template <TraceTaskCodes::Enum id> const TextLevelTraceWriter TextTraceComponent<id>::WriteTrace(id);
#pragma endregion

#pragma region ( TraceError )

	void TraceError(
		TraceTaskCodes::Enum taskId,
		StringLiteral type,
		StringLiteral format,
		VariableArgument const & a0 = VariableArgument(),
		VariableArgument const & a1 = VariableArgument(),
		VariableArgument const & a2 = VariableArgument(),
		VariableArgument const & a3 = VariableArgument(),
		VariableArgument const & a4 = VariableArgument(),
		VariableArgument const & a5 = VariableArgument(),
		VariableArgument const & a6 = VariableArgument(),
		VariableArgument const & a7 = VariableArgument(),
		VariableArgument const & a8 = VariableArgument());

	void TraceError(
		TraceTaskCodes::Enum taskId,
		StringLiteral type,
		std::wstring const & id,
		StringLiteral format,
		VariableArgument const & a0 = VariableArgument(),
		VariableArgument const & a1 = VariableArgument(),
		VariableArgument const & a2 = VariableArgument(),
		VariableArgument const & a3 = VariableArgument(),
		VariableArgument const & a4 = VariableArgument(),
		VariableArgument const & a5 = VariableArgument(),
		VariableArgument const & a6 = VariableArgument(),
		VariableArgument const & a7 = VariableArgument(),
		VariableArgument const & a8 = VariableArgument());
#pragma endregion

#pragma region ( TraceWarning )
	void TraceWarning(
		TraceTaskCodes::Enum taskId,
		StringLiteral type,
		StringLiteral format,
		VariableArgument const & a0 = VariableArgument(),
		VariableArgument const & a1 = VariableArgument(),
		VariableArgument const & a2 = VariableArgument(),
		VariableArgument const & a3 = VariableArgument(),
		VariableArgument const & a4 = VariableArgument(),
		VariableArgument const & a5 = VariableArgument(),
		VariableArgument const & a6 = VariableArgument(),
		VariableArgument const & a7 = VariableArgument(),
		VariableArgument const & a8 = VariableArgument());

	void TraceWarning(
		TraceTaskCodes::Enum taskId,
		StringLiteral type,
		std::wstring const & id,
		StringLiteral format,
		VariableArgument const & a0 = VariableArgument(),
		VariableArgument const & a1 = VariableArgument(),
		VariableArgument const & a2 = VariableArgument(),
		VariableArgument const & a3 = VariableArgument(),
		VariableArgument const & a4 = VariableArgument(),
		VariableArgument const & a5 = VariableArgument(),
		VariableArgument const & a6 = VariableArgument(),
		VariableArgument const & a7 = VariableArgument(),
		VariableArgument const & a8 = VariableArgument());
#pragma endregion

#pragma region ( TraceInfo )
	void TraceInfo(
		TraceTaskCodes::Enum taskId,
		StringLiteral type,
		StringLiteral format,
		VariableArgument const & a0 = VariableArgument(),
		VariableArgument const & a1 = VariableArgument(),
		VariableArgument const & a2 = VariableArgument(),
		VariableArgument const & a3 = VariableArgument(),
		VariableArgument const & a4 = VariableArgument(),
		VariableArgument const & a5 = VariableArgument(),
		VariableArgument const & a6 = VariableArgument(),
		VariableArgument const & a7 = VariableArgument(),
		VariableArgument const & a8 = VariableArgument());

	void TraceInfo(
		TraceTaskCodes::Enum taskId,
		StringLiteral type,
		std::wstring const & id,
		StringLiteral format,
		VariableArgument const & a0 = VariableArgument(),
		VariableArgument const & a1 = VariableArgument(),
		VariableArgument const & a2 = VariableArgument(),
		VariableArgument const & a3 = VariableArgument(),
		VariableArgument const & a4 = VariableArgument(),
		VariableArgument const & a5 = VariableArgument(),
		VariableArgument const & a6 = VariableArgument(),
		VariableArgument const & a7 = VariableArgument(),
		VariableArgument const & a8 = VariableArgument());
#pragma endregion

#pragma region ( TraceNoise )
	void TraceNoise(
		TraceTaskCodes::Enum taskId,
		StringLiteral type,
		StringLiteral format,
		VariableArgument const & a0 = VariableArgument(),
		VariableArgument const & a1 = VariableArgument(),
		VariableArgument const & a2 = VariableArgument(),
		VariableArgument const & a3 = VariableArgument(),
		VariableArgument const & a4 = VariableArgument(),
		VariableArgument const & a5 = VariableArgument(),
		VariableArgument const & a6 = VariableArgument(),
		VariableArgument const & a7 = VariableArgument(),
		VariableArgument const & a8 = VariableArgument());

	void TraceNoise(
		TraceTaskCodes::Enum taskId,
		StringLiteral type,
		std::wstring const & id,
		StringLiteral format,
		VariableArgument const & a0 = VariableArgument(),
		VariableArgument const & a1 = VariableArgument(),
		VariableArgument const & a2 = VariableArgument(),
		VariableArgument const & a3 = VariableArgument(),
		VariableArgument const & a4 = VariableArgument(),
		VariableArgument const & a5 = VariableArgument(),
		VariableArgument const & a6 = VariableArgument(),
		VariableArgument const & a7 = VariableArgument(),
		VariableArgument const & a8 = VariableArgument());
#pragma endregion

	VOID ServiceFabricKtlTraceCallback(
		__in LPCWSTR typeText,
		__in USHORT level,
		__in LPCSTR textA);

}

extern Common::TextTraceComponent<Common::TraceTaskCodes::General> Trace;
