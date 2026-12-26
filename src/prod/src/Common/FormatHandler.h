// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <string>
#include "Common/StringLiteral.h"
#include "Common/TextWriter.h"
#include "Common/VariableArgument.h"

namespace Common
{
	namespace detail
	{
		struct format_handler
		{
			template <typename T>
			std::string operator () (T const & t) const
			{
				std::string result;
				StringWriterA w(result);
				w.Write(t);
				return result;
			}

			std::string operator () (
				StringLiteral format,
				VariableArgument const & arg0,
				VariableArgument const & arg1 = VariableArgument(),
				VariableArgument const & arg2 = VariableArgument(),
				VariableArgument const & arg3 = VariableArgument(),
				VariableArgument const & arg4 = VariableArgument(),
				VariableArgument const & arg5 = VariableArgument(),
				VariableArgument const & arg6 = VariableArgument(),
				VariableArgument const & arg7 = VariableArgument(),
				VariableArgument const & arg8 = VariableArgument(),
				VariableArgument const & arg9 = VariableArgument(),
				VariableArgument const & arg10 = VariableArgument(),
				VariableArgument const & arg11 = VariableArgument(),
				VariableArgument const & arg12 = VariableArgument(),
				VariableArgument const & arg13 = VariableArgument()) const;
		};

		struct wformat_handler
		{
			template <typename T>
			std::wstring operator () (T const & t) const
			{
				std::wstring result;
				StringWriter w(result);
				w.Write(t);
				return result;
			}

			std::wstring operator () (
				StringLiteral format,
				VariableArgument const & arg0,
				VariableArgument const & arg1 = VariableArgument(),
				VariableArgument const & arg2 = VariableArgument(),
				VariableArgument const & arg3 = VariableArgument(),
				VariableArgument const & arg4 = VariableArgument(),
				VariableArgument const & arg5 = VariableArgument(),
				VariableArgument const & arg6 = VariableArgument(),
				VariableArgument const & arg7 = VariableArgument(),
				VariableArgument const & arg8 = VariableArgument(),
				VariableArgument const & arg9 = VariableArgument(),
				VariableArgument const & arg10 = VariableArgument(),
				VariableArgument const & arg11 = VariableArgument(),
				VariableArgument const & arg12 = VariableArgument(),
				VariableArgument const & arg13 = VariableArgument()) const;

			std::wstring operator () (
				std::wstring const & wformat,
				VariableArgument const & arg0,
				VariableArgument const & arg1 = VariableArgument(),
				VariableArgument const & arg2 = VariableArgument(),
				VariableArgument const & arg3 = VariableArgument(),
				VariableArgument const & arg4 = VariableArgument(),
				VariableArgument const & arg5 = VariableArgument(),
				VariableArgument const & arg6 = VariableArgument(),
				VariableArgument const & arg7 = VariableArgument(),
				VariableArgument const & arg8 = VariableArgument(),
				VariableArgument const & arg9 = VariableArgument(),
				VariableArgument const & arg10 = VariableArgument(),
				VariableArgument const & arg11 = VariableArgument(),
				VariableArgument const & arg12 = VariableArgument(),
				VariableArgument const & arg13 = VariableArgument()) const;
		};
	}
	extern detail::format_handler & formatString;
	extern detail::wformat_handler & wformatString;
}
