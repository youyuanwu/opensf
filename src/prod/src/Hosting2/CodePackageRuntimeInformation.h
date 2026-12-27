// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <string>
#include "Common/Win32Types.h"

namespace Hosting2
{
	class CodePackageRuntimeInformation
	{
	public:
		CodePackageRuntimeInformation(std::wstring const & processPath, Common::Win32ULong processId);

		__declspec(property(get=get_ExePath)) std::wstring const & ExePath;
		std::wstring const & get_ExePath() const;

		__declspec(property(get=get_ProcessId)) Common::Win32ULong ProcessId;
		Common::Win32ULong get_ProcessId() const;

	private:
		std::wstring processPath_;
		Common::Win32ULong processId_;
	};
}
