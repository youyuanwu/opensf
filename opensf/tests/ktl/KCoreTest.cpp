#include <cstdint>
#include <cstring>
#include <type_traits>
#include <KtlAbi.h>
#ifdef __IID_DEFINED__
#error Native KTL ABI must not import the SDK
#endif
import opensf.win32.scalars;

static_assert(std::is_same_v<opensf::guid, GUID> && std::is_same_v<opensf::guid, IID>);
static_assert(std::is_same_v<decltype(GUID{} == GUID{}), int>);
extern "C" const IID IID_IUnknown;

// Native KTL headers must not depend on SDK aliases.
#pragma GCC poison BOOL BOOLEAN BYTE UCHAR SHORT USHORT LONG ULONG DWORD LONGLONG ULONGLONG
#pragma GCC poison PVOID PUCHAR PULONG PCHAR PSTR LPCSTR PWSTR PWCHAR LPCWSTR PCWSTR LPWSTR
#pragma GCC poison ULONG_PTR PULONG_PTR INT_PTR LPDWORD LPOVERLAPPED
#pragma GCC poison HANDLE OVERLAPPED PBOOLEAN GUID IID REFGUID IsEqualGUID
#pragma GCC poison NTSTATUS NT_SUCCESS NT_ERROR
#pragma GCC poison UNICODE_STRING PUNICODE_STRING EVENT_TYPE NotificationEvent SynchronizationEvent
#include <ktl.h>
#include <ktrace.h>
#include <kPriorityQueue.h>

import std;
import opensf.os.system;

#if defined(STATUS_SUCCESS) || defined(STATUS_PENDING) || defined(K_STATUS_NOT_STARTED)
#error Native KTL must not export status macros
#endif

