// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <ctime>
#include <string>
#include "Common/TimeSpan.h"

struct FabricSerializationHelper;

namespace Common
{
    class FormatOptions;
    class TextWriter;

    class DateTime
    {
    public:
        DateTime() : ticks_ (0) {} 
        explicit DateTime (std::wstring const & str) : ticks_ (Parse(str).ticks_) {}
        explicit DateTime(std::int64_t ticks) : ticks_(ticks) {}

        __declspec (property(get = get_Ticks))      std::int64_t Ticks;

        TimeSpan operator- (DateTime const& rhs) const;
        bool operator == (DateTime const& rhs) const { return ticks_ == rhs.ticks_; }
        bool operator != (DateTime const& rhs) const { return ticks_ != rhs.ticks_; }
        bool operator < (DateTime const& rhs) const { return ticks_ < rhs.ticks_; }
        bool operator > (DateTime const& rhs) const { return ticks_ > rhs.ticks_; }
        bool operator >= (DateTime const& rhs) const { return ticks_ >= rhs.ticks_; }
        bool operator <= (DateTime const& rhs) const { return ticks_ <= rhs.ticks_; }

        TimeSpan RemainingDuration () const;
        DateTime AddWithMaxValueCheck (TimeSpan rhs) const;
        DateTime SubtractWithMaxValueCheck (TimeSpan rhs) const;
        TimeSpan SubtractWithMaxValueCheck (DateTime const & rhs) const;
        bool TryGetCalendarTime(std::tm & result, bool local = false) const;
        std::wstring ToString(bool utc = true) const;
        void WriteTo(TextWriter& w, FormatOptions const &) const;
        std::wstring ToIsoString();

        bool IsValid() const { return ticks_ != 0; }

        DateTime operator+ (TimeSpan const& rhs) const
        {
            return DateTime (this->ticks_ + rhs.ticks_);
        }

        DateTime operator- (TimeSpan const& rhs) const
        {
            return DateTime (this->ticks_ - rhs.ticks_);
        }

        TimeSpan UnSafeRemainingDuration () const
        {
            return *this - Now();
        }

        std::int64_t get_Ticks() const
        {
            return ticks_;
        }

        static DateTime Now() { return get_Now() ; }
        static DateTime get_Now();
        static DateTime Parse (std::wstring const & str);
        static bool TryParse (std::wstring const & str, /* [out] */ DateTime & result);

        static DateTime FromUnixTime(std::int64_t seconds, std::int64_t nanoseconds);
        static DateTime const Zero;
        static DateTime const MaxValue;

        friend struct ::FabricSerializationHelper;

    private:
        std::int64_t SafeAdd (std::int64_t lhsTicks, std::int64_t rhsTicks) const;
        std::int64_t ticks_;
    };
};
