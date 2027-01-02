// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

export module opensf.ktl.logger.shim:tables;
import std;
export import opensf.ktl.logger;
import opensf.ktl.trace;

export namespace ktl::log
{
    inline std::int32_t compare_ids(opensf::guid const& left, opensf::guid const& right)
    {
        // The overlay orders IDs by two native-endian words, not GUID fields.
        using Words = std::array<std::uint64_t, 2>;
        auto order = std::bit_cast<Words>(left) <=> std::bit_cast<Words>(right);
        return order < 0 ? -1 : order > 0 ? 1 : 0;
    }
}

// CONSIDER: Figure out a way to make OverlayStream and OverlayContainer
// proper derivations from RvdLog counterparts

// CONSIDER: Change the GlobalTable template to be based on a
// KNodeHashTable and have need no allocations when adding and removing
// from the tables. Also place the hashing function in the table and
// not in the objects that are placed in the table

//
// Generic template of a class that supports a global table of objects
// using a scalar key.
//
export template <class T, class Key>
class GlobalTable : public KObject<GlobalTable<T, Key>>
{
    public:
        GlobalTable(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag
        );

        ~GlobalTable();

        ktl::StatusCode AddObject(
            /* [in] */ KSharedPtr<T>& Object,
            /* [in] */ Key& ObjectKey
        );

        ktl::StatusCode AddObjectNoLock(
            /* [in] */ KSharedPtr<T>& Object,
            /* [in] */ const Key& ObjectKey
        );

        ktl::StatusCode AddOrUpdateObject(
            /* [in] */ KSharedPtr<T>& Object,
            /* [in] */ Key& ObjectKey
        );

        ktl::StatusCode AddOrUpdateObjectNoLock(
            /* [in] */ KSharedPtr<T>& Object,
            /* [in] */ Key& ObjectKey
        );

        ktl::StatusCode RemoveObject(
            /* [out] */ KSharedPtr<T>& Object,
            /* [in] */ Key& ObjectKey
        );

        ktl::StatusCode RemoveObjectNoLock(
            /* [out] */ KSharedPtr<T>& Object,
            /* [in] */ const Key& ObjectKey
        );
        ktl::StatusCode LookupObject(
            /* [out] */ KSharedPtr<T>& Object,
            /* [in] */ Key& ObjectKey
        );
        ktl::StatusCode LookupObjectNoLock(
            /* [out] */ KSharedPtr<T>& Object,
            /* [in] */ const Key& ObjectKey
        );

        ktl::StatusCode GetFirstObject(
            /* [out] */ KSharedPtr<T>& Object,
            /* [out] */ Key& ObjectKey,
            /* [out] */ void*& Index
        );

        ktl::StatusCode GetFirstObjectNoLock(
            /* [out] */ KSharedPtr<T>& Object,
            /* [out] */ Key& ObjectKey,
            /* [out] */ void*& Index
        );

        ktl::StatusCode GetNextObject(
            /* [in][out] */ void*& Index,
            /* [out] */ KSharedPtr<T>& Object
        );

        ktl::StatusCode GetNextObjectNoLock(
            /* [in][out] */ void*& Index,
            /* [out] */ KSharedPtr<T>& Object
        );

        void Clear(
        );

        std::mutex& GetLock()
        {
            return(_Lock);
        }

        class Entry : public KObject<Entry>
        {
            friend class GlobalTable<T, Key>;

            public:
                Entry();
                ~Entry();

                static std::int32_t
                Comparator(Entry& Left, Entry& Right)
                {
                    // -1 if Left < Right
                    // +1 if Left > Right
                    //  0 if Left == Right
                    return(T::CompareRoutine(Left._ObjectKey, Right._ObjectKey));
                };

            private:
                KTableEntry _TableEntry;
                Key _ObjectKey;
                KSharedPtr<T> _Object;
        };

        friend Entry;

    protected:
        KAllocator& _Allocator;
        std::uint32_t _AllocationTag;

    private:
        Entry _LookupKey;
        KNodeTable<Entry> _Table;
        std::mutex _Lock;
};

template <class T, class Key>
GlobalTable<T,Key>::Entry::Entry()
{
}

template <class T, class Key>
GlobalTable<T,Key>::Entry::~Entry()
{
}

template <class T, class Key> GlobalTable<T,Key>::GlobalTable(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
    ) :
    _Allocator(Allocator),
    _AllocationTag(AllocationTag),
    _Table(ktl::LinkOffset(&_LookupKey, &Entry::_TableEntry),
           typename KNodeTable<Entry>::CompareFunction(&Entry::Comparator))
{
}

