#include <cstddef>
#include <cstdint>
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

import std;
import opensf.os.system;
import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

void CheckModuleOwnership(KAllocator& allocator);
void CheckModuleText(KAllocator& allocator);

#if defined(STATUS_SUCCESS) || defined(STATUS_PENDING) || defined(K_STATUS_NOT_STARTED)
#error Native KTL must not export status macros
#endif

static void CheckClocks()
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
}

static void CheckVariantStorage(KAllocator& allocator)
{
    static_assert(!std::is_constructible_v<KVariant, void*>);
    for (bool flag : {false, true})
    {
        KVariant logical(flag);
        expect(logical.Type() == KVariant::Type_BOOLEAN && static_cast<bool>(logical) == flag) << fatal;
        KVariant legacy(static_cast<std::uint8_t>(flag));
        expect(legacy.Type() == KVariant::Type_BOOLEAN && static_cast<std::uint8_t>(legacy) == flag) << fatal;
        std::int32_t integer = 42;
        expect(!logical.Convert(integer) && integer == 42) << fatal;
        expect(KVariant(static_cast<int>(flag)).Type() == KVariant::Type_LONG) << fatal;

        KString::SPtr text;
        expect(logical.ToString(allocator, text) && text->AsView() == (flag ? L"TRUE" : L"FALSE")) << fatal;
        auto parsed = KVariant::Create(*text, KVariant::Type_BOOLEAN, allocator);
        expect(parsed.Type() == KVariant::Type_BOOLEAN && static_cast<bool>(std::as_const(parsed)) == flag) << fatal;
    }
    KVariant identifier(opensf::guid{});
    opensf::guid* record = identifier;
    opensf::guid const* readOnly = identifier;
    record->Data1 = 17;
    expect(readOnly->Data1 == 17 && static_cast<opensf::guid>(identifier).Data1 == 17) << fatal;
    bool parsed = false;
    expect(KStringViewA("TrUe").ToBOOLEAN(parsed) && parsed) << fatal;
    expect(!KStringView(L"false!").ToBOOLEAN(parsed) && parsed) << fatal;
    expect(KStringView(L"0").ToBOOLEAN(parsed) && !parsed) << fatal;
    expect(KStringViewA("1").ToBOOLEAN(parsed) && parsed) << fatal;
    expect(KVariant::Create(KStringView(L"2"), KVariant::Type_BOOLEAN, allocator).Status() == STATUS_INVALID_PARAMETER) << fatal;

    auto number = KVariant::Create(KStringView(L"18446744073709551615"), KVariant::Type_ULONGLONG, allocator);
    expect(number.Type() == KVariant::Type_ULONGLONG && static_cast<std::uint64_t>(number) == UINT64_MAX) << fatal;
    auto invalid = KVariant::Create(KStringView(L"18446744073709551616"), KVariant::Type_ULONGLONG, allocator);
    expect(!invalid && invalid.Status() == STATUS_OBJECT_TYPE_MISMATCH) << fatal;

    WCHAR source[] = {L'a', 0, L'b', 0};
    auto value = KVariant::Create(KStringView(source, 4, 3), KVariant::Type_KBuffer_SPtr, allocator);
    expect(value.Type() == KVariant::Type_KBuffer_SPtr) << fatal;
    KVariant clone;
    expect(value.CloneTo(clone, allocator)) << fatal;
    KBuffer::SPtr original = value;
    KBuffer::SPtr copy = clone;
    expect(copy != original && copy->QuerySize() == sizeof(source)) << fatal;
    expect(std::memcmp(copy->GetBuffer(), source, sizeof(source)) == 0) << fatal;
    value = KString::SPtr{};
    expect(value.CloneTo(clone, allocator) && clone.IsNull() && clone.IsSPtr() && !clone.IsEmpty()) << fatal;
}

static void CheckHashTable(KAllocator& allocator)
{
    auto hash = +[](std::uint32_t const&) -> std::uint32_t { return 1; };
    auto equal = +[](std::uint32_t const& a, std::uint32_t const& b) -> std::uint8_t { return a % 100 == b % 100; };
    KHashTable<std::uint32_t, std::uint32_t> table(1, hash, equal, allocator);
    for (std::uint32_t key = 0; key < 40; ++key) { expect(table.Put(key, key, false) == STATUS_SUCCESS) << fatal; }
    std::uint32_t previous = 0;
    expect(table.Put(103, 99, false, &previous) == STATUS_OBJECT_NAME_COLLISION && previous == 3) << fatal;
    expect(table.Put(103, 99, true, &previous) == STATUS_OBJECT_NAME_EXISTS && previous == 3) << fatal;
    std::uint32_t* stored = nullptr;
    expect(table.GetPtr(3, stored) == STATUS_SUCCESS && *stored == 99) << fatal;
    expect(ktl::status::succeeded(table.Resize(200)) && *stored == 99) << fatal;
    std::uint32_t key, value;
    while (table.Next(key, value) == STATUS_SUCCESS)
    {
        expect(table.Remove(key, &previous) == STATUS_SUCCESS && previous == value) << fatal;
    }
    expect(table.Count() == 0 && table.Remove(3) == STATUS_NOT_FOUND) << fatal;
}

