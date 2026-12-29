/*++

Copyright (c) 2010  Microsoft Corporation

Module Name:

    knodetable.h

Abstract:

    This file defines an node table class.  This class implements an AVL tree without allocating any memory.  This AVL tree
    implementation does not allow any duplicates.

Author:

    Norbert P. Kusters (norbertk) 29-Oct-2010

Environment:

    Kernel mode and User mode

Notes:

--*/

class KNodeTableBase;

class KTableEntry {

    K_DENY_COPY(KTableEntry);

    public:

        ~KTableEntry(
            );

        NOFAIL
        KTableEntry(
            );

        std::uint8_t
        IsInserted(
            );

    private:

        friend class KNodeTableBase;

        std::uint64_t _ParentOffset;
        std::uint64_t _LeftOffset;
        std::uint64_t _RightOffset;
        std::uint32_t _SubtreeHeight;
        std::uint32_t _Reserved;

};

static_assert(sizeof(KTableEntry) == 4*sizeof(std::uint64_t));

class KNodeTableBase {

    public:

        typedef KDelegate<std::int32_t (const void* FirstRecord, const void* SecondRecord)> BaseCompareFunction;

        ~KNodeTableBase(
            );

        NOFAIL
        KNodeTableBase(
            std::uint32_t LinksOffset,
            BaseCompareFunction Compare,
            void* BaseAddress = NULL,
            std::uint64_t RootOffset = 0,
            std::uint32_t Count = 0
            );

        void
        SetRoot(
            void* BaseAddress,
            std::uint64_t RootOffset,
            std::uint32_t Count
            );

        KTableEntry*
        Lookup(
            const void* SearchRecord
            );

        KTableEntry*
        LookupEqualOrNext(
            const void* SearchRecord
            );

        KTableEntry*
        LookupEqualOrPrevious(
            const void* SearchRecord
            );

        std::uint8_t
        Insert(
            KTableEntry* TableEntry
            );

        void
        Remove(
            KTableEntry* TableEntry
            );

        KTableEntry*
        First(
            );

        KTableEntry*
        Last(
            );

        KTableEntry*
        Next(
            KTableEntry* TableEntry
            );

        KTableEntry*
        Previous(
            KTableEntry* TableEntry
            );

        std::uint32_t
        Count(
            );

        std::uint64_t
        QueryRootOffset(
            );

        std::uint8_t
        VerifyTable(
            );

    private:

        K_DENY_COPY(KNodeTableBase);

        KTableEntry*
        TableEntryFromOffset(
            std::uint64_t Offset
            );

        std::uint64_t
        OffsetFromTableEntry(
            KTableEntry* TableEntry
            );

        std::int32_t
        Compare(
            const void* SearchRecord,
            KTableEntry* TableEntry
            );

        std::int32_t
        Compare(
            KTableEntry* First,
            KTableEntry* Second
            );

        void
        BalanceUp(
            KTableEntry* TableEntry
            );

        void
        SetHeight(
            KTableEntry* TableEntry
            );

        void
        Rebalance(
            KTableEntry* TableEntry
            );

        std::int32_t
        QueryBalance(
            KTableEntry* TableEntry
            );

        void
        RotateRight(
            KTableEntry* TableEntry
            );

        void
        RotateLeft(
            KTableEntry* TableEntry
            );

        void* _BaseAddress;
        KTableEntry* _Root;
        std::uint32_t _Count;
        std::uint32_t _LinksOffset;
        BaseCompareFunction _Compare;

};

template <class T, class KT = T>
class KNodeTable {

    K_DENY_COPY(KNodeTable);

    public:

        typedef KDelegate<std::int32_t (KT& First, KT& Second)> CompareFunction;

        NOFAIL
        KNodeTable(
            std::uint32_t LinksOffset,
            CompareFunction Compare,
            void* BaseAddress = NULL,
            std::uint64_t RootOffset = 0,
            std::uint32_t Count = 0
            ) :
            _CompareProxy(Compare),
            _Compare(&_CompareProxy, &BaseCompareProxy::Compare),
            _BaseTable(LinksOffset, _Compare, BaseAddress, RootOffset, Count)
        {
            _KeyOffset = (std::uint32_t) (((std::uintptr_t) static_cast<KT*>(reinterpret_cast<T*>(1))) - 1);
            _LinksOffset = LinksOffset;
        }

        void
        SetRoot(
            void* BaseAddress,
            std::uint64_t RootOffset,
            std::uint32_t Count
            )
        {
            _BaseTable.SetRoot(BaseAddress, RootOffset, Count);
        }

        T*
        Lookup(
            KT& SearchKey
            )
        {
            return RecordFromTableEntry(_BaseTable.Lookup((void*) &SearchKey));
        }

        T*
        LookupEqualOrNext(
            KT& SearchKey
            )
        {
            return RecordFromTableEntry(_BaseTable.LookupEqualOrNext((void*) &SearchKey));
        }

        T*
        LookupEqualOrPrevious(
            KT& SearchKey
            )
        {
            return RecordFromTableEntry(_BaseTable.LookupEqualOrPrevious((void*) &SearchKey));
        }

        std::uint8_t
        Insert(
            T& Record
            )
        {
            return _BaseTable.Insert(TableEntryFromRecord(Record));
        }

        void
        Remove(
            T& Record
            )
        {
            _BaseTable.Remove(TableEntryFromRecord(Record));
        }

        T*
        First(
            )
        {
            return RecordFromTableEntry(_BaseTable.First());
        }

        T*
        Last(
            )
        {
            return RecordFromTableEntry(_BaseTable.Last());
        }

        T*
        Next(
            T& Record
            )
        {
            return RecordFromTableEntry(_BaseTable.Next(TableEntryFromRecord(Record)));
        }

        T*
        Previous(
            T& Record
            )
        {
            return RecordFromTableEntry(_BaseTable.Previous(TableEntryFromRecord(Record)));
        }

        std::uint32_t
        Count(
            )
        {
            return _BaseTable.Count();
        }

        std::uint64_t
        QueryRootOffset(
            )
        {
            return _BaseTable.QueryRootOffset();
        }

        std::uint8_t
        VerifyTable(
            )
        {
            return _BaseTable.VerifyTable();
        }

    private:

        class BaseCompareProxy {

            public:

                BaseCompareProxy(
                    CompareFunction Compare
                    )
                {
                    _Compare = Compare;
                }

                std::int32_t
                Compare(
                    const void* First,
                    const void* Second
                    )
                {
                    return _Compare(*((KT*) First), *((KT*) Second));
                }

            private:

               CompareFunction _Compare;

        };

        KTableEntry*
        TableEntryFromRecord(
            const T& Record
            )
        {
            return (KTableEntry*) (((std::uint8_t*) &Record) + _KeyOffset + _LinksOffset);
        }

        T*
        RecordFromTableEntry(
            const KTableEntry* TableEntry
            )
        {
            if (!TableEntry) {
                return NULL;
            }
            return (T*) ((std::uint8_t*) TableEntry - _LinksOffset - _KeyOffset);
        }

        std::uint32_t _KeyOffset;
        std::uint32_t _LinksOffset;
        BaseCompareProxy _CompareProxy;
        KNodeTableBase::BaseCompareFunction _Compare;
        KNodeTableBase _BaseTable;

};
