import std;
import boost.ut;
import opensf.ktl.core;

int main()
{
    using namespace boost::ut;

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
