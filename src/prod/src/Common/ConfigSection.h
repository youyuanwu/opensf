// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <map>
#include <string>
#include "Common/ConfigParameter.h"
#include "Common/StringUtility.h"
#include "Common/XmlFwd.h"

struct FABRIC_CONFIGURATION_SECTION;

namespace Common
{
    class FormatOptions;
    class ScopedHeap;
    class TextWriter;

    // <Settings><Section ...>
    struct ConfigSettings;
    struct ConfigSection
    {
    public:
        ConfigSection();
        ConfigSection(ConfigSection const & other);
        ConfigSection(ConfigSection && other);

        ConfigSection const & operator = (ConfigSection const & other);
        ConfigSection const & operator = (ConfigSection && other);

        bool operator == (ConfigSection const & other) const;
        bool operator != (ConfigSection const & other) const;

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        void ToPublicApi(/* [in] */ ScopedHeap & heap, /* [out] */ FABRIC_CONFIGURATION_SECTION & section) const;
        void Merge(ConfigSection const & other);

        void Set(ConfigParameter && parameter);

        void clear();
    public:
        std::wstring Name;
        std::map<std::wstring, ConfigParameter, Common::IsLessCaseInsensitiveComparer<std::wstring>> Parameters;

    private:
        friend struct ConfigSettings;

        void ReadFromXml(Common::XmlReaderUPtr const &);
        bool TryAddParameter(ConfigParameter && parameter);
    };
}
