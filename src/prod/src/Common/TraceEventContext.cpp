// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/TraceEventContext.h"

#include <stddef.h>
#include <strsafe.h>
#include "Common/IntegerTypes.h"

import std;
import opensf.common.tracing;

using namespace Common;

uint16 TraceEventContext::GenerateContextSequenceId(size_t count)
{
    return TraceEvent::GenerateContextSequenceId(count);
}

void TraceEventContext::WriteTraits<LPCWSTR>::Write(TraceEventContext & context, LPCWSTR t)
{
    // Skip invalid strings without asserting: assertions themselves emit traces.
    if (!t) return;
    size_t length = 0;
    while (length < STRSAFE_MAX_CCH && t[length] != L'\0') ++length;
    if (length < STRSAFE_MAX_CCH)
    {
        context.SetEventData(t, (length + 1) * sizeof(WCHAR));
    }
}

namespace
{
    template <class Char>
    void CopyString(TraceEventContext & context, std::basic_string<Char> const & value, size_t maxLength)
    {
        auto const bytes = std::min(value.size(), maxLength) * sizeof(Char);
        auto const size = bytes + sizeof(Char);
        auto buffer = static_cast<char *>(context.GetBuffer(size));
        std::memcpy(buffer, value.data(), bytes);
        // Fields are packed, so a wide terminator may not be aligned.
        std::memset(buffer + bytes, 0, sizeof(Char));
        context.SetEventData(buffer, size);
    }
}

template <>
void TraceEventContext::WriteCopy<std::string>(std::string const & value)
{
    CopyString(*this, value, MaxStringSize);
}

template <>
void TraceEventContext::WriteCopy<std::wstring>(std::wstring const & value)
{
    static_assert(sizeof(wchar_t) == 2);
    CopyString(*this, value, MaxUnicodeStringSize);
}

void* TraceEventContext::GetExternalBuffer(size_t size)
{
    if (size > externalAvailable_)
    {
        constexpr auto limit = std::numeric_limits<size_t>::max() - BufferSize;
        if (size > limit || externalUsed_ > limit - size)
        {
            throw std::bad_alloc();
        }
        auto newBuffer = new char[externalUsed_ + size + BufferSize];

        if (externalUsed_)
        {
            std::memcpy(newBuffer, externalBuffer_, externalUsed_);
            // Only descriptors backed by the old allocation move with it.
            auto const base = reinterpret_cast<ULONGLONG>(externalBuffer_);
            for (size_t i = 0; i < eventIndex_; ++i)
            {
                auto & field = events_[i];
                if (field.Ptr >= base && field.Ptr - base < externalUsed_)
                {
                    field.Ptr = reinterpret_cast<ULONGLONG>(newBuffer + (field.Ptr - base));
                }
            }
            delete[] externalBuffer_;
        }

        externalBuffer_ = newBuffer;
        externalAvailable_ = size + BufferSize;
    }

    auto result = externalBuffer_ + externalUsed_;
    externalUsed_ += size;
    externalAvailable_ -= size;
    return result;
}
