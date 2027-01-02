/*++

Copyright (c) 2010  Microsoft Corporation

Module Name:

    opensf.ktl.collections:table

Abstract:

    This file defines an node table class.  This class implements an AVL tree without allocating any memory.  This AVL tree
    implementation does not allow any duplicates.

Author:

    Norbert P. Kusters (norbertk) 29-Oct-2010

Environment:

    Kernel mode and User mode

Notes:

--*/

export module opensf.ktl.collections:table;
import std;
import :delegate;

export class KNodeTableBase;

export class KTableEntry {

    KTableEntry(KTableEntry const&) = delete;
    KTableEntry& operator=(KTableEntry const&) = delete;

    public:

        ~KTableEntry(
            );

        KTableEntry(
            );

        bool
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

export class KNodeTableBase {

    public:

        typedef KDelegate<std::int32_t (/* [in] */ const void* FirstRecord, /* [in] */ const void* SecondRecord)> BaseCompareFunction;

        ~KNodeTableBase(
            );

        KNodeTableBase(
            /* [in] */ std::uint32_t LinksOffset,
            /* [in] */ BaseCompareFunction Compare,
            /* [in][optional] */ void* BaseAddress = nullptr,
            /* [in][optional] */ std::uint64_t RootOffset = 0,
            /* [in][optional] */ std::uint32_t Count = 0
            );

        void
        SetRoot(
            /* [in] */ void* BaseAddress,
            /* [in] */ std::uint64_t RootOffset,
            /* [in] */ std::uint32_t Count
            );

        KTableEntry*
        Lookup(
            /* [in] */ const void* SearchRecord
            );

        KTableEntry*
        LookupEqualOrNext(
            /* [in] */ const void* SearchRecord
            );

        KTableEntry*
        LookupEqualOrPrevious(
            /* [in] */ const void* SearchRecord
            );

        bool
        Insert(
            /* [in][out] */ KTableEntry* TableEntry
            );

        void
        Remove(
            /* [in][out] */ KTableEntry* TableEntry
            );

        KTableEntry*
        First(
            );

        KTableEntry*
        Last(
            );

        KTableEntry*
        Next(
            /* [in] */ KTableEntry* TableEntry
            );

        KTableEntry*
        Previous(
            /* [in] */ KTableEntry* TableEntry
            );

        std::uint32_t
        Count(
            );

        std::uint64_t
        QueryRootOffset(
            );

        bool
        VerifyTable(
            );

    private:

        KNodeTableBase(KNodeTableBase const&) = delete;
        KNodeTableBase& operator=(KNodeTableBase const&) = delete;

        KTableEntry*
        TableEntryFromOffset(
            /* [in] */ std::uint64_t Offset
            );

        std::uint64_t
        OffsetFromTableEntry(
            /* [in] */ KTableEntry* TableEntry
            );

        std::int32_t
        Compare(
            /* [in] */ const void* SearchRecord,
            /* [in] */ KTableEntry* TableEntry
            );

        std::int32_t
        Compare(
            /* [in] */ KTableEntry* First,
            /* [in] */ KTableEntry* Second
            );

        void
        BalanceUp(
            /* [in][out][optional] */ KTableEntry* TableEntry
            );

        void
        SetHeight(
            /* [in][out] */ KTableEntry* TableEntry
            );

        void
        Rebalance(
            /* [in][out] */ KTableEntry* TableEntry
            );

        std::int32_t
        QueryBalance(
            /* [in][optional] */ KTableEntry* TableEntry
            );

        void
        RotateRight(
            /* [in][out] */ KTableEntry* TableEntry
            );

        void
        RotateLeft(
            /* [in][out] */ KTableEntry* TableEntry
            );

        void* _BaseAddress;
        KTableEntry* _Root;
        std::uint32_t _Count;
        std::uint32_t _LinksOffset;
        BaseCompareFunction _Compare;

};

export template <class T, class KT = T>
class KNodeTable {

    KNodeTable(KNodeTable const&) = delete;
    KNodeTable& operator=(KNodeTable const&) = delete;

    public:

        typedef KDelegate<std::int32_t (/* [in] */ KT& First, /* [in] */ KT& Second)> CompareFunction;

        KNodeTable(
            /* [in] */ std::uint32_t LinksOffset,
            /* [in] */ CompareFunction Compare,
            /* [in][optional] */ void* BaseAddress = nullptr,
            /* [in][optional] */ std::uint64_t RootOffset = 0,
            /* [in][optional] */ std::uint32_t Count = 0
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
            /* [in] */ void* BaseAddress,
            /* [in] */ std::uint64_t RootOffset,
            /* [in] */ std::uint32_t Count
            )
        {
            _BaseTable.SetRoot(BaseAddress, RootOffset, Count);
        }

        T*
        Lookup(
            /* [in] */ KT& SearchKey
            )
        {
            return RecordFromTableEntry(_BaseTable.Lookup((void*) &SearchKey));
        }

        T*
        LookupEqualOrNext(
            /* [in] */ KT& SearchKey
            )
        {
            return RecordFromTableEntry(_BaseTable.LookupEqualOrNext((void*) &SearchKey));
        }

        T*
        LookupEqualOrPrevious(
            /* [in] */ KT& SearchKey
            )
        {
            return RecordFromTableEntry(_BaseTable.LookupEqualOrPrevious((void*) &SearchKey));
        }

        bool
        Insert(
            /* [in][out] */ T& Record
            )
        {
            return _BaseTable.Insert(TableEntryFromRecord(Record));
        }

        void
        Remove(
            /* [in][out] */ T& Record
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
            /* [in] */ T& Record
            )
        {
            return RecordFromTableEntry(_BaseTable.Next(TableEntryFromRecord(Record)));
        }

        T*
        Previous(
            /* [in] */ T& Record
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

        bool
        VerifyTable(
            )
        {
            return _BaseTable.VerifyTable();
        }

    private:

        class BaseCompareProxy {

            public:

                BaseCompareProxy(
                    /* [in] */ CompareFunction Compare
                    )
                {
                    _Compare = Compare;
                }

                std::int32_t
                Compare(
                    /* [in] */ const void* First,
                    /* [in] */ const void* Second
                    )
                {
                    return _Compare(*((KT*) First), *((KT*) Second));
                }

            private:

               CompareFunction _Compare;

        };

        KTableEntry*
        TableEntryFromRecord(
            /* [in] */ const T& Record
            )
        {
            return (KTableEntry*) (((std::byte*) &Record) + _KeyOffset + _LinksOffset);
        }

        T*
        RecordFromTableEntry(
            /* [in] */ const KTableEntry* TableEntry
            )
        {
            if (!TableEntry) {
                return nullptr;
            }
            return (T*) ((std::byte*) TableEntry - _LinksOffset - _KeyOffset);
        }

        std::uint32_t _KeyOffset;
        std::uint32_t _LinksOffset;
        BaseCompareProxy _CompareProxy;
        KNodeTableBase::BaseCompareFunction _Compare;
        KNodeTableBase _BaseTable;

};