static void CheckClocks()
{
    using namespace std::chrono;
    using ticks = duration<std::int64_t, std::ratio<1, 10'000'000>>;
    constexpr std::int64_t unixEpoch = 116444736000000000LL;
    KLocalStringA<32> text;
    KInvariant(text.FromSystemTimeToIso8601(0));
    KInvariant(text.Compare(KStringViewA("1601-01-01T00:00:00Z")) == 0);
    KInvariant(text.FromSystemTimeToIso8601(unixEpoch - 1));
    KInvariant(text.Compare(KStringViewA("1969-12-31T23:59:59Z")) == 0);
    KInvariant(text.FromSystemTimeToIso8601(unixEpoch + 951782400LL * ticks::period::den));
    KInvariant(text.Compare(KStringViewA("2000-02-29T00:00:00Z")) == 0);

    auto utc = [] { return duration_cast<ticks>(system_clock::now().time_since_epoch()).count(); };
    auto start = utc();
    auto now = static_cast<std::int64_t>(KDateTime::Now()) - unixEpoch;
    KInvariant(start <= now && now <= utc());

    KDuration interval;
    interval.SetSeconds(86'400);
    auto tomorrow = KDateTime(unixEpoch + 1234) + interval;
    tomorrow.NormalizeToMilliseconds();
    KInvariant((tomorrow - KDateTime(unixEpoch)).Milliseconds() == 86'400'000);
    KInvariant(static_cast<std::int64_t>(tomorrow) == unixEpoch + 864'000'000'000LL);
}

static void CheckVariantStorage(KAllocator& allocator)
{
    static_assert(!std::is_constructible_v<KVariant, void*>);
    for (bool flag : {false, true})
    {
        KVariant logical(flag);
        KInvariant(logical.Type() == KVariant::Type_BOOLEAN && static_cast<bool>(logical) == flag);
        KVariant legacy(static_cast<std::uint8_t>(flag));
        KInvariant(legacy.Type() == KVariant::Type_BOOLEAN && static_cast<std::uint8_t>(legacy) == flag);
        std::int32_t integer = 42;
        KInvariant(!logical.Convert(integer) && integer == 42);
        KInvariant(KVariant(static_cast<int>(flag)).Type() == KVariant::Type_LONG);

        KString::SPtr text;
        KInvariant(logical.ToString(allocator, text) && text->AsView() == (flag ? L"TRUE" : L"FALSE"));
        auto parsed = KVariant::Create(*text, KVariant::Type_BOOLEAN, allocator);
        KInvariant(parsed.Type() == KVariant::Type_BOOLEAN && static_cast<bool>(std::as_const(parsed)) == flag);
    }
    KVariant identifier(opensf::guid{});
    opensf::guid* record = identifier;
    opensf::guid const* readOnly = identifier;
    record->Data1 = 17;
    KInvariant(readOnly->Data1 == 17 && static_cast<opensf::guid>(identifier).Data1 == 17);
    bool parsed = false;
    KInvariant(KStringViewA("TrUe").ToBOOLEAN(parsed) && parsed);
    KInvariant(!KStringView(L"false!").ToBOOLEAN(parsed) && parsed);
    KInvariant(KStringView(L"0").ToBOOLEAN(parsed) && !parsed);
    KInvariant(KStringViewA("1").ToBOOLEAN(parsed) && parsed);
    KInvariant(KVariant::Create(KStringView(L"2"), KVariant::Type_BOOLEAN, allocator).Status() == STATUS_INVALID_PARAMETER);

    auto number = KVariant::Create(KStringView(L"18446744073709551615"), KVariant::Type_ULONGLONG, allocator);
    KInvariant(number.Type() == KVariant::Type_ULONGLONG && static_cast<std::uint64_t>(number) == UINT64_MAX);
    auto invalid = KVariant::Create(KStringView(L"18446744073709551616"), KVariant::Type_ULONGLONG, allocator);
    KInvariant(!invalid && invalid.Status() == STATUS_OBJECT_TYPE_MISMATCH);

    WCHAR source[] = {L'a', 0, L'b', 0};
    auto value = KVariant::Create(KStringView(source, 4, 3), KVariant::Type_KBuffer_SPtr, allocator);
    KInvariant(value.Type() == KVariant::Type_KBuffer_SPtr);
    KVariant clone;
    KInvariant(value.CloneTo(clone, allocator));
    KBuffer::SPtr original = value;
    KBuffer::SPtr copy = clone;
    KInvariant(copy != original && copy->QuerySize() == sizeof(source));
    KInvariant(std::memcmp(copy->GetBuffer(), source, sizeof(source)) == 0);
    value = KString::SPtr{};
    KInvariant(value.CloneTo(clone, allocator) && clone.IsNull() && clone.IsSPtr() && !clone.IsEmpty());
}

static void CheckBitmapRuns()
{
    std::uint64_t storage[2]{};
    KBitmap bitmap(storage, sizeof(storage), 128);
    KInvariant(ktl::status::succeeded(bitmap.Status()));
    bitmap.SetBits(62, 5);
    bool set = false;
    KInvariant(bitmap.QueryRunLength(62, set) == 5 && set);
    KInvariant(bitmap.QueryRunLength(67, set) == 61 && !set);
    KInvariant(bitmap.QueryPrecedingRunLength(67, set) == 5 && set);
}

static void CheckHashTable(KAllocator& allocator)
{
    auto hash = +[](std::uint32_t const&) -> std::uint32_t { return 1; };
    auto equal = +[](std::uint32_t const& a, std::uint32_t const& b) -> std::uint8_t { return a % 100 == b % 100; };
    KHashTable<std::uint32_t, std::uint32_t> table(1, hash, equal, allocator);
    for (std::uint32_t key = 0; key < 40; ++key) { KInvariant(table.Put(key, key, false) == STATUS_SUCCESS); }
    std::uint32_t previous = 0;
    KInvariant(table.Put(103, 99, false, &previous) == STATUS_OBJECT_NAME_COLLISION && previous == 3);
    KInvariant(table.Put(103, 99, true, &previous) == STATUS_OBJECT_NAME_EXISTS && previous == 3);
    std::uint32_t* stored = nullptr;
    KInvariant(table.GetPtr(3, stored) == STATUS_SUCCESS && *stored == 99);
    KInvariant(ktl::status::succeeded(table.Resize(200)) && *stored == 99);
    std::uint32_t key, value;
    while (table.Next(key, value) == STATUS_SUCCESS)
    {
        KInvariant(table.Remove(key, &previous) == STATUS_SUCCESS && previous == value);
    }
    KInvariant(table.Count() == 0 && table.Remove(3) == STATUS_NOT_FOUND);
}

static void CheckCallbacks(KAllocator& allocator)
{
    struct Left { int offset = 100; };
    struct Right { int offset = 7; int Add(int n) { return offset + n; } };
    struct Both : Left, Right {} target;
    KDelegate<int(int)> callback(&target, &Right::Add);
    KInvariant(callback(4) == 11);
    callback.Bind(&target, +[](void* context, int n) { return static_cast<Both*>(context)->Left::offset + n; });
    KInvariant(callback(4) == 104);

    struct Receiver
    {
        KEvent done;
        int sum = 0;
        void Run(int a, int b, int c, int d) { sum = a + b + c + d; done.SetEvent(); }
    } receiver;
    {
        KDeferredJump<void(int, int, int, int)> jump(receiver, &Receiver::Run, allocator);
        KInvariant(ktl::status::succeeded(jump(1, 2, 3, 4)));
    }
    KInvariant(receiver.done.WaitUntilSet(5000) && receiver.sum == 10);
}

static void CheckGuidStrings(KAllocator& allocator)
{
    KGuid first, second;
    first.CreateNew();
    second.CreateNew();
    KInvariant(first != second);
    auto raw = std::bit_cast<std::array<std::uint8_t, 16>>(static_cast<opensf::guid const&>(first));
    KInvariant((raw[6] & 0xf0) == 0x40 && (raw[8] & 0xc0) == 0x80);

    constexpr opensf::guid unknown{0, 0, 0, {0xc0, 0, 0, 0, 0, 0, 0, 0x46}};
    KInvariant(IID_IUnknown == unknown);
    KGuid copy(IID_IUnknown);
    static_assert(std::is_same_v<decltype(copy == unknown), bool>);
    static_assert(std::is_same_v<decltype(copy.IsNull()), bool>);
    KInvariant(copy == unknown && !copy.IsNull());
    copy.Data4[7] ^= 1;
    KInvariant(copy != unknown && static_cast<opensf::guid const&>(copy) != unknown);
    copy.SetToNull();
    KInvariant(copy.IsNull());
    copy = unknown;
    KInvariant(copy == unknown);

    KGuid guid(0x0123abcd, 0x45ef, 0x6789, 0x80, 0x09, 0xab, 0xcd, 0xef, 0x01, 0x23, 0x45);
    constexpr WCHAR expected[] = L"{0123abcd-45ef-6789-8009-abcdef012345}";
    KWString text(allocator, guid);
    KInvariant(ktl::status::succeeded(text.Status()));
    auto& value = static_cast<opensf::utf16::counted_string&>(text);
    KInvariant(value.Length == sizeof(expected) - sizeof(WCHAR));
    KInvariant(value.MaximumLength >= sizeof(expected));
    KInvariant(std::memcmp(value.Buffer, expected, sizeof(expected)) == 0);

    KGuid parsed;
    KLocalStringA<39> narrow;
    KInvariant(narrow.AppendChar('!') && narrow.FromGUID(guid, true));
    KInvariant(narrow.Compare(KStringViewA("!{0123abcd-45ef-6789-8009-abcdef012345}")) == 0);
    KInvariant(narrow.RightString(38).ToGUID(parsed) && parsed == guid);
    KInvariant(!narrow.FromGUID(guid, true) && narrow.Length() == 39);
    KWString name(allocator, L"Log");
    name += guid;
    KInvariant(ktl::status::succeeded(name.Status()));
    KInvariant(ktl::status::succeeded(name.ExtractGuidSuffix(parsed)) && parsed == guid);
    name = L"Log{0123ABCD-45ef-6789-8009-AbCdEf012345}";
    KInvariant(ktl::status::succeeded(name.ExtractGuidSuffix(parsed)) && parsed == guid);
    for (auto invalid : {L"", L"0123abcd-45ef-6789-8009-abcdef012345",
                         L"{0123abcd-45ef-6789-8009-abcdef01234g}", L"{0123abcd-45ef-6789-8009-abcdef012345}."})
    {
        name = invalid;
        KInvariant(name.ExtractGuidSuffix(parsed) == STATUS_INVALID_PARAMETER);
    }
}

static void CheckStringsAndNumbers(KAllocator& allocator)
{
    KWString name(allocator, L"prefix-AbC");
    name = static_cast<WCHAR*>(name) + 7;
    name += name;
    KInvariant(ktl::status::succeeded(name.Status()) && name.CompareTo(L"AbCAbC") == 0);
    KInvariant(name.CompareTo(L"abcabc", true) == 0 && name.CompareTo(L"abcabc") != 0);
    WCHAR counted[] = {L'x', 0, L'y'};
    opensf::utf16::counted_string source{sizeof(counted), sizeof(counted), counted};
    name = source;
    KInvariant(name.Length() == sizeof(counted) && name.Compare(source) == 0 && name.CompareTo(L"x") > 0);
    KInvariant(name.AsView() == std::wstring_view(counted, 3));
    KStringView view(source);
    auto descriptor = view.ToUNICODE_STRING();
    KInvariant(descriptor.Buffer == counted && opensf::utf16::as_view(descriptor) == name.AsView());
    constexpr auto maxUnits = opensf::utf16::max_counted_units;
    std::wstring large(maxUnits + 1, L'x');
    KStringView exact(large.data(), maxUnits, maxUnits);
    KInvariant(exact.ToUNICODE_STRING().Length == maxUnits * sizeof(wchar_t));
    KStringView excessCapacity(large.data(), maxUnits + 1, 1);
    KInvariant(!excessCapacity.IsUNICODE_STRINGCompatible() && !excessCapacity.ToUNICODE_STRING().Buffer);
    KStringView excessLength(large.data(), maxUnits + 1, maxUnits + 1);
    KInvariant(!excessLength.IsUNICODE_STRINGCompatible() && !excessLength.ToUNICODE_STRING().Buffer);
    std::uint32_t pos = 7;
    KInvariant(view.Find(0, pos) && pos == 1);
    KInvariant(view.RFind(L'y', pos) && pos == 2);
    KInvariant(view.Search(KStringView(L"y"), pos, 1) && pos == 2);
    KStringViewA repeated("ababa");
    KInvariant(repeated.RSearch(KStringViewA("aba"), pos) && pos == 2);
    KInvariant(repeated.RSearch(KStringViewA("aba"), pos, 3) && pos == 0);
    KInvariant(!repeated.RSearch(KStringViewA("aba"), pos, 1) && pos == 0);
    KInvariant(!repeated.Search(KStringViewA(""), pos));

    KWString binary(allocator, UINT64_MAX, 2);
    KInvariant(ktl::status::succeeded(binary.Status()) && binary.Length() == 64 * sizeof(WCHAR));
    KInvariant(binary.CompareTo(L"1111111111111111111111111111111111111111111111111111111111111111") == 0);
    KInvariant(KWString(allocator, 255, 16).CompareTo(L"FF") == 0);
    KInvariant(KWString(allocator, 255, 8).CompareTo(L"377") == 0);
    KInvariant(KWString(allocator, UINT64_MAX, 0).CompareTo(L"18446744073709551615") == 0);
    KInvariant(KWString(allocator, 42, 3).Status() == STATUS_INVALID_PARAMETER);

    KLocalString<20> number;
    std::int64_t signedValue;
    KInvariant(number.FromLONGLONG(INT64_MIN) && number.Compare(KStringView(L"-9223372036854775808")) == 0);
    KInvariant(number.ToLONGLONG(signedValue) && signedValue == INT64_MIN);
    KInvariant(!KStringView(L"9223372036854775808").ToLONGLONG(signedValue) && signedValue == 0);
    KInvariant(!KStringView(L"-9223372036854775809").ToLONGLONG(signedValue) && signedValue == 0);
    std::uint64_t unsignedValue;
    KInvariant(KStringViewA("  0X0000ff  ").ToULONGLONG(unsignedValue) && unsignedValue == 255);
    KInvariant(!KStringViewA("28446744073709551616").ToULONGLONG(unsignedValue) && unsignedValue == 0);
    KInvariant(!KStringView(L"1\u0131").ToULONGLONG(unsignedValue) && unsignedValue == 0);
    KLocalStringA<5> hex;
    KInvariant(hex.AppendChar(':') && hex.FromULONGLONG(255, true, true));
    KInvariant(!hex.FromLONGLONG(1, true) && hex.Compare(KStringViewA(":0xFF")) == 0);
}

static void CheckOwnedText(KAllocator& allocator)
{
    KString::SPtr text;
    KInvariant(ktl::status::succeeded(KString::Create(text, allocator, L"0123456789abcdef")));
    auto suffix = text->RightString(8);
    KInvariant(text->Concat(suffix) && text->AsView() == L"0123456789abcdef89abcdef");
    KInvariant(text->Prepend(text->RightString(2)) && text->AsView() == L"ef0123456789abcdef89abcdef");
    KInvariant(text->CopyFrom(text->RightString(4)) && text->AsView() == L"cdef" && text->IsNullTerminated());

    char bytes[] = {'a', 0, 'b'};
    KStringA::SPtr narrow;
    KInvariant(ktl::status::succeeded(KStringA::Create(narrow, allocator, KStringViewA(bytes, 3, 3), false)));
    auto clone = narrow->Clone(true);
    KInvariant(clone && clone->IsNullTerminated() && clone->AsView() == std::string_view(bytes, 3));
    KInvariant(narrow->Concat(*narrow) && narrow->Length() == 6 && clone->Length() == 3);

    KLocalString<64> duration;
    std::int64_t ticks;
    KInvariant(duration.ToDurationFromTime(37'230'000'001LL) && duration.AsView() == L"PT1H2M3.0000001S");
    KInvariant(duration.ToTimeFromDuration(ticks) && ticks == 37'230'000'001LL);
    KLocalStringA<64> maximum;
    KInvariant(maximum.ToDurationFromTime(INT64_MAX) && maximum.ToTimeFromDuration(ticks) && ticks == INT64_MAX);
    KInvariant(!KStringViewA("PT922337203685.4775808S").ToTimeFromDuration(ticks));
    KInvariant(!KStringView(L"PT1S2S").ToTimeFromDuration(ticks));
    KLocalStringA<6> shortText;
    KInvariant(shortText.AppendChar('!') && !shortText.ToDurationFromTime(1) && shortText.AsView() == "!");
}

static void CheckParsedText(KAllocator& allocator)
{
    std::wstring input = L"fabric://[::1]:8080/a/b?x=1;y=2#z";
    KDynUri uri(KStringView(input.data()), allocator);
    input.clear();
    KInvariant(uri.IsValid() && uri.GetPort() == 8080 && uri.Get(KUriView::eHost).AsView() == L"::1");
    KStringView key, value;
    KInvariant(uri.GetQueryStringParam(1, key, value) && key.AsView() == L"y" && value.AsView() == L"2");
    KInvariant(ktl::status::succeeded(uri.Set(uri.Get(KUriView::ePath))));
    KInvariant(uri.IsRelative() && uri.GetSegmentCount() == 2 && !uri.GetQueryStringParamCount());
    KInvariant(uri.GetSegment(1, value) && value.AsView() == L"b");
    KInvariant(ktl::status::succeeded(uri.Set(L"item?x=y&malformed")) && !uri.HasStandardQueryString());
    KInvariant(!uri.GetQueryStringParamCount() && uri.Get(KUriView::ePath).AsView() == L"item");
    KInvariant(!KUriView(L"http://host:4294967296").IsValid());
    KInvariant(!KUriView(L"http://[::1").IsValid());

    std::vector<KDomPath::PToken> tokens;
    KInvariant(ktl::status::succeeded(KDomPath(L"ns:root/item[3]/@id").Parse(tokens)));
    KInvariant(tokens.size() == 3 && tokens[0]._NsPrefix == L"ns" && tokens[1]._LiteralIndex == 3);
    KInvariant(tokens[2]._IdentType == KDomPath::eAttribute && tokens[2]._NsPrefix.empty());
    for (auto bad : {L"a/@id/b", L"a/b[2147483648]", L"a//b", L"a/b/", L"a/::b"})
    {
        KInvariant(KDomPath(bad).Parse(tokens) == STATUS_OBJECT_PATH_INVALID);
    }
}

static void CheckArrayStorage(KAllocator& allocator)
{
    KArray<std::string> words(1);
    KInvariant(ktl::status::succeeded(words.Append("first")));
    KInvariant(ktl::status::succeeded(words.Append(words[0])));
    words[1] = "second";
    KInvariant(ktl::status::succeeded(words.InsertAt(0, words[1])));
    KInvariant(words.Count() == 3 && words[0] == "second" && words[1] == "first" && words[2] == "second");
    std::string reversed;
    for (auto& word : words.GetEnumerator(2, -1, -1)) { reversed += word; }
    KInvariant(reversed == "secondfirstsecond");
    KInvariant(words.RemoveRange(1, UINT32_MAX) && words.Count() == 1);
    KInvariant(words.SetCount(3) && words[1].empty() && words[2].empty());

    KArray<bool> flags(2, 0);
    bool* decoded = flags.Data();
    decoded[0] = true;
    decoded[1] = false;
    KInvariant(flags.SetCount(2) && flags[0] && !flags[1]);
    KInvariant(flags.Append(true) == STATUS_INSUFFICIENT_RESOURCES && flags.Count() == 2);

    auto before = allocator.GetAllocsRemaining();
    KArray<KWString> names(1, 1, 100);
    names[0] = L"fabric:/a";
    KInvariant(ktl::status::succeeded(names.Append(names[0])));
    auto copy = names;
    names.Clear();
    KInvariant(copy.Count() == 2 && copy[0].AsView() == L"fabric:/a" && copy[1].AsView() == L"fabric:/a");

    KArray<KArray<KWString>> nested;
    KInvariant(ktl::status::succeeded(nested.Append(copy)));
    copy.Clear();
    KInvariant(nested[0][0].AsView() == L"fabric:/a");
    KInvariant(allocator.GetAllocsRemaining() == before);

    auto adopted = _newArray<WCHAR>(KTL_TAG_TEST, allocator, 4);
    KInvariant(adopted != nullptr);
    std::memcpy(adopted, L"abc", 4 * sizeof(WCHAR));
    opensf::utf16::counted_string descriptor{};
    descriptor.Buffer = adopted;
    descriptor.Length = 3 * sizeof(WCHAR);
    descriptor.MaximumLength = 4 * sizeof(WCHAR);
    KWString value;
    value.Acquire(descriptor);
    KInvariant(ktl::status::succeeded(names.Append(std::move(value))));
    KInvariant(names[0].Buffer() == adopted && value.AsView().empty());
    names[0] += L"d";
    KInvariant(names[0].AsView() == L"abcd" && allocator.GetAllocsRemaining() == before);

    KArray<std::unique_ptr<int>> owners(0);
    KInvariant(ktl::status::succeeded(owners.Append(std::make_unique<int>(7))));
    KInvariant(ktl::status::succeeded(owners.Append(std::move(owners[0]))));
    KInvariant(!owners[0] && *owners[1] == 7);
    KInvariant(owners.Remove(0) && *owners[0] == 7);
}

static void CheckChannelBlocks(KAllocator& allocator)
{
    std::byte borrowed[]{std::byte{1}, std::byte{2}, std::byte{3}};
    KMemChannel source(allocator, 4, 4, 4), target(allocator);
    KInvariant(ktl::status::succeeded(source.CaptureBorrowed(borrowed)));
    KInvariant(ktl::status::succeeded(source.SetCursor(0, KMemChannel::eBeforeEnd)));
    std::byte tail[]{std::byte{4}, std::byte{5}, std::byte{6}, std::byte{7}, std::byte{8}};
    KInvariant(ktl::status::succeeded(source.Write(sizeof(tail), tail)));
    KMemRef before, after;
    KInvariant(ktl::status::succeeded(source.GetBlock(1, before)));
    KInvariant(ktl::status::succeeded(target.TakeBlocks(source)));
    KInvariant(source.Size() == 0 && source.GetBlockCount() == 0);
    KInvariant(ktl::status::succeeded(target.GetBlock(1, after)) && before._Address == after._Address);
    KInvariant(ktl::status::succeeded(target.GetBlock(2, after)) && after._Param == 1 && after._Size == 4);
    borrowed[1] = std::byte{9};
    std::byte result[10]{};
    std::uint32_t read = 0;
    KInvariant(ktl::status::succeeded(target.Read(sizeof(result), result, &read)) && read == 8);
    KInvariant(result[1] == std::byte{9} && std::memcmp(result + 3, tail, sizeof(tail)) == 0);
    KInvariant(ktl::status::succeeded(target.SetCursor(1, KMemChannel::eBeforeEnd)));
    target.SetReadFullRequired(true);
    KInvariant(target.Read(2, result) == K_STATUS_COULD_NOT_READ_STREAM);
    KInvariant(target.ResetCursor() == K_STATUS_COULD_NOT_READ_STREAM);
    target.Reset();
    KInvariant(ktl::status::succeeded(target.Write(1, tail)) && borrowed[1] == std::byte{9});

    KOutChannel out(allocator);
    KInChannel in(allocator);
    KMemRef first(3, borrowed), second(5, tail);
    out.Enqueue(first);
    out.Enqueue(second);
    KInvariant(ktl::status::succeeded(_KIoChannelTransfer(in, out, allocator)));
    KInvariant(in.Meta.Size() == 0 && ktl::status::succeeded(in.Meta.Status()));
    KInvariant(ktl::status::succeeded(in.Data.Read(8, result, &read)) && read == 8);
    KInvariant(std::memcmp(result, borrowed, 3) == 0 && std::memcmp(result + 3, tail, 5) == 0);
}

static void CheckMetadata(KAllocator& allocator)
{
    KDatagramMetadata::SPtr metadata;
    KInvariant(ktl::status::succeeded(KDatagramMetadata::Create(allocator, metadata)));
    for (std::uint32_t i = 0; i < 32; ++i) { KInvariant(ktl::status::succeeded(metadata->Set(i, KVariant(i)))); }
    KInvariant(ktl::status::succeeded(metadata->Set(3, KVariant(std::uint32_t{42}))));
    KInvariant(metadata->RemoveById(2) && !metadata->RemoveById(2));
    std::uint32_t id = 0;
    KVariant value;
    KInvariant(metadata->Count() == 31 && metadata->GetAt(2, id, value));
    KInvariant(id == 3 && static_cast<std::uint32_t>(value) == 42);

    KIMutableDomNode::SPtr root, first, second;
    KInvariant(ktl::status::succeeded(KDom::CreateEmpty(root, allocator, KTL_TAG_TEST)));
    KInvariant(ktl::status::succeeded(root->SetName(L"root")));
    KInvariant(ktl::status::succeeded(root->SetValue(KVariant(false))));
    KString::SPtr xml;
    KInvariant(ktl::status::succeeded(KDom::ToString(root, allocator, xml)));
    KInvariant(xml->AsView().contains(L"ktl:BOOLEAN") && xml->AsView().contains(L"FALSE"));
    KIDomNode::SPtr decoded;
    KInvariant(ktl::status::succeeded(KDom::FromString(*xml, allocator, decoded)));
    KInvariant(decoded->GetValue().Type() == KVariant::Type_BOOLEAN && !static_cast<bool>(decoded->GetValue()));
    WCHAR name[] = L"item";
    KInvariant(ktl::status::succeeded(root->AddChild({L"ns", name}, first)));
    name[0] = L'X';
    KInvariant(ktl::status::succeeded(root->AddChild({L"ns", L"item"}, second)));
    KInvariant(std::wstring_view(first->GetName().Name) == L"item");
    KInvariant(first->GetName().Name == second->GetName().Name);
}

static void CheckNodeLists(KAllocator& allocator)
{
    struct Node { KListEntry first, second; } a, b, c;
    KNodeList<Node> queue(offsetof(Node, second)), tail(offsetof(Node, second));
    KNodeList<Node> other(offsetof(Node, first));
    other.InsertHead(&a);
    queue.AppendTail(&a);
    tail.AppendTail(&c);
    tail.InsertBefore(&b, &c);
    queue.AppendTail(tail);
    KInvariant(tail.IsEmpty() && queue.Count() == 3);
    KInvariant(queue.Successor(&a) == &b && queue.Predecessor(&c) == &b);
    KInvariant(queue.Remove(&b) == &b && queue.Remove(&b) == nullptr);
    queue.InsertAfter(&b, &a);
    auto moved = std::move(queue);
    KInvariant(queue.IsEmpty() && moved.PeekHead() == &a && moved.PeekTail() == &c);
    moved.AppendTail(moved);
    KInvariant(moved.Count() == 3 && moved.RemoveTail() == &c);
    moved.Reset();
    KInvariant(!moved.IsOnList(&a) && !a.second.Flink && !a.second.Blink);
    KInvariant(other.RemoveHead() == &a && other.RemoveHead() == nullptr);

    struct SharedNode final : KShared<SharedNode> { KListEntry link; };
    KSharedPtr<SharedNode> node = _new(KTL_TAG_TEST, allocator) SharedNode();
    KInvariant(node != nullptr);
    KNodeListShared<SharedNode> first(offsetof(SharedNode, link));
    {
        KNodeListShared<SharedNode> second(offsetof(SharedNode, link));
        first.InsertHead(node);
        second.AppendTail(first);
        KInvariant(first.IsEmpty() && second.PeekHead() == node.RawPtr() && node->GetRefCount() == 2);
        auto taken = second.RemoveTail();
        KInvariant(second.IsEmpty() && taken.RawPtr() == node.RawPtr() && node->GetRefCount() == 2);
        second.AppendTail(std::move(taken));
        KInvariant(!taken && node->GetRefCount() == 2);
    }
    KInvariant(node->GetRefCount() == 1 && !node->link.Flink && !node->link.Blink);
}

static void CheckQueues()
{
    KQueue<int> pending;
    KInvariant(pending.Enq(3) && pending.Enq(7));
    pending.ResetCursor();
    int value;
    KInvariant(pending.Next(value) && value == 3);
    KInvariant(pending.Deq(value) && value == 3);
    KInvariant(pending.Next(value) && value == 7 && !pending.Next(value));
    KInvariant(pending.Deq(value) && value == 7 && pending.IsEmpty());

    KPriorityQueue<int> heap([](int const& a, int const& b) { return a - b; });
    for (int item : {8, 3, 8, 1}) { KInvariant(ktl::status::succeeded(heap.Push(item))); }
    auto moved = std::move(heap);
    for (int expected : {1, 3, 8, 8})
    {
        KInvariant(moved.Peek(value) && value == expected);
        KInvariant(moved.Pop(value) && value == expected);
    }
    KInvariant(!moved.Pop(value));
}

static void CheckArrayAndStringSizes(KAllocator& allocator)
{
    struct Cell { int value = 42; };
    auto cells = _newArray<Cell>(KTL_TAG_TEST, allocator, 2, 3, 4);
    KInvariant(cells && KAllocatorSupport::GetAllocatedSize(cells) == 24 * sizeof(Cell) && cells[23].value == 42);
    KInvariant(KAllocatorSupport::GetAllocationCaller(cells) != nullptr);
    _deleteArray(cells);

    KMemChannel channel(allocator);
    WCHAR text[] = L"A\U0001f30d";
    opensf::utf16::counted_string source{sizeof(text) - sizeof(WCHAR), sizeof(text), text};
    channel << &source;
    KInvariant(ktl::status::succeeded(channel.ResetCursor()));
    opensf::utf16::counted_string decoded{};
    channel >> &decoded;
    KInvariant(decoded.Length == source.Length && decoded.MaximumLength == sizeof(text));
    KInvariant(decoded.Buffer && std::memcmp(decoded.Buffer, text, sizeof(text)) == 0);
    _deleteArray(reinterpret_cast<std::byte*>(decoded.Buffer));

    // An invariant hook can decline to trap. Do not allocate a wrapped size in that case.
    channel.Reset();
    std::uint16_t length = UINT16_MAX - 1;
    KInvariant(ktl::status::succeeded(channel.Write(sizeof(length), &length)));
    KInvariant(ktl::status::succeeded(channel.ResetCursor()));
    static std::atomic<unsigned> failures{0};
    auto previous = SetKInvariantCallout([](const char*, const char*, std::uint32_t) -> std::uint8_t { ++failures; return false; });
    auto tooMany = _newArray<Cell>(KTL_TAG_TEST, allocator, 256, 256, 65536);
    auto tooLarge = _newArray<Cell>(KTL_TAG_TEST, allocator, UINT32_MAX / sizeof(Cell) + 1);
    opensf::utf16::counted_string oversized{};
    channel >> &oversized;
    // The DOM must reject an unrepresentable byte count before reading the input.
    KStringView largeXml(text, KStringView::MaxLength, KStringView::MaxLength);
    KIMutableDomNode::SPtr root;
    auto status = KDom::FromString(largeXml, allocator, root);
    SetKInvariantCallout(previous);
    KInvariant(failures == 4 && !tooMany && !tooLarge && !oversized.Buffer && !oversized.Length);
    KInvariant(status == ktl::status::integer_overflow && !root);
}

static void CheckAllocators(KtlSystem& system)
{
    auto& paged = system.PagedAllocator();
    auto& nonPaged = system.NonPagedAllocator();
    auto pagedBefore = paged.GetAllocsRemaining();
    auto nonPagedBefore = nonPaged.GetAllocsRemaining();
    auto block = KAllocatorSupport::Allocate(&paged, 37, KTL_TAG_TEST);
    KInvariant(block && reinterpret_cast<std::uintptr_t>(block) % 16 == 0);
    KInvariant(KAllocatorSupport::GetAllocationTag(block) == KTL_TAG_TEST);
    KInvariant(KAllocatorSupport::GetAllocatedSize(block) == 37);
    KInvariant(KAllocatorSupport::GetAllocationCaller(block) != nullptr);
    KInvariant(&KAllocatorSupport::GetAllocator(block) == &paged);
    KInvariant(paged.GetAllocsRemaining() == pagedBefore + 1);
    KInvariant(nonPaged.GetAllocsRemaining() == nonPagedBefore);
    KAllocatorSupport::Free(block);
    KInvariant(KAllocatorSupport::Allocate(&paged, SIZE_MAX, KTL_TAG_TEST) == nullptr);
    KInvariant(paged.GetAllocsRemaining() == pagedBefore);

    auto& pages = system.PageAlignedRawAllocator();
    auto pagesBefore = pages.GetAllocsRemaining();
    KIoBufferElement::SPtr element;
    void* buffer = nullptr;
    auto size = opensf::os::page_size();
    KInvariant(size > 0);
    KInvariant(ktl::status::succeeded(KIoBufferElement::CreateNew(size, element, buffer, nonPaged)));
    KInvariant(reinterpret_cast<std::uintptr_t>(buffer) % size == 0);
    auto bytes = static_cast<std::byte*>(buffer);
    KInvariant(std::all_of(bytes, bytes + size, [](auto byte) { return byte == std::byte{}; }));
    KInvariant(element->SetPageAccess(0) == STATUS_INVALID_PARAMETER);
    KIoBufferElement::SPtr reference;
    KInvariant(ktl::status::succeeded(KIoBufferElement::CreateReference(*element, 0, size, reference, nonPaged)));
    KInvariant(reference->SetPageAccess(KIoBufferElement::PageAccess::ReadOnly) == STATUS_INVALID_PARAMETER);
    reference.Reset();
    KInvariant(ktl::status::succeeded(element->SetPageAccess(KIoBufferElement::PageAccess::NoAccess)));
    KInvariant(ktl::status::succeeded(element->SetPageAccess(KIoBufferElement::PageAccess::ReadWrite)));
    bytes[0] = std::byte{42};
    KInvariant(ktl::status::succeeded(element->SetPageAccess(KIoBufferElement::PageAccess::ReadOnly)));
    KInvariant(bytes[0] == std::byte{42});
    element.Reset();
    KInvariant(pages.GetAllocsRemaining() == pagesBefore);
}

static void CheckBufferAndReferences(KAllocator& allocator)
{
    KBuffer::SPtr buffer, expected;
    KInvariant(ktl::status::succeeded(KBuffer::Create(6, buffer, allocator)));
    KInvariant(ktl::status::succeeded(KBuffer::Create(6, expected, allocator)));
    std::memcpy(buffer->GetBuffer(), "abcdef", 6);
    std::memcpy(expected->GetBuffer(), "ababcd", 6);
    buffer->Move(2, 0, 4);
    KInvariant(*buffer == *expected);
    buffer->Zero(5, 1);
    KInvariant(*buffer != *expected);

    auto hold = [&]
    {
        for (int i = 0; i < 1000; ++i)
        {
            buffer->AddRefs(3);
            KBuffer::SPtr copy = buffer;
            buffer->ReleaseRefs(3);
        }
    };
    std::thread worker(hold);
    hold();
    worker.join();
    KInvariant(buffer->GetRefCount() == 1);
}

static void CheckSharedPointerBroker(KAllocator& allocator)
{
    KBuffer::SPtr first, second;
    KInvariant(ktl::status::succeeded(KBuffer::Create(1, first, allocator)));
    KInvariant(ktl::status::succeeded(KBuffer::Create(2, second, allocator)));
    {
        KSPtrBroker<KBuffer> broker;
        KInvariant(!broker.Get());
        KBuffer::SPtr moved = first;
        broker.Put(std::move(moved), 2);
        KInvariant(!moved);
        auto held = broker.Get(2);
        broker.Put(nullptr);
        KInvariant(held.RawPtr() == first.RawPtr() && first->GetRefCount() == 2);
        held.Reset();

        broker.Put(first, 1);
        KInvariant(first->GetRefCount() == 3);
        KInvariant(broker.Get(2).RawPtr() == first.RawPtr());
        KInvariant(first->GetRefCount() == 4);

        std::barrier start(4);
        auto read = [&]
        {
            start.arrive_and_wait();
            for (int i = 0; i < 2000; ++i)
            {
                auto value = broker.Get(2);
                KInvariant(value.RawPtr() == first.RawPtr() || value.RawPtr() == second.RawPtr());
            }
        };
        auto write = [&](KBuffer* value)
        {
            start.arrive_and_wait();
            for (int i = 0; i < 2000; ++i) { broker.Put(value, 2); }
        };
        std::thread reader(read), writer1(write, first.RawPtr()), writer2(write, second.RawPtr());
        read();
        reader.join();
        writer1.join();
        writer2.join();
    }
    KInvariant(first->GetRefCount() == 1 && second->GetRefCount() == 1);
}

static void CheckAwaitableRace()
{
    ktl::AwaitableState state;
    std::barrier sync(2);
    bool suspended = false;
    std::thread worker([&]
    {
        for (int i = 0; i < 128; ++i)
        {
            sync.arrive_and_wait();
            suspended = state.TryToSuspend();
            sync.arrive_and_wait();
        }
    });
    for (int i = 0; i < 128; ++i)
    {
        state.Reuse();
        state.ResultReady();
        KInvariant(state.TryToScheduleCalloutOnFinalHeld());
        sync.arrive_and_wait();
        ktl::AwaitableState snapshot;
        bool finalized = state.TryToFinalize(&snapshot);
        sync.arrive_and_wait();
        KInvariant(finalized != suspended && state.IsSuspended() == suspended);
        KInvariant(state.ResetCalloutOnFinalHeld() && !state.ResetCalloutOnFinalHeld());
        KInvariant(state.IsReady() && state.IsFinalHeld() == finalized);
        if (finalized) { KInvariant(snapshot.IsReady() && snapshot.IsCalloutOnFinalHeld()); }
    }
    worker.join();
}

int main()
{
    if (!ktl::status::succeeded(KtlSystem::Initialize())) { return 1; }
    auto& system = KtlSystem::GetDefaultKtlSystem();
    CheckClocks();
    CheckVariantStorage(system.NonPagedAllocator());
    CheckBitmapRuns();
    CheckHashTable(system.NonPagedAllocator());
    CheckCallbacks(system.NonPagedAllocator());
    CheckGuidStrings(system.NonPagedAllocator());
    CheckStringsAndNumbers(system.NonPagedAllocator());
    CheckOwnedText(system.NonPagedAllocator());
    CheckParsedText(system.NonPagedAllocator());
    CheckArrayStorage(system.NonPagedAllocator());
    CheckChannelBlocks(system.NonPagedAllocator());
    CheckArrayAndStringSizes(system.NonPagedAllocator());
    CheckMetadata(system.NonPagedAllocator());
    CheckNodeLists(system.NonPagedAllocator());
    CheckQueues();
    CheckAllocators(system);
    CheckBufferAndReferences(system.NonPagedAllocator());
    CheckSharedPointerBroker(system.NonPagedAllocator());
    CheckAwaitableRace();
    KtlSystem::Shutdown();
    return 0;
}
