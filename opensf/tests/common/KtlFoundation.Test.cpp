// Common also forward-declares KGuid before including the KTL API.
struct KGuid;

import std;
import boost.ut;
import opensf.ktl.status;
import opensf.ktl.types;
import opensf.ktl.memory;

namespace
{
    struct StreamId : KStrongType<StreamId, KGuid> { using KStrongType::KStrongType; };
    struct ContainerId : KStrongType<ContainerId, KGuid> { using KStrongType::KStrongType; };
    static_assert(sizeof(StreamId) == sizeof(opensf::guid));
    static_assert(!std::is_constructible_v<StreamId, ContainerId>);
    static_assert(!std::is_assignable_v<StreamId&, ContainerId>);
}

int main()
{
    using namespace boost::ut;

    "StatusSeverityDistinguishesWarningsFromErrors"_test = []
    {
        namespace status = ktl::status;
        expect(status::succeeded(status::pending));
        expect(status::succeeded(K_STATUS_BUFFER_TOO_SMALL));
        expect(!status::succeeded(status::buffer_overflow) && !status::is_error(status::buffer_overflow));
        expect(!status::succeeded(status::buffer_too_small) && status::is_error(status::buffer_too_small));
        expect(KtlStatusFacilityCode(K_STATUS_LOG_STRUCTURE_FAULT) == FacilityLogger);
    };

    "StrongIdsPreserveGuidValues"_test = []
    {
        KGuid id;
        expect(id.IsNull());
        id.CreateNew();
        expect(!id.IsNull());
        opensf::guid raw = id;
        StreamId original(id);
        auto copy = original;
        expect(copy == original && copy.Get() == raw);
        copy.GetReference().SetToNull();
        expect(copy != original && original.Get() == raw);
    };

    "SharedPointerTransfersAnExistingReference"_test = []
    {
        struct Counted final : KSharedBase
        {
            unsigned releases = 0;
            void OnDelete() override { ++releases; }
        } value;

        KSharedPtr<Counted> first(&value);
        KSharedPtr<Counted> second;
        second.Attach(first.Detach());
        expect(!first && second.RawPtr() == &value && value.GetRefCount() == 1);
        auto moved = std::move(second);
        expect(!second && moved.RawPtr() == &value && value.releases == 0);
        expect(moved.Reset() && value.releases == 1);
    };
}
