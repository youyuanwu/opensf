// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

#pragma once

#include <array>
#include <bit>
#include <optional>
#include <unordered_map>

template<class Key, class Value>
class KHashTable : public KObject<KHashTable<Key, Value>>
{
public:
    using HashFunctionType = KDelegate<std::uint32_t(Key const&)>;
    using EqualityComparisonFunctionType = KDelegate<std::uint8_t(Key const&, Key const&)>;

    explicit KHashTable(/* [in] */ KAllocator&) {}
    KHashTable(/* [in] */ std::uint32_t size, /* [in] */ HashFunctionType hash, /* [in] */ KAllocator&)
    {
        this->SetConstructorStatus(Initialize(size, std::move(hash)));
    }
    KHashTable(/* [in] */ std::uint32_t size, /* [in] */ HashFunctionType hash, /* [in] */ EqualityComparisonFunctionType equal, /* [in] */ KAllocator&)
    {
        this->SetConstructorStatus(Initialize(size, std::move(hash), std::move(equal)));
    }

    KHashTable(/* [in] */ KHashTable&& other) noexcept
        : _items(std::move(other._items)), _next(std::exchange(other._next, std::nullopt))
    {
        this->SetConstructorStatus(other.Status());
    }

    KHashTable& operator=(/* [in] */ KHashTable&& other) noexcept
    {
        if (this != &other)
        {
            _items = std::move(other._items);
            _next = std::exchange(other._next, std::nullopt);
            this->SetStatus(other.Status());
        }
        return *this;
    }

    ktl::StatusCode Initialize(/* [in] */ std::uint32_t size, /* [in] */ HashFunctionType hash,
                        /* [in] */ EqualityComparisonFunctionType equal = +[](Key const& a, Key const& b) -> std::uint8_t { return a == b; })
    {
        try
        {
            Map items(0, hash, equal);
            items.reserve(size);
            _items = std::move(items);
            Reset();
            return ktl::status::success;
        }
        catch (std::bad_alloc const&) { return ktl::status::insufficient_resources; }
    }

    ktl::StatusCode Get(/* [in] */ Key const& key, /* [out] */ Value& value) const
    {
        auto found = _items.find(key);
        if (found == _items.end()) { return ktl::status::not_found; }
        value = found->second;
        return ktl::status::success;
    }

    ktl::StatusCode GetPtr(/* [in] */ Key const& key, /* [out] */ Value*& value) const
    {
        auto found = _items.find(key);
        if (found == _items.end()) { return ktl::status::not_found; }
        value = std::addressof(found->second);
        return ktl::status::success;
    }

    ktl::StatusCode Put(/* [in] */ Key const& key, /* [in] */ Value const& value, /* [in] */ bool replace = true, /* [out][optional] */ Value* previous = nullptr)
    {
        try
        {
            auto [it, inserted] = _items.try_emplace(key, value);
            if (inserted)
            {
                Reset();
                return ktl::status::success;
            }
            if (previous) { *previous = it->second; }
            if (!replace) { return ktl::status::object_name_collision; }
            it->second = value;
            return ktl::status::object_name_exists;
        }
        catch (std::bad_alloc const&) { return ktl::status::insufficient_resources; }
    }

    ktl::StatusCode Remove(/* [in] */ Key const& key, /* [out][optional] */ Value* value = nullptr)
    {
        auto found = _items.find(key);
        if (found == _items.end()) { return ktl::status::not_found; }
        if (value) { *value = found->second; }
        if (_next && *_next == found) { ++*_next; }
        _items.erase(found);
        return ktl::status::success;
    }

    bool ContainsKey(/* [in] */ Key const& key) const { return _items.contains(key); }
    std::uint32_t Count() const { return static_cast<std::uint32_t>(_items.size()); }
    std::uint32_t Size() const { return static_cast<std::uint32_t>(_items.bucket_count()); }
    std::uint32_t Saturation() const { return Saturation(Size()); }
    std::uint32_t Saturation(std::uint32_t size) const { return size ? static_cast<std::uint32_t>(_items.size() * 100 / size) : 0; }

