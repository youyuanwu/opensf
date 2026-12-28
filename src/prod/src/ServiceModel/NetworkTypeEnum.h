// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Common { class TextWriter; }

namespace ServiceModel::NetworkType
{
    enum Enum
    {
        Other = 0,
        Open = 1,
        Isolated = 2
    };

    void WriteToTextWriter(Common::TextWriter & w, Enum const & val);
}
