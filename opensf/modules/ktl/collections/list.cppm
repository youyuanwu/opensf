/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    knodelist

    Allocation-free intrusive lists. The link offset selects which embedded
    KListEntry to use when an object belongs to multiple lists.

--*/

module;

#include <cstdint>

export module opensf.ktl.collections:list;
import std;
import opensf.ktl.memory;

// IPC free lists also link raw storage between object lifetimes.
export struct KListLink
{
    KListLink* Flink;
    KListLink* Blink;
};

export struct KListEntry : KListLink
{
    KListEntry() : KListLink{nullptr, nullptr} {}
    ~KListEntry() { ktl::Invariant(Flink == nullptr && Blink == nullptr, "Flink == nullptr && Blink == nullptr"); }
};

export namespace ktl
{
    // Unlike offsetof, this also works for hooks in non-standard-layout objects.
    template<class T, class Link>
    std::uint32_t LinkOffset(T const* object, Link T::* member)
    {
        static_assert(sizeof(T) <= UINT32_MAX);
        return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&(object->*member)) -
                                          reinterpret_cast<std::uintptr_t>(object));
    }
}

export template <class T>
class KNodeList
{
public:
    // A default-constructed list binds its link on the first member-aware insertion.
    KNodeList() = default;
    KNodeList(std::uint32_t linkOffset) : _LinkOffset(linkOffset) {}
    KNodeList(KNodeList const&) = delete;
    KNodeList& operator=(KNodeList const&) = delete;

    KNodeList(KNodeList&& source) : KNodeList(source._LinkOffset)
    {
        AppendTail(source);
    }

    ~KNodeList() { Reset(); }

    std::uint32_t GetLinkOffset() const { return _LinkOffset; }
    std::uint32_t Count() const { return _Count; }
    bool IsEmpty() const { return _Head.Flink == &_Head; }

    void InsertHead(/* [in] */ T* object) { Insert(object, _Head.Flink); }
    void AppendTail(T* object) { Insert(object, &_Head); }

    void InsertHead(T* object, KListEntry T::* member)
    {
        BindLink(object, member);
        InsertHead(object);
    }

    void AppendTail(T* object, KListEntry T::* member)
    {
        BindLink(object, member);
        AppendTail(object);
    }

    void InsertBefore(/* [in] */ T* object, /* [in] */ T* target) { Insert(object, Link(target)); }
    void InsertAfter(/* [in] */ T* object, /* [in] */ T* target) { Insert(object, Link(target)->Flink); }

    void AppendTail(KNodeList& source)
    {
        if (this == &source || source.IsEmpty()) return;
        if (_LinkOffset == UINT32_MAX) _LinkOffset = source._LinkOffset;
        ktl::Invariant(source._LinkOffset == _LinkOffset, "source._LinkOffset == _LinkOffset");

        _Head.Blink->Flink = source._Head.Flink;
        source._Head.Flink->Blink = _Head.Blink;
        source._Head.Blink->Flink = &_Head;
        _Head.Blink = source._Head.Blink;
        _Count += source._Count;
        source._Head = {&source._Head, &source._Head};
        source._Count = 0;
    }

    T* PeekHead() const { return Object(_Head.Flink); }
    T* PeekTail() const { return Object(_Head.Blink); }
    T* Successor(T* target) const { return Object(Link(target)->Flink); }
    T* Predecessor(T* target) const { return Object(Link(target)->Blink); }

    bool IsOnList(T* target) const
    {
        if (IsEmpty()) return false;
        auto link = Link(target);
        if (!link->Flink) return false;
        for (auto current = _Head.Flink; current != &_Head; current = current->Flink)
        {
            if (current == link) return true;
        }
        return false;
    }

    T* RemoveHead() { return Unlink(_Head.Flink); }
    T* RemoveTail() { return Unlink(_Head.Blink); }
    T* Remove(T* object) { return IsEmpty() ? nullptr : Unlink(Link(object)); }

    void Reset()
    {
        while (!IsEmpty()) RemoveHead();
        ktl::DebugAssert([&] { return _Count == 0; });
    }

protected:
    KListLink _Head{&_Head, &_Head};
    std::uint32_t _Count = 0;
    std::uint32_t _LinkOffset = UINT32_MAX;

private:
    void BindLink(T* object, KListEntry T::* member)
    {
        auto offset = ktl::LinkOffset(object, member);
        if (_LinkOffset == UINT32_MAX) _LinkOffset = offset;
        ktl::Invariant(_LinkOffset == offset, "_LinkOffset == offset");
    }

    KListLink* Link(T* object) const
    {
        ktl::Invariant(_LinkOffset != UINT32_MAX, "_LinkOffset != UINT32_MAX");
        return reinterpret_cast<KListLink*>(reinterpret_cast<std::byte*>(object) + _LinkOffset);
    }

    T* Object(KListLink* link) const
    {
        if (link == &_Head || !link) return nullptr;
        return reinterpret_cast<T*>(reinterpret_cast<std::byte*>(link) - _LinkOffset);
    }

    void Insert(T* object, KListLink* before)
    {
        auto link = Link(object);
        ktl::Invariant(!link->Flink && !link->Blink, "!link->Flink && !link->Blink");
        link->Flink = before;
        link->Blink = before->Blink;
        before->Blink->Flink = link;
        before->Blink = link;
        ++_Count;
    }

    T* Unlink(KListLink* link)
    {
        if (link == &_Head || (!link->Flink && !link->Blink)) return nullptr;
        link->Blink->Flink = link->Flink;
        link->Flink->Blink = link->Blink;
        *link = {};
        --_Count;
        return Object(link);
    }
};

// A linked object owns one reference. Splicing transfers the entire list
// without touching reference counts; removal hands the reference to the caller.
export template <class T>
class KNodeListShared : private KNodeList<T>
{
    using Base = KNodeList<T>;

public:
    KNodeListShared() = default;
    KNodeListShared(std::uint32_t linkOffset) : Base(linkOffset) {}
    ~KNodeListShared() { Reset(); }

    using Base::Count;
    using Base::IsEmpty;
    using Base::IsOnList;
    using Base::PeekHead;
    using Base::PeekTail;
    using Base::Predecessor;
    using Base::Successor;

    void InsertHead(/* [in] */ KSharedPtr<T> object) { Base::InsertHead(object.Detach()); }
    void AppendTail(KSharedPtr<T> object) { Base::AppendTail(object.Detach()); }
    void AppendTail(KSharedPtr<T> object, KListEntry T::* member) { Base::AppendTail(object.Detach(), member); }
    void AppendTail(KNodeListShared& source) { Base::AppendTail(source); }
    void InsertBefore(/* [in] */ KSharedPtr<T> object, /* [in] */ T* target) { Base::InsertBefore(object.Detach(), target); }
    void InsertAfter(/* [in] */ KSharedPtr<T> object, /* [in] */ T* target) { Base::InsertAfter(object.Detach(), target); }

    KSharedPtr<T> RemoveHead() { return Take(Base::RemoveHead()); }
    KSharedPtr<T> RemoveTail() { return Take(Base::RemoveTail()); }
    KSharedPtr<T> Remove(T* object) { return Take(Base::Remove(object)); }

    void Reset()
    {
        while (!IsEmpty()) RemoveHead();
    }

private:
    static KSharedPtr<T> Take(T* object)
    {
        KSharedPtr<T> result;
        result.Attach(object);
        return result;
    }
};
