// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <iosfwd>
#include "Common/GlobalFwd.h"

namespace Common
{
    class FormatOptions;
    class TextWriter;
    class TraceEvent;
    class TraceEventContext;
}

#define DECLARE_ENUM_STRUCTURED_TRACE( enumClassName ) \
    class Trace \
    { \
    public: \
        Trace(Enum e) : enum_(e) { } \
        void WriteTo(Common::TextWriter& w, Common::FormatOptions const&) const; \
        static std::string AddField(Common::TraceEvent & traceEvent, std::string const & name); \
        void FillEventData(Common::TraceEventContext & context) const; \
    private: \
        class Initializer \
        { \
        public: \
            Initializer(); \
        }; \
        static Common::Global<Initializer> GlobalInitializer; \
        Enum enum_; \
    };