static void CheckCallbacks(KAllocator& allocator)
{
    struct Left { int offset = 100; };
    struct Right { int offset = 7; int Add(int n) { return offset + n; } };
    struct Both : Left, Right {} target;
    KDelegate<int(int)> callback(&target, &Right::Add);
    expect(callback(4) == 11) << fatal;
    callback.Bind(&target, +[](void* context, int n) { return static_cast<Both*>(context)->Left::offset + n; });
    expect(callback(4) == 104) << fatal;

    struct Receiver
    {
        KEvent done;
        int sum = 0;
        void Run(int a, int b, int c, int d) { sum = a + b + c + d; done.SetEvent(); }
    } receiver;
    {
        KDeferredJump<void(int, int, int, int)> jump(receiver, &Receiver::Run, allocator);
        expect(ktl::status::succeeded(jump(1, 2, 3, 4))) << fatal;
    }
    expect(receiver.done.WaitUntilSet(5000) && receiver.sum == 10) << fatal;
}

static void CheckGuidStrings(KAllocator& allocator)
{
    KGuid first, second;
    first.CreateNew();
    second.CreateNew();
    expect(first != second) << fatal;
    auto raw = std::bit_cast<std::array<std::uint8_t, 16>>(static_cast<opensf::guid const&>(first));
    expect((raw[6] & 0xf0) == 0x40 && (raw[8] & 0xc0) == 0x80) << fatal;

    constexpr opensf::guid unknown{0, 0, 0, {0xc0, 0, 0, 0, 0, 0, 0, 0x46}};
    expect(IID_IUnknown == unknown) << fatal;
    KGuid copy(IID_IUnknown);
    static_assert(std::is_same_v<decltype(copy == unknown), bool>);
    static_assert(std::is_same_v<decltype(copy.IsNull()), bool>);
    expect(copy == unknown && !copy.IsNull()) << fatal;
    copy.Data4[7] ^= 1;
    expect(copy != unknown && static_cast<opensf::guid const&>(copy) != unknown) << fatal;
    copy.SetToNull();
    expect(copy.IsNull()) << fatal;
    copy = unknown;
    expect(copy == unknown) << fatal;

    KGuid guid(0x0123abcd, 0x45ef, 0x6789, 0x80, 0x09, 0xab, 0xcd, 0xef, 0x01, 0x23, 0x45);
    constexpr WCHAR expected[] = L"{0123abcd-45ef-6789-8009-abcdef012345}";
    KWString text(allocator, guid);
    expect(ktl::status::succeeded(text.Status())) << fatal;
    auto& value = static_cast<opensf::utf16::counted_string&>(text);
    expect(value.Length == sizeof(expected) - sizeof(WCHAR)) << fatal;
    expect(value.MaximumLength >= sizeof(expected)) << fatal;
    expect(std::memcmp(value.Buffer, expected, sizeof(expected)) == 0) << fatal;

    KGuid parsed;
    KLocalStringA<39> narrow;
    expect(narrow.AppendChar('!') && narrow.FromGUID(guid, true)) << fatal;
    expect(narrow.Compare(KStringViewA("!{0123abcd-45ef-6789-8009-abcdef012345}")) == 0) << fatal;
    expect(narrow.RightString(38).ToGUID(parsed) && parsed == guid) << fatal;
    expect(!narrow.FromGUID(guid, true) && narrow.Length() == 39) << fatal;
    KWString name(allocator, L"Log");
    name += guid;
    expect(ktl::status::succeeded(name.Status())) << fatal;
    expect(ktl::status::succeeded(name.ExtractGuidSuffix(parsed)) && parsed == guid) << fatal;
    name = L"Log{0123ABCD-45ef-6789-8009-AbCdEf012345}";
    expect(ktl::status::succeeded(name.ExtractGuidSuffix(parsed)) && parsed == guid) << fatal;
    for (auto invalid : {L"", L"0123abcd-45ef-6789-8009-abcdef012345",
                         L"{0123abcd-45ef-6789-8009-abcdef01234g}", L"{0123abcd-45ef-6789-8009-abcdef012345}."})
    {
        name = invalid;
        expect(name.ExtractGuidSuffix(parsed) == STATUS_INVALID_PARAMETER) << fatal;
    }
}

