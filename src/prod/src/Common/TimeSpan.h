// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <cmath>
#include <iosfwd>

struct FabricSerializationHelper;

namespace Common
{
    // Fwd Declarations
    class FormatOptions;
    class TraceEvent;
    class TraceEventContext;
    class TextWriter;

    class TimeSpan
    {
    public:
        TimeSpan() : ticks_() {}

        __declspec (property(get=get_Milliseconds)) int Milliseconds;
        __declspec (property(get=get_Seconds))      int Seconds;
        __declspec (property(get=get_Minutes))      int Minutes;
        __declspec (property(get=get_Hours))        int Hours;
        __declspec (property(get=get_Days))         int Days;
        __declspec (property(get=get_Ticks))        std::int64_t Ticks;

        bool operator == (TimeSpan const& rhs) const { return ticks_ == rhs.ticks_; }
        bool operator != (TimeSpan const& rhs) const { return ticks_ != rhs.ticks_; }
        bool operator < (TimeSpan const& rhs) const { return ticks_ < rhs.ticks_; }
        bool operator > (TimeSpan const& rhs) const { return ticks_ > rhs.ticks_; }
        bool operator >= (TimeSpan const& rhs) const { return ticks_ >= rhs.ticks_; }
        bool operator <= (TimeSpan const& rhs) const { return ticks_ <= rhs.ticks_; }

        TimeSpan operator+ (TimeSpan const& rhs) const
        {
            return TimeSpan(this->ticks_ + rhs.ticks_);
        }

        TimeSpan operator- (TimeSpan const& rhs) const
        {
            return TimeSpan(this->ticks_ - rhs.ticks_);
        }

        TimeSpan operator / (unsigned int divisor) const
        {
            return TimeSpan ( this->ticks_ / divisor );
        }

        friend double operator / (double a, TimeSpan b) 
        {
            return (a * static_cast<double>(TimeSpan::TicksPerSecond) / static_cast<double>(b.ticks_));
        }

        std::uint64_t TotalPositiveMilliseconds() const;
        std::int64_t TotalRoundedMinutes() const;
        TimeSpan AddWithMaxAndMinValueCheck (TimeSpan const& rhs) const;
        TimeSpan SubtractWithMaxAndMinValueCheck (TimeSpan const& rhs) const;
        std::wstring ToString() const;
        std::wstring ToIsoString() const;
        static bool TryFromIsoString(std::wstring & str, /* [out] */ TimeSpan &);
        void WriteTo(TextWriter& w, FormatOptions const &) const;

        int get_Milliseconds() const 
        { 
            return static_cast<int>( (ticks_ / TicksPerMillisecond) % 1000) ;
        }

        double get_SecondsWithFraction() const
        {
            return std::fmod((((double)ticks_) / TicksPerSecond), 60);
        }

        int get_Seconds() const 
        { 
            return static_cast<int>( (ticks_ / TicksPerSecond) % 60) ;
        }

        int get_Minutes() const 
        { 
            return static_cast<int>( (ticks_ / TicksPerMinute) % 60) ;
        }

        int get_Hours() const 
        { 
            return static_cast<int>( (ticks_ / TicksPerHour) % 24) ;
        }

        int get_Days() const 
        { 
            return static_cast<int>(ticks_ / TicksPerDay) ;
        }

        std::int64_t get_Ticks() const
        {
            return ticks_;
        }

        std::int64_t TotalMilliseconds() const
        {
            return (ticks_ / TicksPerMillisecond);
        }

        std::int64_t TotalSeconds() const
        {
            return (ticks_ / TicksPerSecond);
        }

        double TotalMillisecondsAsDouble() const
        {
            return ticks_ / static_cast<double>(TicksPerMillisecond);
        }

        static TimeSpan FromMilliseconds(double value) {
            return CreateTimespanWithRangeCheck(value, TicksPerMillisecond);
        }

        static TimeSpan FromSeconds(double value) {
            return CreateTimespanWithRangeCheck(value, TicksPerSecond);
        }

        static TimeSpan FromMinutes(double value) {
            return CreateTimespanWithRangeCheck(value, TicksPerMinute);
        }

        static TimeSpan FromHours(double value) {
            return CreateTimespanWithRangeCheck(value, TicksPerHour);
        }

        static TimeSpan FromTicks(std::int64_t value) {
            return TimeSpan(value);
        }

        static TimeSpan const Zero;
        static TimeSpan const MaxValue;
        static TimeSpan const MinValue;
        static std::int64_t const TicksPerMillisecond = 10000;
        static std::int64_t const TicksPerSecond = TicksPerMillisecond * 1000;
        static std::int64_t const TicksPerMinute = TicksPerSecond * 60;
        static std::int64_t const TicksPerHour = TicksPerMinute * 60;
        static std::int64_t const TicksPerDay = TicksPerHour * 24;
        static std::int64_t const TicksPerMonth = TicksPerDay * 30;// Default to 30 days per month, may have accuracy issue that one might use 31
        static std::int64_t const TicksPerYear = TicksPerMonth * 12;

        friend class DateTime;

        friend struct ::FabricSerializationHelper;

        static std::string AddField(Common::TraceEvent & traceEvent, std::string const & name);

        void FillEventData(Common::TraceEventContext & context) const;

    private:
        explicit TimeSpan(std::int64_t ticks) : ticks_(ticks) {}

        static TimeSpan CreateTimespanWithRangeCheck(double value, std::int64_t scale);

        std::int64_t ticks_;

    };

    inline double operator / (TimeSpan const & lhs, TimeSpan const & rhs)
    {
        return static_cast<double>(lhs.Ticks) / static_cast<double>(rhs.Ticks);
    }
};
