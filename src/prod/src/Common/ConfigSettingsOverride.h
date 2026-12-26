// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <map>
#include <string>
#include "Common/ConfigSectionOverride.h"
#include "Common/ErrorCode.h"
#include "Common/StringUtility.h"
#include "Common/XmlReader.h"
#include "Common/XmlWriter.h"

namespace Common
{
    class FormatOptions;
    class TextWriter;

    // <ConfigOverrides ...><Settings>
    struct ConfigOverrideDescription;
    struct ConfigSettingsOverride
    {
    public:
        ConfigSettingsOverride();
        ConfigSettingsOverride(ConfigSettingsOverride const & other);
        ConfigSettingsOverride(ConfigSettingsOverride && other);

        ConfigSettingsOverride const & operator = (ConfigSettingsOverride const & other);
        ConfigSettingsOverride const & operator = (ConfigSettingsOverride && other);

        bool operator == (ConfigSettingsOverride const & other) const;
        bool operator != (ConfigSettingsOverride const & other) const;

        void WriteTo(TextWriter & w, FormatOptions const &) const;

        void clear();
    public:
        std::map<std::wstring, ConfigSectionOverride, IsLessCaseInsensitiveComparer<std::wstring>> Sections;

    private:
        friend struct ConfigOverrideDescription;

        void ReadFromXml(Common::XmlReaderUPtr const &);
		Common::ErrorCode WriteToXml(Common::XmlWriterUPtr const & xmlWriter);
        bool TryAddSection(ConfigSectionOverride && section);
    };
}
