#include <algorithm>
#include <barrier>
#include <chrono>
#include <cstring>
#include <thread>
#include <ktl.h>

static void CheckClocks()
{
    using namespace std::chrono;
    using ticks = duration<int64_t, std::ratio<1, 10'000'000>>;
    auto before = duration_cast<ticks>(steady_clock::now().time_since_epoch()).count();
    auto performance = KNt::GetPerformanceTime();
    auto after = duration_cast<ticks>(steady_clock::now().time_since_epoch()).count();
    KInvariant(before <= performance && performance <= after);

    constexpr int64_t unixEpoch = 116444736000000000LL;
    KLocalStringA<32> text;
    KInvariant(text.FromSystemTimeToIso8601(0));
    KInvariant(text.Compare(KStringViewA("1601-01-01T00:00:00Z")) == 0);
    KInvariant(text.FromSystemTimeToIso8601(unixEpoch - 1));
    KInvariant(text.Compare(KStringViewA("1969-12-31T23:59:59Z")) == 0);
    KInvariant(text.FromSystemTimeToIso8601(unixEpoch + 951782400LL * ticks::period::den));
    KInvariant(text.Compare(KStringViewA("2000-02-29T00:00:00Z")) == 0);

    auto utc = [] { return duration_cast<ticks>(system_clock::now().time_since_epoch()).count(); };
    auto start = utc();
    auto now = KNt::GetSystemTime() - unixEpoch;
    KInvariant(start <= now && now <= utc());
}

static void CheckGuidStrings(KAllocator& allocator)
{
    KGuid guid(0x0123abcd, 0x45ef, 0x6789, 0x80, 0x09, 0xab, 0xcd, 0xef, 0x01, 0x23, 0x45);
    constexpr WCHAR expected[] = L"{0123abcd-45ef-6789-8009-abcdef012345}";
    KWString text(allocator, guid);
    KInvariant(NT_SUCCESS(text.Status()));
    auto& value = static_cast<UNICODE_STRING&>(text);
    KInvariant(value.Length == sizeof(expected) - sizeof(WCHAR));
    KInvariant(value.MaximumLength >= sizeof(expected));
    KInvariant(std::memcmp(value.Buffer, expected, sizeof(expected)) == 0);

    KGuid parsed;
    KLocalStringA<39> narrow;
    KInvariant(narrow.AppendChar('!') && narrow.FromGUID(guid, TRUE));
    KInvariant(narrow.Compare(KStringViewA("!{0123abcd-45ef-6789-8009-abcdef012345}")) == 0);
    KInvariant(narrow.RightString(38).ToGUID(parsed) && parsed == guid);
    KInvariant(!narrow.FromGUID(guid, TRUE) && narrow.Length() == 39);
    KWString name(allocator, L"Log");
    name += guid;
    KInvariant(NT_SUCCESS(name.Status()));
    KInvariant(NT_SUCCESS(name.ExtractGuidSuffix(parsed)) && parsed == guid);
    name = L"Log{0123ABCD-45ef-6789-8009-AbCdEf012345}";
    KInvariant(NT_SUCCESS(name.ExtractGuidSuffix(parsed)) && parsed == guid);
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
    KInvariant(NT_SUCCESS(name.Status()) && name.CompareTo(L"AbCAbC") == 0);
    KInvariant(name.CompareTo(L"abcabc", TRUE) == 0 && name.CompareTo(L"abcabc") != 0);
    WCHAR counted[] = {L'x', 0, L'y'};
    UNICODE_STRING source{sizeof(counted), sizeof(counted), counted};
    name = source;
    KInvariant(name.Length() == sizeof(counted) && name.Compare(source) == 0 && name.CompareTo(L"x") > 0);
    KInvariant(name.AsView() == std::wstring_view(counted, 3));
    KStringView view(source);
    ULONG pos = 7;
    KInvariant(view.Find(0, pos) && pos == 1);
    KInvariant(view.RFind(L'y', pos) && pos == 2);
    KInvariant(view.Search(KStringView(L"y"), pos, 1) && pos == 2);
    KStringViewA repeated("ababa");
    KInvariant(repeated.RSearch(KStringViewA("aba"), pos) && pos == 2);
    KInvariant(repeated.RSearch(KStringViewA("aba"), pos, 3) && pos == 0);
    KInvariant(!repeated.RSearch(KStringViewA("aba"), pos, 1) && pos == 0);
    KInvariant(!repeated.Search(KStringViewA(""), pos));

    KWString binary(allocator, UINT64_MAX, 2);
    KInvariant(NT_SUCCESS(binary.Status()) && binary.Length() == 64 * sizeof(WCHAR));
    KInvariant(binary.CompareTo(L"1111111111111111111111111111111111111111111111111111111111111111") == 0);
    KInvariant(KWString(allocator, 255, 16).CompareTo(L"FF") == 0);
    KInvariant(KWString(allocator, 255, 8).CompareTo(L"377") == 0);
    KInvariant(KWString(allocator, UINT64_MAX, 0).CompareTo(L"18446744073709551615") == 0);
    KInvariant(KWString(allocator, 42, 3).Status() == STATUS_INVALID_PARAMETER);

    KLocalString<20> number;
    LONGLONG signedValue;
    KInvariant(number.FromLONGLONG(INT64_MIN) && number.Compare(KStringView(L"-9223372036854775808")) == 0);
    KInvariant(number.ToLONGLONG(signedValue) && signedValue == INT64_MIN);
    KInvariant(!KStringView(L"9223372036854775808").ToLONGLONG(signedValue) && signedValue == 0);
    KInvariant(!KStringView(L"-9223372036854775809").ToLONGLONG(signedValue) && signedValue == 0);
    ULONGLONG unsignedValue;
    KInvariant(KStringViewA("  0X0000ff  ").ToULONGLONG(unsignedValue) && unsignedValue == 255);
    KInvariant(!KStringViewA("28446744073709551616").ToULONGLONG(unsignedValue) && unsignedValue == 0);
    KInvariant(!KStringView(L"1\u0131").ToULONGLONG(unsignedValue) && unsignedValue == 0);
    KLocalStringA<5> hex;
    KInvariant(hex.AppendChar(':') && hex.FromULONGLONG(255, TRUE, TRUE));
    KInvariant(!hex.FromLONGLONG(1, TRUE) && hex.Compare(KStringViewA(":0xFF")) == 0);
}

