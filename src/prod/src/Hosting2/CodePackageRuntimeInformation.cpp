// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Hosting2/CodePackageRuntimeInformation.h"

import std;

using namespace std;
using namespace Hosting2;

CodePackageRuntimeInformation::CodePackageRuntimeInformation(std::wstring const & processPath, std::uint32_t processId)
	: processPath_(processPath)
	, processId_(processId)
{
}

wstring const & CodePackageRuntimeInformation::get_ExePath() const
{
	return processPath_;
}

std::uint32_t CodePackageRuntimeInformation::get_ProcessId() const
{
	return processId_;
}
