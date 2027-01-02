import std;
import boost.ut;
import opensf.ktl.core;
import opensf.ktl.utf;

int main()
{
    using namespace boost::ut;

    "ConcurrentCoreStartupPublishesOneSystem"_test = []
    {
        std::array<KtlSystemCore*, 4> systems{};
        std::barrier start(static_cast<std::ptrdiff_t>(systems.size()));
        {
            std::vector<std::jthread> workers;
            for (auto& system : systems)
            {
                workers.emplace_back([&] {
                    start.arrive_and_wait();
                    system = KtlSystemCoreImp::TryGetDefaultKtlSystemCore();
                });
            }
        }
        expect(systems.front() != nullptr) << fatal;
        expect(std::ranges::all_of(systems, [&](auto* system) { return system == systems.front(); }));
        expect(KtlSystemCoreImp::TryGetDefaultKtlSystemCore() == systems.front());
    };

    "CoreAllocatorsOwnChannelsWithoutFullRuntimeStartup"_test = []
    {
        auto* system = KtlSystemCoreImp::TryGetDefaultKtlSystemCore();
        expect(system != nullptr) << fatal;
        expect(system == &KtlSystemCoreImp::GetDefaultKtlSystemCore());
        auto& paged = system->PagedAllocator();
        auto& nonPaged = system->NonPagedAllocator();
        auto const before = paged.GetAllocsRemaining();
        {
            KMemChannel::UPtr channel(new (KTL_TAG_TEST, paged) KMemChannel(nonPaged, 4, 4, 4));
            expect(channel != nullptr) << fatal;
            expect(paged.GetAllocsRemaining() == before + 1);
            expect(&channel->Allocator() == &nonPaged);
            expect(channel->Write(6, "abcdef") == ktl::status::success) << fatal;
            KMemRef tail;
            expect(channel->GetBlock(1, tail) == ktl::status::success) << fatal;
            expect(tail._Size == 4 && tail._Param == 2 && std::memcmp(tail._Address, "ef", 2) == 0);
        }
        expect(paged.GetAllocsRemaining() == before);
    };

    "TaggedAllocationFailureSkipsConstruction"_test = []
    {
        struct FailingAllocator : KtlCoreNonPageAlignedAllocator
        {
            FailingAllocator() : KtlCoreNonPageAlignedAllocator(nullptr) {}
            void* AllocWithTag(std::size_t, std::uint32_t) override { return nullptr; }
        } allocator;
        struct Probe
        {
            explicit Probe(unsigned& count) { ++count; }
        };
        unsigned count = 0;
        expect(new (KTL_TAG_TEST, allocator) Probe(count) == nullptr);
        expect(new (KTL_TAG_TEST, allocator) Probe[2]{Probe(count), Probe(count)} == nullptr);
        expect(count == 0);
    };

    "TaggedConstructionFailureReleasesStorage"_test = []
    {
        struct Failure {};
        struct Probe
        {
            Probe() { throw Failure{}; }
        };
        KtlCoreNonPageAlignedAllocator allocator(nullptr);
        expect(throws<Failure>([&] { new (KTL_TAG_TEST, allocator) Probe; }));
        expect(throws<Failure>([&] { new (KTL_TAG_TEST, allocator) Probe[2]; }));
        expect(allocator.GetAllocsRemaining() == 0);
    };

    "CoreUtfPreservesEmbeddedNullsAndSurrogatePairs"_test = []
    {
        constexpr std::string_view bytes("A\0\xf0\x9f\x8c\x8d", 6);
        auto wide = Utf8To16(bytes);
        expect(wide == std::wstring_view(L"A\0\U0001f30d", 4));
        expect(Utf16To8(wide) == bytes);
    };

    "ManualAndAutoResetEventsConsumeSignalsDifferently"_test = []
    {
        KEvent manual(true, true);
        expect(manual.WaitUntilSet(0) && manual.WaitUntilSet(0));
        manual.ResetEvent();
        expect(!manual.WaitUntilSet(0));

        KAutoResetEvent single;
        single.SetEvent();
        single.SetEvent();
        expect(single.WaitUntilSet(0));
        expect(!single.WaitUntilSet(0));
    };
}