    ktl::StatusCode Resize(/* [in] */ std::uint32_t size)
    {
        try
        {
            _items.rehash(size);
            Reset();
            return ktl::status::success;
        }
        catch (std::bad_alloc const&) { return ktl::status::insufficient_resources; }
    }

    void Clear() { Reset(); _items.clear(); }
    void Reset() { _next.reset(); }

    ktl::StatusCode NextPtr(/* [out] */ Key const*& key, /* [out] */ Value*& value)
    {
        if (!_next) { _next = _items.begin(); }
        if (*_next == _items.end()) { return ktl::status::no_more_entries; }
        auto current = (*_next)++;
        key = std::addressof(current->first);
        value = std::addressof(current->second);
        return ktl::status::success;
    }

    ktl::StatusCode Next(/* [out] */ Key& key, /* [out] */ Value& value)
    {
        Key const* k;
        Value* v;
        auto status = NextPtr(k, v);
        if (ktl::status::succeeded(status)) { key = *k; value = *v; }
        return status;
    }

private:
    using Map = std::unordered_map<Key, Value, HashFunctionType, EqualityComparisonFunctionType>;
    mutable Map _items;
    std::optional<typename Map::iterator> _next;
};

template<typename K, typename V>
using KSharedHashTable = KSharedType<KHashTable<K,V>>;

//  KNodeHashTable
//
//  Implements a hash table with collision resolution based on overflow chaining.
//
template <class KeyType, class ItemType>
class KNodeHashTable : public KObject<KNodeHashTable<KeyType, ItemType>>
{
public:
    typedef KDelegate<std::uint32_t(const KeyType& Key)> HashFunctionType;

    // KNodeHashTable constructor
    FAILABLE
    KNodeHashTable(
        /* [in] */ std::uint32_t Size,
        /* [in] */ HashFunctionType Func,
        /* [in] */ std::uint32_t KeyOffset,
        /* [in] */ std::uint32_t LinkOffset,
        /* [in] */ KAllocator& Alloc
        )
        :   _Table(nullptr)
    {
        this->SetConstructorStatus(Initialize(Size, Func, KeyOffset, LinkOffset, Alloc));
    }

    // Default constructor
    //
    // This allows the hash table to be embedded in another object and be initialized during later execution once
    // the values for Initialize() are known.
    //
    NOFAIL
    KNodeHashTable()
        :   _Table(nullptr)
    {
        ClearAndZero();
    }

    // Initialize
    //
    // Used to initialize a hash table that used the default simple NOFAIL constructor.
    // This can be called some time after construction.
    //
    ktl::StatusCode
    Initialize(
        /* [in] */ std::uint32_t Size,
        /* [in] */ HashFunctionType Func,
        /* [in] */ std::uint32_t KeyOffset,
        /* [in] */ std::uint32_t LinkOffset,
        /* [in] */ KAllocator&
        )
    {
        ClearAndZero();
        if (!Size) { return ktl::status::invalid_parameter; }
        _Size = Size;
        _HashFunction = Func;
        _KeyOffset = KeyOffset;
        _LinkOffset = LinkOffset;
        _Table.reset(new (std::nothrow) KListEntry[Size]);
        return _Table ? ktl::status::success : ktl::status::insufficient_resources;
    }

    // Destructor
    //
    ~KNodeHashTable()
    {
        Clear();
    }

    //
    // Helper to get the object pointer from the link pointer
    //
    inline ItemType* GetItemPtr(KListEntry* Link) const
    {
        return reinterpret_cast<ItemType*>(reinterpret_cast<std::byte*>(Link) - _LinkOffset);
    }

    //
    // Helper to get the key pointer from the object pointer.
    //
    inline KeyType* GetKeyPtr(ItemType* Item) const
    {
        return reinterpret_cast<KeyType*>(reinterpret_cast<std::byte*>(Item) + _KeyOffset);
    }