static void CheckStringsAndNumbers(KAllocator& allocator)
{
    KWString name(allocator, L"prefix-AbC");
    name = static_cast<WCHAR*>(name) + 7;
    name += name;
    expect(ktl::status::succeeded(name.Status()) && name.CompareTo(L"AbCAbC") == 0) << fatal;
    expect(name.CompareTo(L"abcabc", true) == 0 && name.CompareTo(L"abcabc") != 0) << fatal;
    WCHAR counted[] = {L'x', 0, L'y'};
    opensf::utf16::counted_string source{sizeof(counted), sizeof(counted), counted};
    name = source;
    expect(name.Length() == sizeof(counted) && name.Compare(source) == 0 && name.CompareTo(L"x") > 0) << fatal;
    expect(name.AsView() == std::wstring_view(counted, 3)) << fatal;
    KStringView view(source);
    auto descriptor = view.ToUNICODE_STRING();
    expect(descriptor.Buffer == counted && opensf::utf16::as_view(descriptor) == name.AsView()) << fatal;
    constexpr auto maxUnits = opensf::utf16::max_counted_units;
    std::wstring large(maxUnits + 1, L'x');
    KStringView exact(large.data(), maxUnits, maxUnits);
    expect(exact.ToUNICODE_STRING().Length == maxUnits * sizeof(wchar_t)) << fatal;
    KStringView excessCapacity(large.data(), maxUnits + 1, 1);
    expect(!excessCapacity.IsUNICODE_STRINGCompatible() && !excessCapacity.ToUNICODE_STRING().Buffer) << fatal;
    KStringView excessLength(large.data(), maxUnits + 1, maxUnits + 1);
    expect(!excessLength.IsUNICODE_STRINGCompatible() && !excessLength.ToUNICODE_STRING().Buffer) << fatal;
    std::uint32_t pos = 7;
    expect(view.Find(0, pos) && pos == 1) << fatal;
    expect(view.RFind(L'y', pos) && pos == 2) << fatal;
    expect(view.Search(KStringView(L"y"), pos, 1) && pos == 2) << fatal;
    KStringViewA repeated("ababa");
    expect(repeated.RSearch(KStringViewA("aba"), pos) && pos == 2) << fatal;
    expect(repeated.RSearch(KStringViewA("aba"), pos, 3) && pos == 0) << fatal;
    expect(!repeated.RSearch(KStringViewA("aba"), pos, 1) && pos == 0) << fatal;
    expect(!repeated.Search(KStringViewA(""), pos)) << fatal;

    KWString binary(allocator, UINT64_MAX, 2);
    expect(ktl::status::succeeded(binary.Status()) && binary.Length() == 64 * sizeof(WCHAR)) << fatal;
    expect(binary.CompareTo(L"1111111111111111111111111111111111111111111111111111111111111111") == 0) << fatal;
    expect(KWString(allocator, 255, 16).CompareTo(L"FF") == 0) << fatal;
    expect(KWString(allocator, 255, 8).CompareTo(L"377") == 0) << fatal;
    expect(KWString(allocator, UINT64_MAX, 0).CompareTo(L"18446744073709551615") == 0) << fatal;
    expect(KWString(allocator, 42, 3).Status() == STATUS_INVALID_PARAMETER) << fatal;

    KLocalString<20> number;
    std::int64_t signedValue;
    expect(number.FromLONGLONG(INT64_MIN) && number.Compare(KStringView(L"-9223372036854775808")) == 0) << fatal;
    expect(number.ToLONGLONG(signedValue) && signedValue == INT64_MIN) << fatal;
    expect(!KStringView(L"9223372036854775808").ToLONGLONG(signedValue) && signedValue == 0) << fatal;
    expect(!KStringView(L"-9223372036854775809").ToLONGLONG(signedValue) && signedValue == 0) << fatal;
    std::uint64_t unsignedValue;
    expect(KStringViewA("  0X0000ff  ").ToULONGLONG(unsignedValue) && unsignedValue == 255) << fatal;
    expect(!KStringViewA("28446744073709551616").ToULONGLONG(unsignedValue) && unsignedValue == 0) << fatal;
    expect(!KStringView(L"1\u0131").ToULONGLONG(unsignedValue) && unsignedValue == 0) << fatal;
    KLocalStringA<5> hex;
    expect(hex.AppendChar(':') && hex.FromULONGLONG(255, true, true)) << fatal;
    expect(!hex.FromLONGLONG(1, true) && hex.Compare(KStringViewA(":0xFF")) == 0) << fatal;
}