template <class T, class Key> GlobalTable<T,Key>::~GlobalTable()
{
    ktl::Invariant(_Table.Count() == 0, "_Table.Count() == 0");
}

template <class T, class Key>
ktl::StatusCode GlobalTable<T,Key>::AddObjectNoLock(
    /* [in] */ KSharedPtr<T>& Object,
    /* [in] */ const Key& ObjectKey
)
{
    ktl::StatusCode status;

    KUniquePtr<Entry> entry(new (_AllocationTag, _Allocator) Entry());

    if (! entry)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, ktl::status::insufficient_resources, 0, 0, 0);
        return(status);
    }

    status = entry->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    entry->_Object = Object;
    entry->_ObjectKey = ObjectKey;

    if (! _Table.Insert(*entry))
    {
        return ktl::status::object_name_collision;
    }

    entry.release();
    return(ktl::status::success);
}

template <class T, class Key>
ktl::StatusCode GlobalTable<T,Key>::AddObject(
    /* [in] */ KSharedPtr<T>& Object,
    /* [in] */ Key& ObjectKey
)
{
    ktl::StatusCode status;

    {
        std::lock_guard guard(_Lock);
        status = AddObjectNoLock(Object,
                                 ObjectKey);
    }

    return(status);
}

template <class T, class Key>
ktl::StatusCode GlobalTable<T,Key>::AddOrUpdateObjectNoLock(
    /* [in] */ KSharedPtr<T>& Object,
    /* [in] */ Key& ObjectKey
)
{
    _LookupKey._ObjectKey = ObjectKey;
    if (auto* entry = _Table.Lookup(_LookupKey))
    {
        entry->_Object = Object;
        return(ktl::status::success);
    }
    return AddObjectNoLock(Object, ObjectKey);
}

template <class T, class Key>
ktl::StatusCode GlobalTable<T,Key>::AddOrUpdateObject(
    /* [in] */ KSharedPtr<T>& Object,
    /* [in] */ Key& ObjectKey
)
{
    ktl::StatusCode status = ktl::status::success;

    {
        std::lock_guard guard(_Lock);
        status = AddOrUpdateObjectNoLock(Object,
                                         ObjectKey);
    }

    return(status);
}

template <class T, class Key>
ktl::StatusCode GlobalTable<T,Key>::RemoveObjectNoLock(
    /* [out] */ KSharedPtr<T>& Object,
    /* [in] */ const Key& ObjectKey
)
{
    Entry* entry = nullptr;

    _LookupKey._ObjectKey = ObjectKey;

    entry = _Table.Lookup(_LookupKey);

    if (entry == nullptr)
    {
        return(ktl::status::not_found);
    }

    _Table.Remove(*entry);

    KUniquePtr<Entry> removed(entry);
    Object = std::move(removed->_Object);

    return(ktl::status::success);
}

template <class T, class Key>
ktl::StatusCode GlobalTable<T,Key>::RemoveObject(
    /* [out] */ KSharedPtr<T>& Object,
    /* [in] */ Key& ObjectKey
)
{
    ktl::StatusCode status = ktl::status::success;

    {
        std::lock_guard guard(_Lock);
        status = RemoveObjectNoLock(Object, ObjectKey);
    }

    return(status);
}

template <class T, class Key>
ktl::StatusCode GlobalTable<T,Key>::LookupObjectNoLock(
    /* [out] */ KSharedPtr<T>& Object,
    /* [in] */ const Key& ObjectKey
)
{
    Entry* entry;

    _LookupKey._ObjectKey = ObjectKey;

    entry = _Table.Lookup(_LookupKey);

    if (entry == nullptr)
    {
        return(ktl::status::not_found);
    }

    Object = entry->_Object;

    return(ktl::status::success);
}

template <class T, class Key>
ktl::StatusCode GlobalTable<T,Key>::LookupObject(
    /* [out] */ KSharedPtr<T>& Object,
    /* [in] */ Key& ObjectKey
)
{
    ktl::StatusCode status = ktl::status::success;

    {
        std::lock_guard guard(_Lock);
        status = LookupObjectNoLock(Object,
                                    ObjectKey);
    }

    return(status);
}

template <class T, class Key>
ktl::StatusCode GlobalTable<T,Key>::GetFirstObjectNoLock(
    /* [out] */ KSharedPtr<T>& Object,
    /* [out] */ Key& ObjectKey,
    /* [out] */ void*& Index
)
{
    Entry* entry;

    entry = _Table.First();

    if (entry == nullptr)
    {
        return(ktl::status::not_found);
    }

    Object = entry->_Object;
    ObjectKey = entry->_ObjectKey;
    Index = (void*)entry;

    return(ktl::status::success);
}

