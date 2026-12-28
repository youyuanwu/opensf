// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Common { class TextWriter; }

namespace Management::ImageStore::CopyFlag
{
    enum Enum
    {
        Invalid = 0,
        Echo = 1, // Keep extra files in destination folders.
        Overwrite = 2, // Delete the destination and copy afresh.
    };

    void WriteToTextWriter(Common::TextWriter & w, Enum const & val);
}
