import std;
import boost.ut;
import opensf.ktl.memory;

namespace
{
    struct SharedValue final : KObject<SharedValue>, KShared<SharedValue>, KWeakRefType<SharedValue>
    {
        static constexpr bool KIsSharedClassImp = true;
        explicit SharedValue(unsigned& destroyed) : destroyed_(destroyed) {}
        ~SharedValue() override { ++destroyed_; }

    private:
        unsigned& destroyed_;
    };
}

void CheckModuleOwnership(KAllocator& allocator)
{
    using namespace boost::ut;

    int evaluations = 0;
    ktl::DebugAssert([&] { return ++evaluations == 1; });
#if DBG
    expect(evaluations == 1);
#else
    expect(evaluations == 0);
#endif

    auto before = allocator.GetAllocsRemaining();
    unsigned destroyed = 0;
    {
        KSharedPtr<SharedValue> owner = new(KTL_TAG_TEST, allocator) SharedValue(destroyed);
        expect(owner && ktl::status::succeeded(owner->Status())) << fatal;
        expect(&owner->GetThisAllocator() == &allocator && owner->GetThisAllocationTag() == KTL_TAG_TEST);
        auto weak = owner->GetWeakRef();
        auto hold = weak->TryGetTarget();
        expect(hold == owner && hold->GetRefCount() == 2) << fatal;
        expect(!owner.Reset() && destroyed == 0);
        expect(hold.Reset() && destroyed == 1);
        expect(!weak->IsAlive() && !weak->TryGetTarget());
    }
    {
        struct Element { int value = 17; };
        KUniquePtr<Element, ArrayDeleter<Element>> array(_newArray<Element>(KTL_TAG_ARRAY, allocator, 2, 3));
        expect(array && array.get()[5].value == 17) << fatal;
        expect(KAllocatorSupport::GetAllocatedSize(array.get()) == 6 * sizeof(Element));
        KUniquePtr<std::byte, ArrayDeleter<std::byte>> bytes(_newArray<std::byte>(KTL_TAG_ARRAY, allocator, 8));
        expect(bytes && bytes.get()[7] == std::byte{}) << fatal;
        bytes.get()[0] = std::byte{42};
        unsigned offset = 0;
        KMemCpySafe(bytes.get() + 4, 4, bytes.get() + offset++, 4);
        expect(offset == 1 && bytes.get()[4] == std::byte{42} && bytes.get()[7] == std::byte{});
        KMemCpySafe(nullptr, 0, nullptr, 0);
    }
    expect(allocator.GetAllocsRemaining() == before);
}