static void CheckOwnedText(KAllocator& allocator)
{
    KString::SPtr text;
    expect(ktl::status::succeeded(KString::Create(text, allocator, L"0123456789abcdef"))) << fatal;
    auto suffix = text->RightString(8);
    expect(text->Concat(suffix) && text->AsView() == L"0123456789abcdef89abcdef") << fatal;
    expect(text->Prepend(text->RightString(2)) && text->AsView() == L"ef0123456789abcdef89abcdef") << fatal;
    expect(text->CopyFrom(text->RightString(4)) && text->AsView() == L"cdef" && text->IsNullTerminated()) << fatal;

    char bytes[] = {'a', 0, 'b'};
    KStringA::SPtr narrow;
    expect(ktl::status::succeeded(KStringA::Create(narrow, allocator, KStringViewA(bytes, 3, 3), false))) << fatal;
    auto clone = narrow->Clone(true);
    expect(clone && clone->IsNullTerminated() && clone->AsView() == std::string_view(bytes, 3)) << fatal;
    expect(narrow->Concat(*narrow) && narrow->Length() == 6 && clone->Length() == 3) << fatal;

    KLocalString<64> duration;
    std::int64_t ticks;
    expect(duration.ToDurationFromTime(37'230'000'001LL) && duration.AsView() == L"PT1H2M3.0000001S") << fatal;
    expect(duration.ToTimeFromDuration(ticks) && ticks == 37'230'000'001LL) << fatal;
    KLocalStringA<64> maximum;
    expect(maximum.ToDurationFromTime(INT64_MAX) && maximum.ToTimeFromDuration(ticks) && ticks == INT64_MAX) << fatal;
    expect(!KStringViewA("PT922337203685.4775808S").ToTimeFromDuration(ticks)) << fatal;
    expect(!KStringView(L"PT1S2S").ToTimeFromDuration(ticks)) << fatal;
    KLocalStringA<6> shortText;
    expect(shortText.AppendChar('!') && !shortText.ToDurationFromTime(1) && shortText.AsView() == "!") << fatal;
}

static void CheckParsedText(KAllocator& allocator)
{
    std::wstring input = L"fabric://[::1]:8080/a/b?x=1;y=2#z";
    KDynUri uri(KStringView(input.data()), allocator);
    input.clear();
    expect(uri.IsValid() && uri.GetPort() == 8080 && uri.Get(KUriView::eHost).AsView() == L"::1") << fatal;
    KStringView key, value;
    expect(uri.GetQueryStringParam(1, key, value) && key.AsView() == L"y" && value.AsView() == L"2") << fatal;
    expect(ktl::status::succeeded(uri.Set(uri.Get(KUriView::ePath)))) << fatal;
    expect(uri.IsRelative() && uri.GetSegmentCount() == 2 && !uri.GetQueryStringParamCount()) << fatal;
    expect(uri.GetSegment(1, value) && value.AsView() == L"b") << fatal;
    expect(ktl::status::succeeded(uri.Set(L"item?x=y&malformed")) && !uri.HasStandardQueryString()) << fatal;
    expect(!uri.GetQueryStringParamCount() && uri.Get(KUriView::ePath).AsView() == L"item") << fatal;
    expect(!KUriView(L"http://host:4294967296").IsValid()) << fatal;
    expect(!KUriView(L"http://[::1").IsValid()) << fatal;

    std::vector<KDomPath::PToken> tokens;
    expect(ktl::status::succeeded(KDomPath(L"ns:root/item[3]/@id").Parse(tokens))) << fatal;
    expect(tokens.size() == 3 && tokens[0]._NsPrefix == L"ns" && tokens[1]._LiteralIndex == 3) << fatal;
    expect(tokens[2]._IdentType == KDomPath::eAttribute && tokens[2]._NsPrefix.empty()) << fatal;
    for (auto bad : {L"a/@id/b", L"a/b[2147483648]", L"a//b", L"a/b/", L"a/::b"})
    {
        expect(KDomPath(bad).Parse(tokens) == STATUS_OBJECT_PATH_INVALID) << fatal;
    }
}

static void CheckArrayStorage(KAllocator& allocator)
{
    KArray<std::string> words(1);
    expect(ktl::status::succeeded(words.Append("first"))) << fatal;
    expect(ktl::status::succeeded(words.Append(words[0]))) << fatal;
    words[1] = "second";
    expect(ktl::status::succeeded(words.InsertAt(0, words[1]))) << fatal;
    expect(words.Count() == 3 && words[0] == "second" && words[1] == "first" && words[2] == "second") << fatal;
    std::string reversed;
    for (auto& word : words.GetEnumerator(2, -1, -1)) { reversed += word; }
    expect(reversed == "secondfirstsecond") << fatal;
    expect(words.RemoveRange(1, UINT32_MAX) && words.Count() == 1) << fatal;
    expect(words.SetCount(3) && words[1].empty() && words[2].empty()) << fatal;

    KArray<bool> flags(2, 0);
    bool* decoded = flags.Data();
    decoded[0] = true;
    decoded[1] = false;
    expect(flags.SetCount(2) && flags[0] && !flags[1]) << fatal;
    expect(flags.Append(true) == STATUS_INSUFFICIENT_RESOURCES && flags.Count() == 2) << fatal;

    auto before = allocator.GetAllocsRemaining();
    KArray<KWString> names(1, 1, 100);
    names[0] = L"fabric:/a";
    expect(ktl::status::succeeded(names.Append(names[0]))) << fatal;
    auto copy = names;
    names.Clear();
    expect(copy.Count() == 2 && copy[0].AsView() == L"fabric:/a" && copy[1].AsView() == L"fabric:/a") << fatal;

    KArray<KArray<KWString>> nested;
    expect(ktl::status::succeeded(nested.Append(copy))) << fatal;
    copy.Clear();
    expect(nested[0][0].AsView() == L"fabric:/a") << fatal;
    expect(allocator.GetAllocsRemaining() == before) << fatal;

    auto adopted = _newArray<WCHAR>(KTL_TAG_TEST, allocator, 4);
    expect(adopted != nullptr) << fatal;
    std::memcpy(adopted, L"abc", 4 * sizeof(WCHAR));
    opensf::utf16::counted_string descriptor{};
    descriptor.Buffer = adopted;
    descriptor.Length = 3 * sizeof(WCHAR);
    descriptor.MaximumLength = 4 * sizeof(WCHAR);
    KWString value;
    value.Acquire(descriptor);
    expect(ktl::status::succeeded(names.Append(std::move(value)))) << fatal;
    expect(names[0].Buffer() == adopted && value.AsView().empty()) << fatal;
    names[0] += L"d";
    expect(names[0].AsView() == L"abcd" && allocator.GetAllocsRemaining() == before) << fatal;

    KArray<std::unique_ptr<int>> owners(0);
    expect(ktl::status::succeeded(owners.Append(std::make_unique<int>(7)))) << fatal;
    expect(ktl::status::succeeded(owners.Append(std::move(owners[0])))) << fatal;
    expect(!owners[0] && *owners[1] == 7) << fatal;
    expect(owners.Remove(0) && *owners[0] == 7) << fatal;
}

static void CheckChannelBlocks(KAllocator& allocator)
{
    std::byte borrowed[]{std::byte{1}, std::byte{2}, std::byte{3}};
    KMemChannel source(allocator, 4, 4, 4), target(allocator);
    expect(ktl::status::succeeded(source.CaptureBorrowed(borrowed))) << fatal;
    expect(ktl::status::succeeded(source.SetCursor(0, KMemChannel::eBeforeEnd))) << fatal;
    std::byte tail[]{std::byte{4}, std::byte{5}, std::byte{6}, std::byte{7}, std::byte{8}};
    expect(ktl::status::succeeded(source.Write(sizeof(tail), tail))) << fatal;
    KMemRef before, after;
    expect(ktl::status::succeeded(source.GetBlock(1, before))) << fatal;
    expect(ktl::status::succeeded(target.TakeBlocks(source))) << fatal;
    expect(source.Size() == 0 && source.GetBlockCount() == 0) << fatal;
    expect(ktl::status::succeeded(target.GetBlock(1, after)) && before._Address == after._Address) << fatal;
    expect(ktl::status::succeeded(target.GetBlock(2, after)) && after._Param == 1 && after._Size == 4) << fatal;
    borrowed[1] = std::byte{9};
    std::byte result[10]{};
    std::uint32_t read = 0;
    expect(ktl::status::succeeded(target.Read(sizeof(result), result, &read)) && read == 8) << fatal;
    expect(result[1] == std::byte{9} && std::memcmp(result + 3, tail, sizeof(tail)) == 0) << fatal;
    expect(ktl::status::succeeded(target.SetCursor(1, KMemChannel::eBeforeEnd))) << fatal;
    target.SetReadFullRequired(true);
    expect(target.Read(2, result) == K_STATUS_COULD_NOT_READ_STREAM) << fatal;
    expect(target.ResetCursor() == K_STATUS_COULD_NOT_READ_STREAM) << fatal;
    target.Reset();
    expect(ktl::status::succeeded(target.Write(1, tail)) && borrowed[1] == std::byte{9}) << fatal;
}

static void CheckDom(KAllocator& allocator)
{
    KIMutableDomNode::SPtr root, first, second;
    expect(ktl::status::succeeded(KDom::CreateEmpty(root, allocator, KTL_TAG_TEST))) << fatal;
    expect(ktl::status::succeeded(root->SetName(L"root"))) << fatal;
    expect(ktl::status::succeeded(root->SetValue(KVariant(false)))) << fatal;
    KDom::UnicodeOutputStream::SPtr stream;
    expect(ktl::status::succeeded(KDom::CreateOutputStream(stream, allocator, KTL_TAG_TEST))) << fatal;
    expect(ktl::status::succeeded(KDom::ToStream(root, *stream))) << fatal;
    expect(*static_cast<const wchar_t*>(stream->GetBuffer()->GetBuffer()) == L'\ufeff') << fatal;
    KString::SPtr xml;
    expect(ktl::status::succeeded(KDom::ToString(root, allocator, xml))) << fatal;
    expect(!xml->HasBOM()) << fatal;
    expect(xml->AsView().contains(L"ktl:BOOLEAN") && xml->AsView().contains(L"FALSE")) << fatal;
    KIDomNode::SPtr decoded;
    expect(ktl::status::succeeded(KDom::FromString(*xml, allocator, decoded))) << fatal;
    expect(decoded->GetValue().Type() == KVariant::Type_BOOLEAN && !static_cast<bool>(decoded->GetValue())) << fatal;
    WCHAR name[] = L"item";
    expect(ktl::status::succeeded(root->AddChild({L"ns", name}, first))) << fatal;
    name[0] = L'X';
    expect(ktl::status::succeeded(root->AddChild({L"ns", L"item"}, second))) << fatal;
    expect(std::wstring_view(first->GetName().Name) == L"item") << fatal;
    expect(first->GetName().Name == second->GetName().Name) << fatal;
}

static void CheckNodeLists(KAllocator& allocator)
{
    struct Node { KListEntry first, second; } a, b, c;
    KNodeList<Node> queue(offsetof(Node, second)), tail(offsetof(Node, second));
    KNodeList<Node> other;
    other.InsertHead(&a, &Node::first);
    queue.AppendTail(&a);
    tail.AppendTail(&c);
    tail.InsertBefore(&b, &c);
    queue.AppendTail(tail);
    expect(tail.IsEmpty() && queue.Count() == 3) << fatal;
    expect(queue.Successor(&a) == &b && queue.Predecessor(&c) == &b) << fatal;
    expect(queue.Remove(&b) == &b && queue.Remove(&b) == nullptr) << fatal;
    queue.InsertAfter(&b, &a);
    auto moved = std::move(queue);
    expect(queue.IsEmpty() && moved.PeekHead() == &a && moved.PeekTail() == &c) << fatal;
    moved.AppendTail(moved);
    expect(moved.Count() == 3 && moved.RemoveTail() == &c) << fatal;
    moved.Reset();
    expect(!moved.IsOnList(&a) && !a.second.Flink && !a.second.Blink) << fatal;
    expect(other.RemoveHead() == &a && other.RemoveHead() == nullptr) << fatal;

    struct SharedNode final : KShared<SharedNode> { KListEntry link; };
    KSharedPtr<SharedNode> node = _new(KTL_TAG_TEST, allocator) SharedNode();
    expect(node != nullptr) << fatal;
    auto const offset = ktl::LinkOffset(node.RawPtr(), &SharedNode::link);
    KNodeListShared<SharedNode> first;
    {
        KNodeListShared<SharedNode> second(offset);
        first.AppendTail(node, &SharedNode::link);
        second.AppendTail(first);
        expect(first.IsEmpty() && second.PeekHead() == node.RawPtr() && node->GetRefCount() == 2) << fatal;
        auto taken = second.RemoveTail();
        expect(second.IsEmpty() && taken.RawPtr() == node.RawPtr() && node->GetRefCount() == 2) << fatal;
        second.AppendTail(std::move(taken));
        expect(!taken && node->GetRefCount() == 2) << fatal;
    }
    expect(node->GetRefCount() == 1 && !node->link.Flink && !node->link.Blink) << fatal;
}

static void CheckQueues()
{
    KQueue<int> pending;
    expect(pending.Enq(3) && pending.Enq(7)) << fatal;
    pending.ResetCursor();
    int value;
    expect(pending.Next(value) && value == 3) << fatal;
    expect(pending.Deq(value) && value == 3) << fatal;
    expect(pending.Next(value) && value == 7 && !pending.Next(value)) << fatal;
    expect(pending.Deq(value) && value == 7 && pending.IsEmpty()) << fatal;

    KPriorityQueue<int> heap([](int const& a, int const& b) { return a - b; });
    for (int item : {8, 3, 8, 1}) { expect(ktl::status::succeeded(heap.Push(item))) << fatal; }
    auto moved = std::move(heap);
    for (int expected : {1, 3, 8, 8})
    {
        expect(moved.Peek(value) && value == expected) << fatal;
        expect(moved.Pop(value) && value == expected) << fatal;
    }
    expect(!moved.Pop(value)) << fatal;
}

static void CheckArrayAndStringSizes(KAllocator& allocator)
{
    struct Cell { int value = 42; };
    auto cells = _newArray<Cell>(KTL_TAG_TEST, allocator, 2, 3, 4);
    expect(cells && KAllocatorSupport::GetAllocatedSize(cells) == 24 * sizeof(Cell) && cells[23].value == 42) << fatal;
    expect(KAllocatorSupport::GetAllocationCaller(cells) != nullptr) << fatal;
    _deleteArray(cells);

    // An invariant hook can decline to trap. Do not allocate a wrapped size in that case.
    static std::atomic<unsigned> failures{0};
    auto previous = SetKInvariantCallout([](const char*, const char*, std::uint32_t) -> std::uint8_t { ++failures; return false; });
    auto tooMany = _newArray<Cell>(KTL_TAG_TEST, allocator, 256, 256, 65536);
    auto tooLarge = _newArray<Cell>(KTL_TAG_TEST, allocator, UINT32_MAX / sizeof(Cell) + 1);
    // The DOM must reject an unrepresentable byte count before reading the input.
    WCHAR text[] = L"A";
    KStringView largeXml(text, KStringView::MaxLength, KStringView::MaxLength);
    KIMutableDomNode::SPtr root;
    auto status = KDom::FromString(largeXml, allocator, root);
    SetKInvariantCallout(previous);
    expect(failures == 3 && !tooMany && !tooLarge) << fatal;
    expect(status == ktl::status::integer_overflow && !root) << fatal;
}

static void CheckAllocators(KtlSystem& system)
{
    auto& paged = system.PagedAllocator();
    auto& nonPaged = system.NonPagedAllocator();
    auto pagedBefore = paged.GetAllocsRemaining();
    auto nonPagedBefore = nonPaged.GetAllocsRemaining();
    auto block = KAllocatorSupport::Allocate(&paged, 37, KTL_TAG_TEST);
    expect(block && reinterpret_cast<std::uintptr_t>(block) % 16 == 0) << fatal;
    expect(KAllocatorSupport::GetAllocationTag(block) == KTL_TAG_TEST) << fatal;
    expect(KAllocatorSupport::GetAllocatedSize(block) == 37) << fatal;
    expect(KAllocatorSupport::GetAllocationCaller(block) != nullptr) << fatal;
    expect(&KAllocatorSupport::GetAllocator(block) == &paged) << fatal;
    expect(paged.GetAllocsRemaining() == pagedBefore + 1) << fatal;
    expect(nonPaged.GetAllocsRemaining() == nonPagedBefore) << fatal;
    KAllocatorSupport::Free(block);
    expect(KAllocatorSupport::Allocate(&paged, SIZE_MAX, KTL_TAG_TEST) == nullptr) << fatal;
    expect(paged.GetAllocsRemaining() == pagedBefore) << fatal;

    auto& pages = system.PageAlignedRawAllocator();
    auto pagesBefore = pages.GetAllocsRemaining();
    KIoBufferElement::SPtr element;
    void* buffer = nullptr;
    auto size = opensf::os::page_size();
    expect(size > 0) << fatal;
    expect(ktl::status::succeeded(KIoBufferElement::CreateNew(size, element, buffer, nonPaged))) << fatal;
    expect(reinterpret_cast<std::uintptr_t>(buffer) % size == 0) << fatal;
    auto bytes = static_cast<std::byte*>(buffer);
    expect(std::all_of(bytes, bytes + size, [](auto byte) { return byte == std::byte{}; })) << fatal;
    expect(element->SetPageAccess(0) == STATUS_INVALID_PARAMETER) << fatal;
    KIoBufferElement::SPtr reference;
    expect(ktl::status::succeeded(KIoBufferElement::CreateReference(*element, 0, size, reference, nonPaged))) << fatal;
    expect(reference->SetPageAccess(KIoBufferElement::PageAccess::ReadOnly) == STATUS_INVALID_PARAMETER) << fatal;
    reference.Reset();
    expect(ktl::status::succeeded(element->SetPageAccess(KIoBufferElement::PageAccess::NoAccess))) << fatal;
    expect(ktl::status::succeeded(element->SetPageAccess(KIoBufferElement::PageAccess::ReadWrite))) << fatal;
    bytes[0] = std::byte{42};
    expect(ktl::status::succeeded(element->SetPageAccess(KIoBufferElement::PageAccess::ReadOnly))) << fatal;
    expect(bytes[0] == std::byte{42}) << fatal;
    element.Reset();
    expect(pages.GetAllocsRemaining() == pagesBefore) << fatal;
}

static void CheckBufferAndReferences(KAllocator& allocator)
{
    KBuffer::SPtr buffer, expected;
    expect(ktl::status::succeeded(KBuffer::Create(6, buffer, allocator))) << fatal;
    expect(ktl::status::succeeded(KBuffer::Create(6, expected, allocator))) << fatal;
    std::memcpy(buffer->GetBuffer(), "abcdef", 6);
    std::memcpy(expected->GetBuffer(), "ababcd", 6);
    buffer->Move(2, 0, 4);
    expect(*buffer == *expected) << fatal;
    buffer->Zero(5, 1);
    expect(*buffer != *expected) << fatal;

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
    expect(buffer->GetRefCount() == 1) << fatal;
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
        expect(state.TryToScheduleCalloutOnFinalHeld());
        sync.arrive_and_wait();
        ktl::AwaitableState snapshot;
        bool finalized = state.TryToFinalize(&snapshot);
        sync.arrive_and_wait();
        expect(finalized != suspended && state.IsSuspended() == suspended);
        expect(state.ResetCalloutOnFinalHeld() && !state.ResetCalloutOnFinalHeld());
        expect(state.IsReady() && state.IsFinalHeld() == finalized);
        if (finalized) { expect(snapshot.IsReady() && snapshot.IsCalloutOnFinalHeld()); }
    }
    worker.join();
}

namespace
{
    const boost::ut::suite<"KCore"> tests = []
    {
        using boost::ut::operator""_test;
        "KCore/Clocks"_test = [] { CheckClocks(); };
        "KCore/VariantStorage"_test = [] { CheckVariantStorage(KtlSystem::GlobalNonPagedAllocator()); };
        "KCore/HashTable"_test = [] { CheckHashTable(KtlSystem::GlobalNonPagedAllocator()); };
        "KCore/Callbacks"_test = [] { CheckCallbacks(KtlSystem::GlobalNonPagedAllocator()); };
        "KCore/GuidStrings"_test = [] { CheckGuidStrings(KtlSystem::GlobalNonPagedAllocator()); };
        "KCore/StringsAndNumbers"_test = [] { CheckStringsAndNumbers(KtlSystem::GlobalNonPagedAllocator()); };
        "KCore/OwnedText"_test = [] { CheckOwnedText(KtlSystem::GlobalNonPagedAllocator()); };
        "KCore/ParsedText"_test = [] { CheckParsedText(KtlSystem::GlobalNonPagedAllocator()); };
        "KCore/ArrayStorage"_test = [] { CheckArrayStorage(KtlSystem::GlobalNonPagedAllocator()); };
        "KCore/ChannelBlocks"_test = [] { CheckChannelBlocks(KtlSystem::GlobalNonPagedAllocator()); };
        "KCore/ArrayAndStringSizes"_test = [] { CheckArrayAndStringSizes(KtlSystem::GlobalNonPagedAllocator()); };
        "KCore/Dom"_test = [] { CheckDom(KtlSystem::GlobalNonPagedAllocator()); };
        "KCore/NodeLists"_test = [] { CheckNodeLists(KtlSystem::GlobalNonPagedAllocator()); };
        "KCore/Queues"_test = [] { CheckQueues(); };
        "KCore/Allocators"_test = [] { CheckAllocators(KtlSystem::GetDefaultKtlSystem()); };
        "KCore/ModuleOwnership"_test = [] { CheckModuleOwnership(KtlSystem::GlobalNonPagedAllocator()); };
        "KCore/ModuleText"_test = [] { CheckModuleText(KtlSystem::GlobalNonPagedAllocator()); };
        "KCore/BufferAndReferences"_test = [] { CheckBufferAndReferences(KtlSystem::GlobalNonPagedAllocator()); };
        "KCore/AwaitableRace"_test = [] { CheckAwaitableRace(); };
    };
}
