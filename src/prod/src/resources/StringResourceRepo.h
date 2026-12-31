// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#if defined(PLATFORM_UNIX)
#include <map>
#include <string>

class StringResourceRepo
{
private:
    std::map<int, std::wstring> resourceMap_;
public:
    static StringResourceRepo *Get_Singleton();

    void AddResource(int id, std::wstring const& str);

    std::wstring GetResource(int id);

    StringResourceRepo();
};
#endif

