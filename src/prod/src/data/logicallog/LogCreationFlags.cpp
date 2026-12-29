// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <string_view>
#include "Common/TextWriter.h"

import opensf.data.log;

namespace Data
{
    namespace Log
    {
        void WriteToTextWriter(Common::TextWriter & w, LogCreationFlags const & e)
        {
            switch (e)
            {
            case LogCreationFlags::UseNonSparseFile: w.WriteBuffer(std::string_view("UseNonSparseFile")); return;
            case LogCreationFlags::UseSparseFile: w.WriteBuffer(std::string_view("UseSparseFile")); return;
            }
            w.WriteBuffer(std::string_view("LogCreationFlags("));
            w.WriteNumber(static_cast<std::uint32_t>(e), Common::null_format, false);
            w.WriteChar(')');
        }
    }
}