template <class T, class Key>
ktl::StatusCode GlobalTable<T,Key>::GetFirstObject(
    /* [out] */ KSharedPtr<T>& Object,
    /* [out] */ Key& ObjectKey,
    /* [out] */ void*& Index
)
{
    ktl::StatusCode status = ktl::status::success;

    {
        std::lock_guard guard(_Lock);
        status = GetFirstObjectNoLock(Object, ObjectKey, Index);
    }

    return(status);
}

template <class T, class Key>
ktl::StatusCode GlobalTable<T,Key>::GetNextObjectNoLock(
    /* [in][out] */ void*& Index,
    /* [out] */ KSharedPtr<T>& Object
)
{
    ktl::Invariant(Index != nullptr, "Index != NULL");

    Entry* entry = (Entry*)Index;

    entry = _Table.Next(*entry);

    if (entry == nullptr)
    {
        return(ktl::status::not_found);
    }

    Object = entry->_Object;
    Index = (void*)entry;

    return(ktl::status::success);
}

template <class T, class Key>
ktl::StatusCode GlobalTable<T,Key>::GetNextObject(
    /* [in][out] */ void*& Index,
    /* [out] */ KSharedPtr<T>& Object
)
{
    ktl::StatusCode status = ktl::status::success;

    {
        std::lock_guard guard(_Lock);
        status = GetNextObjectNoLock(Index, Object);
    }

    return(status);
}

template <class T, class Key>
void GlobalTable<T,Key>::Clear(
)
{
    // Destroy the entry outside the lock: releasing its last reference may reenter the table.
    for (;;)
    {
        KUniquePtr<Entry> removed;
        {
            std::lock_guard guard(_Lock);
            auto* entry = _Table.First();
            if (!entry) { return; }
            _Table.Remove(*entry);
            removed.reset(entry);
        }
    }
}

export template <class T, class KeyType>
class ActiveListNoSpinlock
{
    public:
        ActiveListNoSpinlock(std::uint32_t LinkOffset) :
                _List(LinkOffset),
                _EmptyEvent(true,         // Manual Reset
                            false),       // Initial state
                _EmptyAsyncEvent(true,    // Manual Reset
                                 false),  // Initial state
                _SignalWhenEmpty(false)
        {
        }

        ~ActiveListNoSpinlock()
        {
        }

        ktl::StatusCode CreateWaitContext(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag,
            /* [out] */ KAsyncEvent::WaitContext::SPtr& WaitContext
            )
        {
            ktl::StatusCode status;

            status = _EmptyAsyncEvent.CreateWaitContext(AllocationTag, Allocator, WaitContext);

            return(status);
        }

        ktl::StatusCode Add(
            /* [in] */ T* Entry
        )
        {
            ktl::StatusCode status;

            if (! _SignalWhenEmpty)
            {
                _List.AppendTail(Entry);
                status = ktl::status::success;
            } else {
                status = ktl::status::file_closed;
            }

            return(status);
        }

        bool Remove(
            /* [in] */ T* Entry
        )
        {
            bool b = false;

            b = (_List.Remove(Entry) != nullptr);

            if (b)
            {
                if (_SignalWhenEmpty && (_List.IsEmpty()))
                {
                    _EmptyEvent.SetEvent();
                    _EmptyAsyncEvent.SetEvent();
                }
            }

            return(b);
        }

        T* RemoveHead(
        )
        {
            T* entry = nullptr;

            entry = _List.RemoveHead();

            if (_SignalWhenEmpty && (_List.IsEmpty()))
            {
                _EmptyEvent.SetEvent();
                _EmptyAsyncEvent.SetEvent();
            }

            return(entry);
        }

        T*
        PeekHead(
            )
        {
            return(_List.PeekHead());
        }

        T*
        Next(
            T* Previous
            )
        {
            T* entry = _List.Successor(Previous);
            return(entry);
        }

        T*
        Find(
            KeyType* Key
        )
        {
            T* entry = nullptr;

            entry = _List.PeekHead();
            while (entry)
            {
                if (entry->IsMyKey(*Key))
                {
                    return(entry);
                }

                entry = _List.Successor(entry);
            }

            return(nullptr);
        }

        bool IsListEmpty(
        )
        {
            bool b = false;

            b = _List.IsEmpty();

            return(b);
        }

