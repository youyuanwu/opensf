// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Common { class TextWriter; }

namespace ServiceModel::CodePackageIsolationPolicyType
{
    enum Enum
    {
        Invalid = 0,
        SharedDomain = 1,
        DedicatedDomain = 2,
        DedicatedProcess = 3,
        Container = 4
    };

    void WriteToTextWriter(Common::TextWriter & w, Enum const & val);
}
