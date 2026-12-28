// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Common { class TextWriter; }

namespace ServiceModel::UpgradeType
{
    enum Enum
    {
        Invalid = 0,
        Rolling = 1,
        Rolling_ForceRestart = 2,
        Rolling_NotificationOnly = 3,
        LastValidEnum = Rolling_NotificationOnly
    };

    void WriteToTextWriter(Common::TextWriter & w, Enum const & val);
}
