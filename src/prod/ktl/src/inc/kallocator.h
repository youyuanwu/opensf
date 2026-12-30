/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    kallocator.h

    Description:
        Interfaces and routines related to memory allocation.

    History:
      PengLi            30-September-2010         Initial version.

--*/

#pragma once

#include <atomic>
#include <cstring>
#include <new>
#include <ktlcommon.h>

//
// An abstract memory allocator interface.
//
class KAllocatorSupport;
class KtlSystem;

class KAllocator
{
public:
    virtual void* Alloc(/* [in] */ size_t Size) = 0;
    virtual void* AllocWithTag(/* [in] */ size_t Size, /* [in] */ std::uint32_t Tag) = 0;
    virtual void Free(/* [in] */ void* Mem) = 0;
    virtual KtlSystem& GetKtlSystem() = 0;
    virtual std::uint64_t GetAllocsRemaining() = 0;
	
		#if DBG
			virtual std::uint64_t GetTotalAllocations() = 0;	// Test support only: Returns the total bytes allocated by a KAllocator
		#endif

protected:
    friend class KAllocatorSupport;
};

//
// Custom allocation support. The allocator information is embedded in the memory
// so that the memory can be released using the correct allocator.
//
class KAllocatorSupport
{
public:
    static void* Allocate(/* [in][optional] */ KAllocator* Allocator, /* [in] */ size_t Size, /* [in] */ std::uint32_t Tag);
    static void Free(/* [in] */ void* Mem);
    static size_t GetAllocatedSize(/* [in] */ void* Mem);
    static void* GetAllocationCaller(/* [in] */ void* Mem);
    static KAllocator& GetAllocator( /* [in] */ void const * ApplicationObject);
    static std::uint32_t GetAllocationTag(/* [in] */ void const * ApplicationObject);

private:
    friend void* operator new(/* [in] */ size_t Size, /* [in] */ std::uint32_t Tag, /* [in] */ KAllocator& Allocator);
    friend void* operator new[](/* [in] */ size_t Size, /* [in] */ std::uint32_t Tag, /* [in] */ KAllocator& Allocator);

    friend void operator delete(/* [in] */ void*, /* [in] */ std::uint32_t Tag, /* [in] */ KAllocator& Allocator);
    template<typename T> friend void _deleteArray(T* HeapArrayObj);
    template<typename T> friend T* _newArray(/* [in] */ std::uint32_t Tag, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Dim0Limit);

	// BUG: This method s/b be forced inline for perf reasons in retail build BUT there is a bug in the VS c++ where
	//      bogus indexing code is gen'ed when maintaining the gs_AllocCounts[] values - until then it is in kallocator.cpp
	//
	static void* Allocate(
        /* [in] */ KAllocator& Allocator,
        /* [in] */ size_t Size,
        /* [in] */ std::uint32_t Tag,
        /* [in] */ void* Caller,
        /* [in] */ std::uint32_t NumberOfElements = 0);

    static void AssertValidLength(/* [in] */ void* Obj, /* [in] */ size_t Size);
    static std::uint32_t GetArrayElementCount(/* [in] */ void* Obj);

    struct Preamble
    {
        KAllocator*     Allocator;
        void*           AllocationCaller;
        size_t          AllocatedSize;

        std::uint32_t           Tag;
        std::uint32_t           ArrayElementCount;  // 0 == not treated as an array
    };
    static_assert((sizeof(Preamble) % (sizeof(void*) * 2)) == 0, "Preamble size not correct");

public:
    static std::uint32_t const          MaxAllocationBlockOverhead = sizeof(Preamble) + (2 * sizeof(void*));
    static std::uint32_t const          AllocationBlockOverhead = sizeof(Preamble);

    static std::atomic<bool> gs_AllocCountsDisabled;
    static const std::uint32_t          gs_AllocCountsSize = 64;
    alignas(16) static std::atomic<std::int32_t> gs_AllocCounts[gs_AllocCountsSize];

