import std;
import boost.ut;
import opensf.ktl.text;
import opensf.ktl.uri;

using boost::ut::expect;
using boost::ut::fatal;
using ktl::status::succeeded;

static_assert(std::is_constructible_v<KStringView, opensf::utf16::counted_string const&>);
static_assert(!std::is_constructible_v<KStringViewA, opensf::utf16::counted_string const&>);

void CheckModuleText(KAllocator& allocator)
{
    wchar_t units[]{L'a', 0, L'b'};
    KStringView view(units, 3, 3);
    auto descriptor = view.ToUNICODE_STRING();
    KWString owned(allocator, descriptor);
    KString::SPtr shared;
    expect(succeeded(KString::Create(shared, allocator, descriptor))) << fatal;
    auto expected = K_DefaultHashFunction(KMemRef(sizeof(units), units));
    expect(K_DefaultHashFunction(view) == expected && K_DefaultHashFunction(owned) == expected);
    expect(K_DefaultHashFunction(shared) == expected && shared->AsView() == owned.AsView());

    KSharedBufferString::SPtr mapped;
    expect(succeeded(KSharedBufferString::Create(mapped, view, allocator))) << fatal;
    units[2] = L'c';
    expect(mapped->AsView() == owned.AsView() && mapped->AsView() != view.AsView());

    KLocalStringA<8> narrow;
    expect(narrow.CopyFrom(KStringViewA("0x1f"))) << fatal;
    std::uint64_t number = 0;
    expect(narrow.ToULONGLONG(number) && number == 31);
}

void CheckClocks()
{
    using namespace std::chrono;
    using ticks = duration<std::int64_t, std::ratio<1, 10'000'000>>;
    constexpr std::int64_t unixEpoch = 116444736000000000LL;
    KLocalStringA<32> text;
    expect(text.FromSystemTimeToIso8601(0)) << fatal;
    expect(text.Compare(KStringViewA("1601-01-01T00:00:00Z")) == 0) << fatal;
    expect(text.FromSystemTimeToIso8601(unixEpoch - 1)) << fatal;
    expect(text.Compare(KStringViewA("1969-12-31T23:59:59Z")) == 0) << fatal;
    expect(text.FromSystemTimeToIso8601(unixEpoch + 951782400LL * ticks::period::den)) << fatal;
    expect(text.Compare(KStringViewA("2000-02-29T00:00:00Z")) == 0) << fatal;

    auto utc = [] { return duration_cast<ticks>(system_clock::now().time_since_epoch()).count(); };
    auto start = utc();
    auto now = static_cast<std::int64_t>(KDateTime::Now()) - unixEpoch;
    expect(start <= now && now <= utc()) << fatal;

    KDuration interval;
    interval.SetSeconds(86'400);
    auto tomorrow = KDateTime(unixEpoch + 1234) + interval;
    tomorrow.NormalizeToMilliseconds();
    expect((tomorrow - KDateTime(unixEpoch)).Milliseconds() == 86'400'000) << fatal;
    expect(static_cast<std::int64_t>(tomorrow) == unixEpoch + 864'000'000'000LL) << fatal;

    auto& allocator = KtlSystem::GlobalNonPagedAllocator();
    KString::SPtr formatted;
    expect(succeeded(tomorrow.ToString(allocator, formatted))) << fatal;
    expect(formatted->AsView() == L"1970-01-02T00:00:00Z" && formatted->IsNullTerminated());
    expect(interval.FromString(L"PT0.0000001S") && interval == KDuration(1)) << fatal;
    expect(tomorrow + interval > tomorrow);
    expect(succeeded(interval.ToString(allocator, formatted)) && formatted->AsView() == L"PT0.0000001S");
}

void CheckParsedUri(KAllocator& allocator)
{
    std::wstring input = L"fabric://[::1]:8080/a/b?x=1;y=2#z";
    KDynUri uri(KStringView(input.data()), allocator);
    input.clear();
    expect(uri.IsValid() && uri.GetPort() == 8080 && uri.Get(KUriView::eHost).AsView() == L"::1") << fatal;
    KStringView key, value;
    expect(uri.GetQueryStringParam(1, key, value) && key.AsView() == L"y" && value.AsView() == L"2") << fatal;

    KUri::SPtr shared;
    expect(succeeded(KUri::Create(uri, allocator, shared))) << fatal;
    KUri::CSPtr readOnly;
    expect(succeeded(KUri::Create(uri, allocator, readOnly))) << fatal;
    auto hash = K_DefaultHashFunction(uri.Get(KUriView::eRaw));
    expect(K_DefaultHashFunction(uri) == hash && K_DefaultHashFunction(std::as_const(uri)) == hash);
    expect(succeeded(uri.Set(uri.Get(KUriView::ePath)))) << fatal;
    expect(K_DefaultHashFunction(shared) == hash && K_DefaultHashFunction(readOnly) == hash);
    expect(uri.IsRelative() && uri.GetSegmentCount() == 2 && !uri.GetQueryStringParamCount()) << fatal;
    expect(uri.GetSegment(1, value) && value.AsView() == L"b") << fatal;
    expect(succeeded(uri.Set(L"item?x=y&malformed")) && !uri.HasStandardQueryString()) << fatal;
    expect(!uri.GetQueryStringParamCount() && uri.Get(KUriView::ePath).AsView() == L"item") << fatal;
    expect(!KUriView(L"http://host:4294967296").IsValid()) << fatal;
    expect(!KUriView(L"http://[::1").IsValid()) << fatal;
}