        bool IsOnList(
          /* [in] */ T* Entry
        )
        {
            bool b = false;

            b = _List.IsOnList(Entry);

            return(b);
        }

        void WaitForEmpty(
        )
        {
            ktl::Invariant(_SignalWhenEmpty == true, "_SignalWhenEmpty == true");

            if (_List.IsEmpty())
            {
                return;
            }

            _EmptyEvent.WaitUntilSet();
        }

        void SignalWhenEmpty(
        )
        {
            _SignalWhenEmpty = true;

            if (_List.IsEmpty())
            {
                _EmptyEvent.SetEvent();
                _EmptyAsyncEvent.SetEvent();
            }
        }

    protected:
        KNodeList<T> _List;
        KEvent _EmptyEvent;
        KAsyncEvent _EmptyAsyncEvent;
        bool _SignalWhenEmpty;
};

export template <class T, class KeyType>
class ActiveList : public ActiveListNoSpinlock<T, KeyType>
{
    public:
        ActiveList(std::uint32_t LinkOffset) :
            ActiveListNoSpinlock<T, KeyType>(LinkOffset)
        {
        }

        ~ActiveList()
        {
        }

        ktl::StatusCode Add(
            /* [in] */ T* Entry
        )
        {
            ktl::StatusCode status = ktl::status::success;

            {
                std::lock_guard guard(_Lock);
                status = ActiveListNoSpinlock<T, KeyType>::Add(Entry);
            }

            return(status);
        }

        bool Remove(
            /* [in] */ T* Entry
        )
        {
            bool b = false;

            {
                std::lock_guard guard(_Lock);
                b = ActiveListNoSpinlock<T, KeyType>::Remove(Entry);
            }
            return(b);
        }

        T* RemoveHead(
        )
        {
            T* entry = nullptr;

            {
                std::lock_guard guard(_Lock);
                entry = ActiveListNoSpinlock<T, KeyType>::RemoveHead();
            }

            return(entry);
        }

        T*
        PeekHead(
            )
        {
            T* entry = nullptr;

            {
                std::lock_guard guard(_Lock);
                entry = ActiveListNoSpinlock<T, KeyType>::PeekHead();
            }

            return(entry);
        }

        T*
        Next(
            T* Previous
            )
        {
            T* entry = nullptr;

            {
                std::lock_guard guard(_Lock);
                entry = ActiveListNoSpinlock<T, KeyType>::Next(Previous);
            }

            return(entry);
        }

        T*
        Find(
            KeyType* Key
        )
        {
            T* entry = nullptr;

            {
                std::lock_guard guard(_Lock);
                entry = ActiveListNoSpinlock<T, KeyType>::Find(Key);
            }

            return(entry);
        }

        bool IsListEmpty(
        )
        {
            bool b = false;

            {
                std::lock_guard guard(_Lock);
                b = ActiveListNoSpinlock<T, KeyType>::IsListEmpty();
            }

            return(b);
        }

        bool IsOnList(
          /* [in] */ T* Entry
        )
        {
            bool b = false;

            {
                std::lock_guard guard(_Lock);
                b = ActiveListNoSpinlock<T, KeyType>::IsOnList(Entry);
            }

            return(b);
        }

        void WaitForEmpty(
        )
        {
            {
                std::lock_guard guard(_Lock);
                ktl::Invariant(this->_SignalWhenEmpty, "(this->_SignalWhenEmpty) == true");
                if (ActiveListNoSpinlock<T, KeyType>::IsListEmpty())
                {
                    return;
                }
            }

            this->_EmptyEvent.WaitUntilSet();
        }

        void SignalWhenEmpty(
        )
        {
            {
                std::lock_guard guard(_Lock);
                ActiveListNoSpinlock<T, KeyType>::SignalWhenEmpty();
            }
        }

    private:
        std::mutex _Lock;
};

//
// This class allows contexts to be kept on an ActiveList and managed
// by the active list
//

export class ActiveContext
{
public:
    ActiveContext() = default;
    explicit ActiveContext(KtlLogStream::AsyncStreamNotificationContext& notification)
        : _Notification(&notification) {}

    static const std::uint32_t _LinkOffset;
    KtlLogStream::AsyncStreamNotificationContext* Notification() const { return _Notification; }

    constexpr std::uint64_t GetRequestId() const { return 0; }

private:
    KListEntry _ListEntry;
    // Only notification waits point back to their enclosing operation.
    KtlLogStream::AsyncStreamNotificationContext* const _Notification = nullptr;
};