    static __inline std::int64_t AllocsRemaining(void)
    {
        std::int64_t    result = 0;

        for (auto const& count : gs_AllocCounts)
        {
            result += count.load();
        }
        return result;
    }
};

#define gs_AllocsRemaining AllocsRemaining()             // for backcompat


inline void*
KAllocatorSupport::Allocate(
    /* [in][optional] */ KAllocator*    Allocator,
    /* [in] */ size_t             Size,
    /* [in] */ std::uint32_t              Tag
)
{
    KInvariant(Allocator != nullptr);
    return Allocate(*Allocator, Size, Tag, __builtin_return_address(0));
}

inline void
KAllocatorSupport::Free(/* [in] */ void* Mem)
{
    auto preamble = static_cast<Preamble*>(Mem) - 1;

    if (!gs_AllocCountsDisabled)
    {
        auto& count = gs_AllocCounts[(reinterpret_cast<std::uintptr_t>(preamble) >> 4) & (gs_AllocCountsSize - 1)];
        KAssert(count.load() > 0);
        --count;
    }

    KInvariant(preamble->Allocator != nullptr);
    preamble->Allocator->Free(preamble);
}


// KTL specific global new operator - _new/_newArray() should be used by all application code
inline void* operator new(/* [in] */ size_t Size, /* [in] */ std::uint32_t Tag, /* [in] */ KAllocator& Allocator)
{
    return KAllocatorSupport::Allocate(Allocator, Size, Tag, __builtin_return_address(0));
}

inline void* operator new[](/* [in] */ size_t Size, /* [in] */ std::uint32_t Tag, /* [in] */ KAllocator& Allocator)
{
    return KAllocatorSupport::Allocate(Allocator, Size, Tag, __builtin_return_address(0));
}

// Simple operator placement delete for matching operator placement new
void operator delete(/* [in] */ void *, /* [in] */ std::uint32_t, /* [in] */ KAllocator&);


//* Allocate simple block or simple contained array
//
//  Usage: _new(Tag, Allocator) Type();
//         _new(Tag, Allocator) Type()[x];      -- only valid if Type does not have a dtor
//
//  Note:   Objects/blocks allocated via _new MUST be deallocated via _delete(). If the
//          type of object being allocated has a default ctor (implied or explicit), it
//          will be called via _new;
//
#define _new(Tag, Allocator) new((Tag), (Allocator))

//* Deallocate block allocated via _new
//
//  Usage: _delete(allocatedObj*);
//
//  Note:   Dtor will be called (if implemented or implied) - just like the
//          delete keyword.
//
template<typename T>
void
_delete(T* HeapObj)
{
    if (HeapObj != nullptr)
    {
        // Dtor in place - will invoke virtual dtor chain correctly
        HeapObj->~T();
        KAllocatorSupport::Free(HeapObj);
    }
}

void __inline
_delete(void* HeapObj)
{
    if (HeapObj != nullptr)
    {
        KAllocatorSupport::Free(HeapObj);
    }
}


//* Replacement implementation for new[](Tag, Allocator) type()[x] keyword
//

// Allocate a one, two, or three dim array of objects
//
//  Usage: _newArray<type>(Tag, Allocator, dim0Size[, dim1Size [, dim2Size]]);
//
//  Note:   Default Ctor will be called (if implemented or implied) for each element.
//          Arrays allocated with _newArray MUST be deallocated via _deleteArray only.
//
template<typename T>
T*
_newArray(/* [in] */ std::uint32_t Tag, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Dim0Limit)
{
    std::uint32_t bytes;
    if (__builtin_mul_overflow(sizeof(T), Dim0Limit, &bytes))
    {
        KInvariant(false);
        return nullptr;
    }
    auto result = static_cast<T*>(KAllocatorSupport::Allocate(Allocator, bytes, Tag, __builtin_return_address(0), Dim0Limit));
    if (!result)
    {
        return nullptr;
    }

    T*      resultLimit = result + Dim0Limit;

    for (T* nextElement = result; nextElement < resultLimit; nextElement++)
    {
        // Construct array element in place
        new(nextElement) T;
    }

    return result;
}