    //
    //  Helper to get the link pointer from the object pointer.
    //
    inline KListEntry* GetLinkPtr(ItemType* Item) const
    {
        return reinterpret_cast<KListEntry*>(reinterpret_cast<std::byte*>(Item) + _LinkOffset);
    }

    //
    //  Helper to get/set hash in an ItemType link entry.
    //
    inline std::uint32_t GetHashValue(KListEntry* ForLink) const
    {
        return (std::uint32_t)((std::uint64_t)(ForLink->Blink));
    }

    inline void SetHashValue(KListEntry* ForLink, std::uint32_t HashValue)
    {
        ForLink->Blink = (KListEntry*)((std::uint64_t)HashValue);
    }

    // Get
    //
    // Finds the item based on the key.
    //
    // Parameters:
    //   Key            The key to use to locate the item.
    //                  The KeyType must implement operator==.
    //   Item           Receives the located tem.
    //
    // Return values:
    //    STATUS_SUCCESS        The item was located and returned.
    //    STATUS_NOT_FOUND      The item was not present.
    //
    ktl::StatusCode
    Get(  /* [in] */ KeyType& Key,
         /* [out] */ ItemType*& Item
        ) const
    {
#ifdef KTL_HASH_STATS
        std::uint32_t SearchCount = 0;
#endif
        std::uint32_t Locus = _HashFunction(Key) % _Size;
        for (KListEntry* Link = &_Table[Locus]; Link; Link = (KListEntry*)Link->Flink)
        {
            if (Link->Flink)
            {
                KeyType* NodeKey = GetKeyPtr(GetItemPtr((KListEntry*)Link->Flink));
                if (*NodeKey == Key)
                {
                    Item = GetItemPtr((KListEntry*) Link->Flink);

#ifdef KTL_HASH_STATS
                    if (SearchCount >= _WorstSearch)
                    {
                        _WorstSearch = (SearchCount + 1);
                    }
                    if (SearchCount == 0)
                    {
                        _Search1++;
                    }
                    else if (SearchCount == 1)
                    {
                        _Search2++;
                    }
                    else
                    {
                        _Search3++;
                    }
#endif
                    return ktl::status::success;

                }   // If key match
            }       //

#ifdef KTL_HASH_STATS
            SearchCount++;
#endif
        }
        return ktl::status::not_found;
    }

    // Put
    //
    // Adds or updates the item.
    //
    // Parameters:
    //      Item          The data item to store.
    //      ForceUpdate   If TRUE, always write the item, even if it is an update.
    //                    If FALSE, only create, but don't update.
    //      PreviousValue Retrieves the previously existing value if one exists.
    //                    Typically used in combination with ForceUpdate==FALSE.
    //
    // Return values:
    //      STATUS_SUCCESS - Item was inserted and there was no previous item with
    //          the same key.
    //      STATUS_OBJECT_NAME_COLLISION - Item was not inserted because there was an
    //          existing item with the same key and ForceUpdate was false.
    //      STATUS_OBJECT_NAME_EXISTS - Item replaced a previous item.
    //
    ktl::StatusCode
    Put( /* [in] */ ItemType*  Item,
         /* [in] */ bool ForceUpdate = true,
        /* [out][optional] */ ItemType** PreviousValue = nullptr
        )
    {
        KeyType* PutKey = GetKeyPtr(Item);
        std::uint32_t HashValue = _HashFunction(*PutKey);
        std::uint32_t Locus =  HashValue % _Size;
        KListEntry* Link = &_Table[Locus];

        for ( ; Link->Flink; Link = (KListEntry *)Link->Flink)
        {
            ItemType* ItemPtr = GetItemPtr((KListEntry*)Link->Flink);
            KeyType*  KeyPtr  = GetKeyPtr(GetItemPtr((KListEntry*)Link->Flink));

            if (*KeyPtr == *PutKey)
            {
                if (PreviousValue)
                {
                    *PreviousValue = ItemPtr;
                }

                if (ForceUpdate)
                {
                    KListEntry* NewLink = GetLinkPtr(Item);
                    KListEntry* OldLink = (KListEntry*) Link->Flink;
                    NewLink->Flink = (KListEntry*)OldLink->Flink;
                    SetHashValue(NewLink, HashValue);
                    Link->Flink = NewLink;

                    OldLink->Flink = nullptr; // Make sure the old links are nullified
                    OldLink->Blink = nullptr; // "

                    return ktl::status::object_name_exists;
                }
                else
                {
                    return ktl::status::object_name_collision;
                }
            }
        }

        if (PreviousValue)
        {
            *PreviousValue = nullptr;
        }

        // If here, we didn't find a pre-existing node
        // with the specified key, so we add a new one. Link
        // is pointing at the right place based on the termination
        // condition of the previous loop.
        //
        Link->Flink = GetLinkPtr(Item);
        Link->Flink->Flink = nullptr;
        SetHashValue((KListEntry*)(Link->Flink), HashValue);

        _Count++;

        return ktl::status::success;
    }

