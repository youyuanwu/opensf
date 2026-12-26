// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/IntegerTypes.h"

import std;
import opensf.common.formatting;
import opensf.hosting.ipc;

using namespace std;
using namespace Common;
using namespace Hosting2;

DeleteContainerImagesRequest::DeleteContainerImagesRequest()
    : containerImages_()
    , timeoutTicks_()
{
}

DeleteContainerImagesRequest::DeleteContainerImagesRequest(
    std::vector<wstring> const & containerImages,
    int64 timeoutTicks)
    : containerImages_(containerImages)
    , timeoutTicks_(timeoutTicks)
{
}

void DeleteContainerImagesRequest::WriteTo(TextWriter & w, FormatOptions const &) const
{
    w.Write("Container Images { ");

    for (auto image : containerImages_)
    {
        w.Write("Image = {0}", image);
    }

    w.Write("TimeoutTicks = {0}", timeoutTicks_);
    w.Write("}");
}
