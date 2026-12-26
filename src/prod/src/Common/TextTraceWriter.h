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
#include <type_traits>
#include "Common/LogLevel.h"
#include "Common/macro.h"
#include "Common/StdFormat.h"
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

		void operator()(StringLiteral type, std::wstring const & id, StringLiteral text) const;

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
			WriteChecked(this, type, {}, format.get(), args...);
		}

		template <class... Args>
		void Fmt(StringLiteral type, std::wstring const & id, std::format_string<Args...> format, Args &&... args) const
		{
			WriteChecked(this, type, id, format.get(), args...);
		}

		// A wide literal can be either the ID or the format, so name the ID form explicitly.
		template <class... Args>
		void FmtWide(StringLiteral type, std::wformat_string<Args...> format, Args &&... args) const
		{
			WriteChecked(this, type, {}, format.get(), args...);
		}

		template <class... Args>
		void FmtWideWithId(StringLiteral type, std::wstring const & id, std::wformat_string<Args...> format, Args &&... args) const
		{
			WriteChecked(this, type, id, format.get(), args...);
		}

		void WriteLegacy(StringLiteral type, std::wstring const & id, StringLiteral format, std::span<VariableArgument const> args) const;

	private:
		friend class TextLevelTraceWriter;

		template <class T>
		static T & TraceArgument(T & value)
		{
			if constexpr (std::is_same_v<std::remove_cv_t<T>, ErrorCode>)
			{
				// Match VariableArgument's read even when all sinks are disabled.
				value.ReadValue();
			}
			return value;
		}

		template <class Char, class... Args>
		static void WriteChecked(TextTraceWriter const * writer, StringLiteral type, std::wstring const & id,
			std::basic_string_view<Char> format, Args &... args)
		{
			using Context = std::conditional_t<std::is_same_v<Char, char>, std::format_context, std::wformat_context>;
			auto packed = std::make_format_args<Context>(TraceArgument(args)...);
			if (writer)
			{
				writer->WriteFormatted(type, id, format, packed);
			}
		}

		void WriteFormatted(StringLiteral type, std::wstring const & id, std::string_view format, std::format_args args) const;
		void WriteFormatted(StringLiteral type, std::wstring const & id, std::wstring_view format, std::wformat_args args) const;

		template <class Format>
		void WriteIfEnabled(StringLiteral type, std::wstring const & id, Format format) const;

		TraceEvent & event_;
	};

	namespace detail
	{
		template <class... Args>
		void WriteLegacyTrace(TextTraceWriter const * writer, StringLiteral type, std::wstring const & id, StringLiteral format, Args const &... args)
		{
			// Unlike the literal overload, these helpers always parse the format.
			std::array<VariableArgument, sizeof...(Args)> arguments{args...};
			if (writer)
			{
				writer->WriteLegacy(type, id, format, arguments);
			}
		}

		template <class... Args>
		void WriteLegacyTrace(TextTraceWriter const * writer, StringLiteral type, StringLiteral format, Args const &... args)
		{
			WriteLegacyTrace(writer, type, std::wstring(), format, args...);
		}
	}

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

		template <class... Args>
		void operator()(LogLevel::Enum level, StringLiteral type, Args const &... args) const
		{
			detail::WriteLegacyTrace(Select(level), type, args...);
		}

		template <class... Args>
		void Fmt(LogLevel::Enum level, StringLiteral type, std::format_string<Args...> format, Args &&... args) const
		{
			TextTraceWriter::WriteChecked(Select(level), type, {}, format.get(), args...);
		}

		template <class... Args>
		void Fmt(LogLevel::Enum level, StringLiteral type, std::wstring const & id, std::format_string<Args...> format, Args &&... args) const
		{
			TextTraceWriter::WriteChecked(Select(level), type, id, format.get(), args...);
		}

		template <class... Args>
		void FmtWide(LogLevel::Enum level, StringLiteral type, std::wformat_string<Args...> format, Args &&... args) const
		{
			TextTraceWriter::WriteChecked(Select(level), type, {}, format.get(), args...);
		}

		template <class... Args>
		void FmtWideWithId(LogLevel::Enum level, StringLiteral type, std::wstring const & id, std::wformat_string<Args...> format, Args &&... args) const
		{
			TextTraceWriter::WriteChecked(Select(level), type, id, format.get(), args...);
		}

	private:
		TextTraceWriter const * Select(LogLevel::Enum level) const;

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

	template <class... Args>
	void TraceError(TraceTaskCodes::Enum taskId, StringLiteral type, Args const &... args)
	{
		auto writer = TraceProvider::GetSingleton()->GetTextEventWriter(taskId, LogLevel::Error);
		detail::WriteLegacyTrace(&writer, type, args...);
	}

	template <class... Args>
	void TraceWarning(TraceTaskCodes::Enum taskId, StringLiteral type, Args const &... args)
	{
		auto writer = TraceProvider::GetSingleton()->GetTextEventWriter(taskId, LogLevel::Warning);
		detail::WriteLegacyTrace(&writer, type, args...);
	}

	template <class... Args>
	void TraceInfo(TraceTaskCodes::Enum taskId, StringLiteral type, Args const &... args)
	{
		auto writer = TraceProvider::GetSingleton()->GetTextEventWriter(taskId, LogLevel::Info);
		detail::WriteLegacyTrace(&writer, type, args...);
	}

	template <class... Args>
	void TraceNoise(TraceTaskCodes::Enum taskId, StringLiteral type, Args const &... args)
	{
		auto writer = TraceProvider::GetSingleton()->GetTextEventWriter(taskId, LogLevel::Noise);
		detail::WriteLegacyTrace(&writer, type, args...);
	}

	VOID ServiceFabricKtlTraceCallback(
		__in LPCWSTR typeText,
		__in USHORT level,
		__in LPCSTR textA);

}

extern Common::TextTraceComponent<Common::TraceTaskCodes::General> Trace;