    // Remove
    //
    //
    // Return values:
    //      STATUS_SUCCESS
    //      STATUS_NOT_FOUND
    //
    ktl::StatusCode
    Remove(/* [in] */ ItemType* Item)
    {
        KeyType* PutKey = GetKeyPtr(Item);
        std::uint32_t Locus = _HashFunction(*PutKey) % _Size;
        KListEntry* Link = &_Table[Locus];
        KListEntry* OldLink = GetLinkPtr(Item);

        for ( ; Link->Flink; Link = (KListEntry *)Link->Flink)
        {
            if (Link->Flink == OldLink)
            {

                KListEntry* OldSuccessor = (KListEntry*) OldLink->Flink;
                OldLink->Flink = nullptr; // Make sure the old links are nullified
                OldLink->Blink = nullptr; // "
                Link->Flink = OldSuccessor;
                _Count--;
                return ktl::status::success;
            }
        }

        return ktl::status::not_found;
    }


    // Clear
    //
    // Remove all entries from the table.
    //
    void
    Clear()
    {
        KListLink* Entry;

        if (_Table)
        {
            for (std::uint32_t i = 0; i < _Size; i++)
            {
                //
                // Null out the list entries for the items on the list.
                //

                while (_Table[i].Flink != nullptr )
                {
                    Entry = _Table[i].Flink;
                    _Table[i].Flink = Entry->Flink;
                    Entry->Blink = Entry->Flink = nullptr;
                }

                _Table[i].Flink = nullptr;
                _Table[i].Blink = nullptr;
            }
        }

        _Count = 0;
#ifdef KTL_HASH_STATS
        _WorstSearch = 0;
        _Search1 = _Search2 = _Search3 = 0;
#endif
    }

    // ContainsKey
    //
    // Returns a value that indicates whether the specified key is in the hashtable.
    //
    bool ContainsKey(/* [in] */ KeyType & Key) const
    {
        ItemType* Item = nullptr;

        ktl::StatusCode Status = Get(Key, Item);

        return ktl::status::succeeded(Status);
    }

    // Count
    //
    // Returns the total population of the table.
    //
    std::uint32_t
    Count() const
    {
        return _Count;
    }

    // IsEmpty
    //
    // Returns true if the hashtable is empty (Count() == 0), false otherwise.
    //
    bool
    IsEmpty() const
    {
        return _Count == 0;
    }

    // Size
    //
    // Returns the current total hash table size (not population or overflow chain records)
    std::uint32_t
    Size() const
    {
        return _Size;
    }

    // Saturation
    //
    // Returns the saturation of the table in percent.  This should not rise above 60%,
    // or the table is sized too small.
    //
    std::uint32_t
    Saturation() const
    {
		std::uint64_t ReturnValue = std::uint64_t(_Count) * std::uint64_t(100);
		ReturnValue /= (std::uint64_t(_Size));
		return std::uint32_t(ReturnValue);
	}

