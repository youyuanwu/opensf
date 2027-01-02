// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

export module opensf.ktl.text:datetime;
import std;
import opensf.ktl.memory;
import :strings;

export namespace ktl::time
{
    using ticks = std::chrono::duration<std::int64_t, std::ratio<1, 10'000'000>>;
    using timestamp = std::chrono::sys_time<ticks>;
    inline constexpr timestamp epoch =
        std::chrono::sys_days{std::chrono::year{1601}/1/1};
}

export class KDateTime;

export class KDuration
{
public:
    constexpr KDuration() = default;
    constexpr KDuration(/* [in] */ std::int64_t ticks) : _duration(ticks) {}
    constexpr operator std::int64_t() const { return _duration.count(); }
    constexpr bool IsValid() const { return _duration != ktl::time::ticks::zero(); }
    constexpr auto operator<=>(KDuration const&) const = default;
    constexpr KDuration operator+(KDuration other) const { return (_duration + other._duration).count(); }
    constexpr KDuration& operator+=(KDuration other) { _duration += other._duration; return *this; }

    void SetSeconds(/* [in] */ std::int32_t seconds) { _duration = std::chrono::seconds(seconds); }
    void SetMilliseconds(/* [in] */ std::int32_t milliseconds) { _duration = std::chrono::milliseconds(milliseconds); }
    std::int64_t Seconds() const { return std::chrono::duration_cast<std::chrono::seconds>(_duration).count(); }
    std::int64_t Milliseconds() const { return std::chrono::duration_cast<std::chrono::milliseconds>(_duration).count(); }

    ktl::StatusCode ToString(/* [in] */ KAllocator& allocator, /* [out] */ KString::SPtr& result) const
    {
        auto text = KString::Create(allocator, KStringView::MaxIso8601Duration);
        if (!text) { return ktl::status::insufficient_resources; }
        if (!text->ToDurationFromTime(_duration.count())) { return ktl::status::internal_error; }
        result = std::move(text);
        return ktl::status::success;
    }

    bool FromString(/* [in] */ KStringView const& text)
    {
        std::int64_t ticks;
        if (!text.ToTimeFromDuration(ticks)) { return false; }
        _duration = ktl::time::ticks(ticks);
        return true;
    }

private:
    friend class KDateTime;
    ktl::time::ticks _duration{};
};

export class KDateTime
{
public:
    constexpr KDateTime() = default;
    constexpr KDateTime(/* [in] */ std::int64_t ticks) : _value(ktl::time::epoch + ktl::time::ticks(ticks)) {}
    static KDateTime Now()
    {
        KDateTime now;
        now._value = std::chrono::floor<ktl::time::ticks>(std::chrono::system_clock::now());
        return now;
    }
    constexpr operator std::int64_t() const { return (_value - ktl::time::epoch).count(); }
    constexpr bool IsValid() const { return _value != ktl::time::epoch; }
    constexpr auto operator<=>(KDateTime const&) const = default;
    constexpr KDuration operator-(KDateTime other) const { return (_value - other._value).count(); }
    constexpr KDateTime operator+(KDuration duration) const { auto result = *this; return result += duration; }
    constexpr KDateTime& operator+=(KDuration duration) { _value += duration._duration; return *this; }

    void NormalizeToSeconds() { _value = std::chrono::floor<std::chrono::seconds>(_value); }
    void NormalizeToMilliseconds() { _value = std::chrono::floor<std::chrono::milliseconds>(_value); }

    ktl::StatusCode ToString(/* [in] */ KAllocator& allocator, /* [out] */ KString::SPtr& result) const
    {
        auto text = KString::Create(allocator, KStringView::MaxIso8601DateTime);
        if (!text) { return ktl::status::insufficient_resources; }
        if (!text->FromSystemTimeToIso8601(*this)) { return ktl::status::internal_error; }
        text->SetNullTerminator();
        result = std::move(text);
        return ktl::status::success;
    }

private:
    ktl::time::timestamp _value = ktl::time::epoch;
};
