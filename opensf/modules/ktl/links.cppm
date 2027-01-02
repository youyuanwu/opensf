/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    opensf.ktl.links

    Description:
      Kernel Template Library (KTL): General Raw Linked List Definitions

    History:
      richhas          23-Sep-2010         Initial version.

--*/
export module opensf.ktl.links;
import opensf.ktl.diagnostics;

export class LinkListEntry
{
    LinkListEntry(LinkListEntry const&) = delete;
    LinkListEntry& operator=(LinkListEntry const&) = delete;

public:
    inline
    LinkListEntry();

    inline LinkListEntry&
    InsertAfter(LinkListEntry& After);

    inline LinkListEntry&
    Remove();

    inline bool
    IsLinked();

    inline LinkListEntry&
    GetNext();

    inline LinkListEntry&
    GetPrevious();

private:
    inline void
    InitLinks();

protected:
    LinkListEntry* _Next;
    LinkListEntry* _Prev;
};

export class LinkListHeader : private LinkListEntry
{
    LinkListHeader(LinkListHeader const&) = delete;
    LinkListHeader& operator=(LinkListHeader const&) = delete;

public:
    inline
    LinkListHeader();

    operator LinkListEntry const *() { return this; }

    inline bool
    IsEmpty();

    inline bool
    IsEndOfList(LinkListEntry& Entry);

    inline LinkListEntry&
    InsertTop(LinkListEntry& NewEntry);

    inline LinkListEntry&
    InsertBottom(LinkListEntry& NewEntry);

    inline LinkListEntry&
    GetTop();

    inline LinkListEntry&
    GetBottom();
};

//** LinkList inline implementation
inline void
LinkListEntry::InitLinks()
{
    _Next = this;
    _Prev = this;
}

inline
LinkListEntry::LinkListEntry()
{
    InitLinks();
}

inline LinkListEntry&
LinkListEntry::InsertAfter(LinkListEntry& After)
{
    ktl::DebugAssert([&] { return (_Next == _Prev) && _Next == this; });
    _Next = After._Next;
    After._Next = this;
    _Prev = _Next->_Prev;
    _Next->_Prev = this;
    return *this;
}

inline LinkListEntry&
LinkListEntry::Remove()
{
    _Prev->_Next = _Next;
    _Next->_Prev = _Prev;
    InitLinks();
    return *this;
}

inline bool
LinkListEntry::IsLinked()
{
    return _Prev != this;
}

inline LinkListEntry&
LinkListEntry::GetNext()
{
    return *_Next;
}

inline LinkListEntry&
LinkListEntry::GetPrevious()
{
    return *_Prev;
}

//** ListListHeader inline implementation
inline
LinkListHeader::LinkListHeader()
{
}

inline bool
LinkListHeader::IsEmpty()
{
    return !IsLinked();
}

inline bool
LinkListHeader::IsEndOfList(LinkListEntry& Entry)
{
    return this == &Entry;
}

inline LinkListEntry&
LinkListHeader::InsertTop(LinkListEntry& NewEntry)
{
    NewEntry.InsertAfter(*this);
    return NewEntry;
}

inline LinkListEntry&
LinkListHeader::InsertBottom(LinkListEntry& NewEntry)
{
    NewEntry.InsertAfter(*_Prev);
    return NewEntry;
}

inline LinkListEntry&
LinkListHeader::GetTop()
{
    ktl::DebugAssert([&] { return !IsEmpty(); });
    return *_Next;
}

inline LinkListEntry&
LinkListHeader::GetBottom()
{
    ktl::DebugAssert([&] { return !IsEmpty(); });
    return *_Prev;
}