	std::uint32_t
	Saturation(std::uint32_t WouldBeSize) const
	{
		std::uint64_t ReturnValue = std::uint64_t(_Count) * std::uint64_t(100);
		ReturnValue /= (std::uint64_t(WouldBeSize));
		return std::uint32_t(ReturnValue);
	}

    // GetStatistics
    //
    // Returns search statistics since construction or the last call to Clear().
    //
    // Parameters:
    //      Search1     The number of searches satisfied on the first hit
    //      Search2     The number of searches satisfied on the second hit (first overflow)
    //      Search3     The number of searches satisfied on the 3rd or more hit
    //      Worst       The single worst search in the table
    //
#ifdef KTL_HASH_STATS
    void
    GetStatistics(
        /* [out] */ std::uint32_t& Search1,
        /* [out] */ std::uint32_t& Search2,
        /* [out] */ std::uint32_t& Search3,
        /* [out] */ std::uint32_t& Worst
        ) const
    {
        Search1 = _Search1;
        Search2 = _Search2;
        Search3 = _Search3;
        Worst = _WorstSearch;
    }
#endif

    // Resize
    //
    // Resizes the hash table.
    // Parameters:
    //      NewSize         This typically should be 50% larger than the previous size,
    //                      but still a prime number.
    //
    //
    ktl::StatusCode
    Resize(/* [in] */ std::uint32_t NewSize)
    {
        // Create the new hash bucket table
        if (!NewSize) { return ktl::status::invalid_parameter; }
        std::unique_ptr<KListEntry[]> tmpTable(new (std::nothrow) KListEntry[NewSize]);
        if (tmpTable == nullptr)
        {
            return ktl::status::insufficient_resources;
        }

        // Redistribute all elements to the new hash bucket table
        for (std::uint32_t ix = 0; ix < _Size; ix++)
        {
            KListEntry*    nextElement = (KListEntry*)(_Table[ix].Flink);
            while (nextElement != nullptr)
            {
                KListEntry&     currentElement = *nextElement;
                nextElement = (KListEntry*)(currentElement.Flink);

                std::uint32_t   newLocus = GetHashValue(&currentElement) % NewSize;
                currentElement.Flink = tmpTable[newLocus].Flink;
                tmpTable[newLocus].Flink = &currentElement;
            }

            _Table[ix].Flink = _Table[ix].Blink = nullptr;
        }

        #ifdef KTL_HASH_STATS
           _Search1 = _Search2 = _Search3 = _WorstSearch = 0;
        #endif

        Reset();
        _Table = std::move(tmpTable);
        _Size = NewSize;
        return ktl::status::success;
    }

    // Reset
    //
    // Begins an iteration sequence over the hash table. Note that the elements are unordered
    // by key value due to the nature of hash tables.
    //
    void
    Reset()
    {
        _NodeCursor = nullptr;
        _TableCursor = -1;
    }

    // Next
    //
    // Retrieves the next key/data pair in the table during an enumeration started by Reset().
    //
    ktl::StatusCode
    Next(/* [out] */ ItemType*& Item)
    {
        if (!_NodeCursor)
        {
            while ((std::uint32_t)(++_TableCursor) < _Size)
            {
                _NodeCursor = (KListEntry*) _Table[_TableCursor].Flink;
                if (_NodeCursor)
                {
                    break;
                }
            }
            if (!_NodeCursor)
            {
                return ktl::status::no_more_entries;
            }
        }

        Item = GetItemPtr((KListEntry*) _NodeCursor);
        _NodeCursor = (KListEntry*) _NodeCursor->Flink;

        return ktl::status::success;
    }

private:
    void
    ClearAndZero()
    {
        Clear();
        _Table = nullptr;
        Reset();
        _Size = 0;
        _Count = 0;
        _LinkOffset = 0;
        _KeyOffset = 0;
#ifdef KTL_HASH_STATS
        _WorstSearch = 0;
        _Search1 = _Search2 = _Search3 = 0;
#endif
    }

