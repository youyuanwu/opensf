// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Guid.h"
#include <opensf/detail/guid_text.h>
#if defined(PLATFORM_UNIX)
#include <uuid/uuid.h>
#else
#include <windows.h>
#include <rpc.h>
#endif
#include <ktl.h>
#include "Common/AssertWF.h"
#include "Common/StringLiteral.h"
#include "Common/Throw.h"

import std;
import opensf.common.strings;
import opensf.common.tracing;

namespace Common
{
    static_assert(sizeof(Guid) == sizeof(KGuid), "KGuid and Common::Guid sizes mismatch");

    StringLiteral Guid::TraceCategory("Guid");

    Guid Guid::empty_ = Guid();

    Guid Guid::NewGuid()
    {
        ::GUID guid;
#if defined(PLATFORM_UNIX)
        static_assert(sizeof(guid) == sizeof(uuid_t));
        uuid_generate(reinterpret_cast<unsigned char *>(&guid));
#else
        CHK_W32(UuidCreate(&guid));
#endif

        return Guid(guid);
    }

    Guid const & Guid::Empty()
    {
        return Guid::empty_;
    }

    Guid::Guid(std::wstring const & value)
    {
        coding_error_assert(TryParse(value, *this));
    }

    Guid::Guid(std::vector<unsigned char> const & bytes)
    {
        ASSERT_IF(bytes.size() != sizeof(guid), "Guid size needs to be 16 bytes");
        KMemCpySafe(&guid, sizeof(guid), bytes.data(), sizeof(guid));
    }

    void Guid::ToBytes(std::vector<unsigned char> & bytes) const
    {
        bytes.resize(sizeof(guid));
        KMemCpySafe(bytes.data(), bytes.size(), &guid, sizeof(guid));
    }

    std::wstring Guid::ToString() const
    {
        auto text = opensf::guid_text::format(guid);
        return {text.begin(), text.end()};
    }

    std::wstring Guid::ToString(char format) const
    {
        switch (format)
        {
        case 'N':
        {
            auto text = opensf::guid_text::format<opensf::guid_text::layout::compact>(guid);
            return {text.begin(), text.end()};
        }
        case 'D':
        {
            return ToString();
        }
        default:
        {
            CODING_ASSERT("Unexpected format {0}", format);
        }
        }
    }

    std::string Guid::ToStringA() const
    {
        auto text = opensf::guid_text::format(guid);
        return {text.begin(), text.end()};
    }

    void Guid::WriteTo (TextWriter& w, FormatOptions const&) const
    {
        w.WriteBuffer(opensf::guid_text::format(guid));
    }

    void Luid::WriteTo (TextWriter& w, FormatOptions const &) const
    {   //TODO: print all the LUID, not only lower part.  
        w.Write("<luid>{0:x}'{1:x}'{2:x}</luid>", 
            luid.Info.Reserved, luid.Info.NetLuidIndex, luid.Info.IfType);
    }

    // Taken from the .NET Framework implementation of System.Guid.GetHashCode
    int Guid::GetHashCode() const
    {
        auto const a = guid.Data1;
        auto const b = guid.Data2;
        auto const c = guid.Data3;
        auto const f = guid.Data4[2];
        auto const k = guid.Data4[7];

        return (a ^ ((b << 0x10) | c)) ^ ((f << 0x18) | k);
    }

    // The only purpose of this is to allow running multiple clusters concurrently
    // on the same machine (e.g. multiple instances of FabricTest) by ensuring
    // a unique KTL shared log ID for different cluster instances.
    //
    // Just use a simple weak hash for now. Use a stronger hash if this isn't
    // good enough for testing purposes.
    //
    Guid Guid::Test_FromStringHashCode(std::wstring const & path)
    {
        auto hashCode = StringUtility::GetHash(path);

        int data1 = 0;
        std::uint16_t data2 = 0;
        std::uint16_t data3 = 0;

        unsigned char data4[8];
        for (auto ix=0; ix<8; ++ix)
        {
            data4[ix] = (hashCode >> ((7-ix) * 8)) & 0xFF;
        }

        return Guid(data1, data2, data3, data4[0], data4[1], data4[2], data4[3], data4[4], data4[5], data4[6], data4[7]);
    }

    bool Guid::TryParse(std::wstring const & value, Guid & guid)
    {
        return opensf::guid_text::parse(std::wstring_view(value), guid.guid);
    }

    bool Guid::TryParse(std::wstring const & value, std::wstring const & traceId, Guid & guid)
    {
        if (!Guid::TryParse(value, guid))
        {
            Trace.WriteWarning(Guid::TraceCategory, traceId, "Invalid guid - {0}", value);
            return false;
        }

        return true;
    }
    
} // end namespace Common
