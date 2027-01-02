// Common also forward-declares KGuid before including the KTL API.
struct KGuid;

import std;
import boost.ut;
import opensf.ktl.status;
import opensf.ktl.types;
import opensf.ktl.memory;
import opensf.ktl.collections;
import opensf.ktl.rtti;
import opensf.ktl.scope_exit;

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

    "RuntimeTypesAcrossInheritance"_test = []
    {
        struct Base : KRTT, KSharedBase { void OnDelete() override {} };
        struct Derived : Base {};
        struct Leaf final : Derived {} value;
        struct Other final : Base {};
        KSharedPtr<Base> pointer(&value);
        expect(is_type<Base>(pointer) && is_type<Derived>(pointer));
        expect(is_type<Leaf>(pointer.RawPtr()) && !is_type<Other>(pointer));
        pointer.Reset();
        expect(!is_type<Leaf>(pointer));
    };

    "LegacyRuntimeInquiryControlsMutablePointers"_test = []
    {
        struct Legacy : KRTT, KSharedBase
        {
            const char* _TypeInquiry_() { return "Legacy"; }
            bool IsType(TypeAddr type) override
            {
                return (enabled && type == static_cast<TypeAddr>(&Legacy::_TypeInquiry_)) || KRTT::IsType(type);
            }
            void OnDelete() override {}
            bool enabled = false;
        } value;
        KSharedPtr<Legacy> pointer(&value);
        KRTT* base = &value;
        expect(!is_type<Legacy>(base) && !is_type<Legacy>(pointer));
        value.enabled = true;
        expect(is_type<Legacy>(base) && is_type<Legacy>(pointer));
        pointer.Reset();
        expect(!is_type<Legacy>(pointer));
    };

    "ScopeExitOwnsMoveOnlyCleanupUntilReturn"_test = []
    {
        std::promise<int> result;
        auto ready = result.get_future();
        {
            ktl::ScopeExit publish([owner = std::move(result)]() mutable { owner.set_value(42); });
            expect(ready.wait_for(std::chrono::seconds(0)) == std::future_status::timeout);
        }
        expect(ready.get() == 42);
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

    "FixedArrayNodesCanBeIndexedAndQueuedIndependently"_test = []
    {
        struct Node
        {
            int key;
            KListEntry pending;
            KTableEntry index;
        };
        KArray<Node> nodes(3, 3, 0);
        expect(ktl::status::succeeded(nodes.Status())) << fatal;
        KNodeList<Node> pending;
        KNodeTable<Node> index(ktl::LinkOffset(nodes.Data(), &Node::index),
            +[](Node& a, Node& b) -> std::int32_t { return a.key - b.key; });
        for (auto& node : nodes)
        {
            node.key = 3 - static_cast<int>(pending.Count());
            pending.AppendTail(&node, &Node::pending);
            expect(index.Insert(node));
        }
        expect(index.VerifyTable() && index.First() == &nodes[2]);
        expect(pending.RemoveHead() == &nodes[0]);
        expect(index.Last() == &nodes[0]);
        while (auto* node = index.First()) { index.Remove(*node); }
        expect(pending.Count() == 2 && pending.PeekTail() == &nodes[2]);
    };
}