    std::unique_ptr<KListEntry[]> _Table;
    HashFunctionType _HashFunction;

    std::uint32_t        _Size;
    std::uint32_t        _Count;
    std::uint32_t        _KeyOffset;
    std::uint32_t        _LinkOffset;

    std::int32_t         _TableCursor;
    KListEntry*  _NodeCursor;

    // Statistics
#ifdef KTL_HASH_STATS
    mutable std::uint32_t        _Search1;
	mutable std::uint32_t        _Search2;
	mutable std::uint32_t        _Search3;
	mutable std::uint32_t        _WorstSearch;
#endif
};




// Default hash functions for various item types.
//
inline std::uint32_t
K_DefaultHashFunction(/* [in] */ const std::uint32_t& Key)
{
    return Key;
}

inline std::uint32_t
K_DefaultHashFunction(/* [in] */ const std::uint64_t& Key)
{
    return std::uint32_t(Key ^ (Key >> 32));
}

inline std::uint32_t
K_DefaultHashFunction(/* [in] */ const std::int64_t& Key)
{
    return K_DefaultHashFunction((const std::uint64_t&)Key);
}

inline std::uint32_t
K_DefaultHashFunction(/* [in] */ const opensf::guid& Key)
{
    auto words = std::bit_cast<std::array<std::uint32_t, 4>>(Key);
    return words[0] ^ words[1] ^ words[2] ^ words[3];
}

// Custom hash function can be mapped to this.
// For long keys, usually the whole key is not
// required to make a good hash.
//
inline std::uint32_t
K_DefaultHashFunction(/* [in] */ const KMemRef& Mem)
{
    return KChecksum::Crc32(Mem._Address, Mem._Size, 0);
}

inline std::uint32_t
K_DefaultHashFunction(/* [in] */ const KWString& Str)
{
    KMemRef Mem;
    Mem._Address = static_cast<wchar_t*>(Str);
    Mem._Size = Str.Length();
    return K_DefaultHashFunction(Mem);
}


inline std::uint32_t
K_DefaultHashFunction(/* [in] */ KStringView& StrView)
{
    KMemRef Mem;
    Mem._Address = static_cast<wchar_t*>(StrView);
    Mem._Size = StrView.Length() * 2;
    return K_DefaultHashFunction(Mem);
}

inline std::uint32_t
K_DefaultHashFunction(/* [in] */ const KStringView& StrView)
{
    KMemRef Mem;
    Mem._Address = static_cast<wchar_t*>(StrView);
    Mem._Size = StrView.Length() * 2;
    return K_DefaultHashFunction(Mem);
}

inline std::uint32_t
K_DefaultHashFunction(/* [in] */ KString::SPtr const & StrSPtr)
{
    return K_DefaultHashFunction(*StrSPtr);
}

inline std::uint32_t
K_DefaultHashFunction(/* [in] */ KString::CSPtr const & StrCSPtr)
{
    return K_DefaultHashFunction(*StrCSPtr);
}

inline std::uint32_t
K_DefaultHashFunction(/* [in] */ KUriView& UriView)
{
    KStringView strView = UriView;
    return K_DefaultHashFunction(strView);
}

inline std::uint32_t
K_DefaultHashFunction(/* [in] */ const KUriView& UriView)
{
    KStringView strView = UriView.Get(KUriView::eRaw);
    return K_DefaultHashFunction(strView);
}

inline std::uint32_t
K_DefaultHashFunction(/* [in] */ KUri::SPtr const & UriView)
{
    KStringView strView = *UriView;
    return K_DefaultHashFunction(strView);
}

inline std::uint32_t
K_DefaultHashFunction(/* [in] */ KUri::CSPtr const & UriView)
{
    return K_DefaultHashFunction(*UriView);
}
