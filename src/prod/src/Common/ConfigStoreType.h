// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <iosfwd>

namespace Common
{
    class TextWriter;

    namespace ConfigStoreType
    {
        enum Enum
        {
            Unknown = 0,

            // CFG/INI style settings loaded from FabricConfig.cfg or other CFG files
            Cfg = 1,

            // Deployment package settings loaded from Fabric.Config.x\Settings.xml
            Package = 2,

            // Settings in a file with the same format as Settings.xml
            SettingsFile = 3,

            // Empty settings when CFG and Package stores are not located
            None = 4,
        };

        std::wstring ToString(Enum const & val);
        void WriteToTextWriter(Common::TextWriter & w, Enum const & val);
    }
}
