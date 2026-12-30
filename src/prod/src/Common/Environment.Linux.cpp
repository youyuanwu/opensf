// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Environment.h"
#include "Common/AssertWF.h"
#include "Common/CommonConfig.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/Path.h"

import std;
import opensf.common.strings;
import opensf.os.system;

namespace Common
{
    using namespace std;

    ErrorCode Environment::GetModuleFileName2(ModuleHandle, /* [out] */ wstring & moduleFileName)
    {
        auto path = opensf::os::executable_path();
        if (!path) return ErrorCode::FromErrno(path.error().value());
        StringUtility::Utf8ToUtf16(path->native(), moduleFileName);
        return ErrorCodeValue::Success;
    }

    std::wstring Environment::GetObjectFolder()
    {
        auto objFolder = CommonConfig::GetConfig().ObjectFolder;
        if (!objFolder.empty()) return objFolder;

        auto base = L"/tmp";
        objFolder = Path::Combine(base, L".service.fabric");
        Invariant(!objFolder.empty());
        return objFolder;
    }

} // end namespace Common