template<typename T>
T*
_newArray(/* [in] */ std::uint32_t Tag, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Dim0Limit, /* [in] */ std::uint32_t Dim1Limit)
{
    std::uint32_t count;
    if (__builtin_mul_overflow(Dim0Limit, Dim1Limit, &count))
    {
        KInvariant(false);
        return nullptr;
    }
    return _newArray<T>(Tag, Allocator, count);
}

template<typename T>
T*
_newArray(/* [in] */ std::uint32_t Tag, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Dim0Limit, /* [in] */ std::uint32_t Dim1Limit, /* [in] */ std::uint32_t Dim2Limit)
{
    std::uint32_t count;
    if (__builtin_mul_overflow(Dim0Limit, Dim1Limit, &count))
    {
        KInvariant(false);
        return nullptr;
    }
    return _newArray<T>(Tag, Allocator, count, Dim2Limit);
}

//* Deallocate an array of objects allocated via _newArray()
//
//  Usage: _deleteArray(array*);
//
//  Note:   Dtor will be called (if implemented or implied) for each element - just like delete[].
//
template<typename T>
void
_deleteArray(T* HeapArrayObj)
{
    if (HeapArrayObj != nullptr)
    {
        std::uint32_t   numberOfElements = KAllocatorSupport::GetArrayElementCount(HeapArrayObj);
        KAllocatorSupport::AssertValidLength(HeapArrayObj, sizeof(T) * numberOfElements);

        T*  endOfArray = HeapArrayObj + numberOfElements;
        for (T* nextPtr = HeapArrayObj; nextPtr < endOfArray; nextPtr++)
        {
            // Dtor in place - will invoke virtual dtor chain correctly
            nextPtr->~T();
        }

        KAllocatorSupport::Free(HeapArrayObj);
    }
}


// Special POD type-specific optimizations for single dim _new/_deleteArray
template<> __inline
std::uint8_t*
_newArray<std::uint8_t>(/* [in] */ std::uint32_t Tag, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Dim0Limit)
{
    std::uint8_t* ret = _new(Tag, Allocator) std::uint8_t[Dim0Limit];
    if (ret != nullptr)
    {
        std::memset(static_cast<void*>(ret), 0, Dim0Limit * sizeof(std::uint8_t));
    }
    return ret;
}

template<> __inline
std::uint32_t*
_newArray<std::uint32_t>(/* [in] */ std::uint32_t Tag, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Dim0Limit)
{
    std::uint32_t* ret =  _new(Tag, Allocator) std::uint32_t[Dim0Limit];
    if (ret != nullptr)
    {
        std::memset(static_cast<void*>(ret), 0, Dim0Limit * sizeof(std::uint32_t));
    }
    return ret;
}

template<> __inline
std::uint64_t*
_newArray<std::uint64_t>(/* [in] */ std::uint32_t Tag, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Dim0Limit)
{
    std::uint64_t* ret = _new(Tag, Allocator) std::uint64_t[Dim0Limit];
    if (ret != nullptr)
    {
        std::memset(static_cast<void*>(ret), 0, Dim0Limit * sizeof(std::uint64_t));
    }
    return ret;
}

template<> __inline
wchar_t*
_newArray<wchar_t>(/* [in] */ std::uint32_t Tag, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Dim0Limit)
{
    wchar_t* ret = _new(Tag, Allocator) wchar_t[Dim0Limit];
    if (ret != nullptr)
    {
        std::memset(static_cast<void*>(ret), 0, Dim0Limit * sizeof(wchar_t));
    }
    return ret;
}

template<> __inline
void
_deleteArray<std::uint8_t>(std::uint8_t* CharArray)
{
    _delete(CharArray);
}

template<> __inline
void
_deleteArray<std::uint32_t>(std::uint32_t* Array)
{
    _delete(Array);
}

template<> __inline
void
_deleteArray<std::uint64_t>(std::uint64_t* Array)
{
    _delete(Array);
}

template<> __inline
void
_deleteArray<wchar_t>(wchar_t* CharArray)
{
    _delete(CharArray);
}
