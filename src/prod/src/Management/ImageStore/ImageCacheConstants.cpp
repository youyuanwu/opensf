// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Global.h"
#include "ImageCacheConstants.h"

import std;
import opensf.common.tracing;

using namespace std;
using namespace Common;
using namespace Management;
using namespace ImageCache;

GlobalWString Constants::ArchiveMarkerFileName = make_global<wstring>(L"_.zip");