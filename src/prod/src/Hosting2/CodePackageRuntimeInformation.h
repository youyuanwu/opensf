// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <string>

namespace Hosting2
{
	class CodePackageRuntimeInformation
	{
	public:
		CodePackageRuntimeInformation(std::wstring const & processPath, std::uint32_t processId);

		__declspec(property(get=get_ExePath)) std::wstring const & ExePath;
		std::wstring const & get_ExePath() const;

		__declspec(property(get=get_ProcessId)) std::uint32_t ProcessId;
		std::uint32_t get_ProcessId() const;

	private:
		std::wstring processPath_;
		std::uint32_t processId_;
	};
}