static void CheckAllocators(KtlSystem& system)
{
    auto& paged = system.PagedAllocator();
    auto& nonPaged = system.NonPagedAllocator();
    auto pagedBefore = paged.GetAllocsRemaining();
    auto nonPagedBefore = nonPaged.GetAllocsRemaining();
    auto block = KAllocatorSupport::Allocate(&paged, 37, KTL_TAG_TEST);
    KInvariant(block && reinterpret_cast<uintptr_t>(block) % 16 == 0);
    KInvariant(KAllocatorSupport::GetAllocationTag(block) == KTL_TAG_TEST);
    KInvariant(KAllocatorSupport::GetAllocatedSize(block) == 37);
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
    auto size = KNt::GetPageSize();
    KInvariant(NT_SUCCESS(KIoBufferElement::CreateNew(size, element, buffer, nonPaged)));
    KInvariant(reinterpret_cast<uintptr_t>(buffer) % size == 0);
    auto bytes = static_cast<unsigned char*>(buffer);
    KInvariant(std::all_of(bytes, bytes + size, [](auto byte) { return byte == 0; }));
    KInvariant(NT_SUCCESS(element->SetPageAccess(PAGE_READONLY)));
    element.Reset();
    KInvariant(pages.GetAllocsRemaining() == pagesBefore);
}

static void CheckBufferAndReferences(KAllocator& allocator)
{
    KBuffer::SPtr buffer, expected;
    KInvariant(NT_SUCCESS(KBuffer::Create(6, buffer, allocator)));
    KInvariant(NT_SUCCESS(KBuffer::Create(6, expected, allocator)));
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
    if (!NT_SUCCESS(KtlSystem::Initialize())) { return 1; }
    auto& system = KtlSystem::GetDefaultKtlSystem();
    CheckClocks();
    CheckGuidStrings(system.NonPagedAllocator());
    CheckStringsAndNumbers(system.NonPagedAllocator());
    CheckAllocators(system);
    CheckBufferAndReferences(system.NonPagedAllocator());
    CheckAwaitableRace();
    KtlSystem::Shutdown();
    return 0;
}
