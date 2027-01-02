//----------------------------------------------------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//----------------------------------------------------------------------------------------------------------------------

#pragma once

#include <string>
#include <vector>

namespace Hosting2
{
    struct NodeAvailableImage
    {
        std::vector<std::wstring> RepoTags;
    };
}