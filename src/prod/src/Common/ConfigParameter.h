// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <string>
#include <FabricTypes.h>
#include <sal.h>
#include "Common/ScopedHeap.h"
#include "Common/XmlReader.h"

namespace Common
{
    class FormatOptions;
    class TextWriter;

    // <Settings><Section ..><Parameter .../>
    struct ConfigSection;
    struct ConfigParameter
    {
    public:
        ConfigParameter();
        ConfigParameter(ConfigParameter const & other);
        ConfigParameter(ConfigParameter && other);

        ConfigParameter & operator = (ConfigParameter const & other) = default;
        ConfigParameter & operator = (ConfigParameter && other) = default;

        bool operator == (ConfigParameter const & other) const;
        bool operator != (ConfigParameter const & other) const;

        void WriteTo(TextWriter & w, FormatOptions const &) const;

        void ToPublicApi(__in ScopedHeap & heap, __out FABRIC_CONFIGURATION_PARAMETER & publicParameter) const;

        void clear();
    public:
        std::wstring Name;
        std::wstring Value;
        bool MustOverride;
        bool IsEncrypted;
        std::wstring Type;

    private:
        friend struct ConfigSection;

        void ReadFromXml(Common::XmlReaderUPtr const &);
    };
}
