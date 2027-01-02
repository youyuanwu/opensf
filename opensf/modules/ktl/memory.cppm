/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    opensf.ktl.memory

    Description:
        Allocators, object tags and unique, shared and weak ownership.

    History:
      PengLi            30-September-2010         Initial version.

--*/

module;

#include <cstdint>

export module opensf.ktl.memory;
import std;
export import opensf.ktl.diagnostics;
export import opensf.ktl.status;
export import opensf.ktl.types;
#if DBG
import opensf.ktl.links;
#endif

// The full runtime defines KtlSystem outside this module.
export extern "C++" { class KtlSystem; }

export {

inline void KMemCpySafe(void* destination, std::size_t capacity, void const* source, std::size_t size)
{
    if (size == 0) { return; }
#if DBG
    auto const dest = reinterpret_cast<std::uintptr_t>(destination);
    auto const src = reinterpret_cast<std::uintptr_t>(source);
    // Compare the distance rather than forming end addresses that can wrap.
    if (size > capacity || (dest > src ? dest - src : src - dest) < size)
    {
        __builtin_debugtrap();
        return;
    }
#else
    static_cast<void>(capacity);
#endif
    std::memcpy(destination, source, size);
}

//
// An abstract memory allocator interface.
//
class KAllocatorSupport;

class KAllocator
{
public:
    virtual void* Alloc(/* [in] */ std::size_t Size) = 0;
    virtual void* AllocWithTag(/* [in] */ std::size_t Size, /* [in] */ std::uint32_t Tag) = 0;
    virtual void Free(/* [in] */ void* Mem) = 0;
    virtual KtlSystem& GetKtlSystem() = 0;
    virtual std::uint64_t GetAllocsRemaining() = 0;

#if DBG
    virtual std::uint64_t GetTotalAllocations() = 0;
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
    static void* Allocate(/* [in][optional] */ KAllocator* Allocator, /* [in] */ std::size_t Size, /* [in] */ std::uint32_t Tag);
    static void Free(/* [in] */ void* Mem);
    static std::size_t GetAllocatedSize(/* [in] */ void* Mem);
    static void* GetAllocationCaller(/* [in] */ void* Mem);
    static KAllocator& GetAllocator( /* [in] */ void const * ApplicationObject);
    static std::uint32_t GetAllocationTag(/* [in] */ void const * ApplicationObject);

private:
    friend void* operator new(/* [in] */ std::size_t Size, /* [in] */ std::uint32_t Tag, /* [in] */ KAllocator& Allocator);
    friend void* operator new[](/* [in] */ std::size_t Size, /* [in] */ std::uint32_t Tag, /* [in] */ KAllocator& Allocator);

    friend void operator delete(/* [in] */ void*, /* [in] */ std::uint32_t Tag, /* [in] */ KAllocator& Allocator);
    template<typename T> friend void _deleteArray(T* HeapArrayObj);
    template<typename T> friend T* _newArray(/* [in] */ std::uint32_t Tag, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Dim0Limit);

	// BUG: This method s/b be forced inline for perf reasons in retail build BUT there is a bug in the VS c++ where
	//      bogus indexing code is gen'ed when maintaining the gs_AllocCounts[] values - until then it is in kallocator.cpp
	//
	static void* Allocate(
        /* [in] */ KAllocator& Allocator,
        /* [in] */ std::size_t Size,
        /* [in] */ std::uint32_t Tag,
        /* [in] */ void* Caller,
        /* [in] */ std::uint32_t NumberOfElements = 0);

    static void AssertValidLength(/* [in] */ void* Obj, /* [in] */ std::size_t Size);
    static std::uint32_t GetArrayElementCount(/* [in] */ void* Obj);

    struct Preamble
    {
        KAllocator*     Allocator;
        void*           AllocationCaller;
        std::size_t          AllocatedSize;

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

    static inline std::int64_t AllocsRemaining(void)
    {
        std::int64_t    result = 0;

        for (auto const& count : gs_AllocCounts)
        {
            result += count.load();
        }
        return result;
    }
};
}

inline void*
KAllocatorSupport::Allocate(
    /* [in][optional] */ KAllocator*    Allocator,
    /* [in] */ std::size_t             Size,
    /* [in] */ std::uint32_t              Tag
)
{
    ktl::Invariant(Allocator != nullptr, "Allocator != nullptr");
    return Allocate(*Allocator, Size, Tag, __builtin_return_address(0));
}

inline void
KAllocatorSupport::Free(/* [in] */ void* Mem)
{
    auto preamble = static_cast<Preamble*>(Mem) - 1;

    if (!gs_AllocCountsDisabled)
    {
        auto& count = gs_AllocCounts[(reinterpret_cast<std::uintptr_t>(preamble) >> 4) & (gs_AllocCountsSize - 1)];
        ktl::DebugAssert([&] { return count.load() > 0; });
        --count;
    }

    ktl::Invariant(preamble->Allocator != nullptr, "preamble->Allocator != nullptr");
    preamble->Allocator->Free(preamble);
}


export {
// Tagged placement new stores the allocator preamble consumed by _delete.
inline void* operator new(/* [in] */ std::size_t Size, /* [in] */ std::uint32_t Tag, /* [in] */ KAllocator& Allocator)
{
    return KAllocatorSupport::Allocate(Allocator, Size, Tag, __builtin_return_address(0));
}

inline void* operator new[](/* [in] */ std::size_t Size, /* [in] */ std::uint32_t Tag, /* [in] */ KAllocator& Allocator)
{
    return KAllocatorSupport::Allocate(Allocator, Size, Tag, __builtin_return_address(0));
}

// Simple operator placement delete for matching operator placement new
void operator delete(/* [in] */ void *, /* [in] */ std::uint32_t, /* [in] */ KAllocator&);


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

void inline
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
    if (Dim0Limit > UINT32_MAX / sizeof(T))
    {
        ktl::Invariant(false, "false");
        return nullptr;
    }
    auto bytes = static_cast<std::uint32_t>(sizeof(T) * Dim0Limit);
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
    if (Dim1Limit && Dim0Limit > UINT32_MAX / Dim1Limit)
    {
        ktl::Invariant(false, "false");
        return nullptr;
    }
    return _newArray<T>(Tag, Allocator, Dim0Limit * Dim1Limit);
}

template<typename T>
T*
_newArray(/* [in] */ std::uint32_t Tag, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Dim0Limit, /* [in] */ std::uint32_t Dim1Limit, /* [in] */ std::uint32_t Dim2Limit)
{
    if (Dim1Limit && Dim0Limit > UINT32_MAX / Dim1Limit)
    {
        ktl::Invariant(false, "false");
        return nullptr;
    }
    return _newArray<T>(Tag, Allocator, Dim0Limit * Dim1Limit, Dim2Limit);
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


}

// Special POD type-specific optimizations for single dim _new/_deleteArray
template<> inline
std::byte*
_newArray<std::byte>(/* [in] */ std::uint32_t Tag, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Dim0Limit)
{
    std::byte* ret = new(Tag, Allocator) std::byte[Dim0Limit];
    if (ret != nullptr)
    {
        std::memset(static_cast<void*>(ret), 0, Dim0Limit * sizeof(std::byte));
    }
    return ret;
}

template<> inline
std::uint32_t*
_newArray<std::uint32_t>(/* [in] */ std::uint32_t Tag, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Dim0Limit)
{
    std::uint32_t* ret = new(Tag, Allocator) std::uint32_t[Dim0Limit];
    if (ret != nullptr)
    {
        std::memset(static_cast<void*>(ret), 0, Dim0Limit * sizeof(std::uint32_t));
    }
    return ret;
}

template<> inline
std::uint64_t*
_newArray<std::uint64_t>(/* [in] */ std::uint32_t Tag, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Dim0Limit)
{
    std::uint64_t* ret = new(Tag, Allocator) std::uint64_t[Dim0Limit];
    if (ret != nullptr)
    {
        std::memset(static_cast<void*>(ret), 0, Dim0Limit * sizeof(std::uint64_t));
    }
    return ret;
}

template<> inline
wchar_t*
_newArray<wchar_t>(/* [in] */ std::uint32_t Tag, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t Dim0Limit)
{
    wchar_t* ret = new(Tag, Allocator) wchar_t[Dim0Limit];
    if (ret != nullptr)
    {
        std::memset(static_cast<void*>(ret), 0, Dim0Limit * sizeof(wchar_t));
    }
    return ret;
}

template<> inline
void
_deleteArray<std::byte>(std::byte* CharArray)
{
    _delete(CharArray);
}

template<> inline
void
_deleteArray<std::uint32_t>(std::uint32_t* Array)
{
    _delete(Array);
}

template<> inline
void
_deleteArray<std::uint64_t>(std::uint64_t* Array)
{
    _delete(Array);
}

template<> inline
void
_deleteArray<wchar_t>(wchar_t* CharArray)
{
    _delete(CharArray);
}

export {
inline constexpr std::uint32_t KTL_TAG_ARRAY               = 'yarA';   // 'Aray' Default TAG for KArray allocations
inline constexpr std::uint32_t KTL_TAG_BASE                = 'saBK';   // 'KBas' Default TAG for all allocations.
inline constexpr std::uint32_t KTL_TAG_KOBJECT             = 'jbOK';   // 'KObj' Default TAG for KObject<> allocations.
inline constexpr std::uint32_t KTL_TAG_KSHARED             = 'ahSK';   // 'KSha' Default TAG for KShared<> allocations.
inline constexpr std::uint32_t KTL_TAG_BUFFER              = 'fuBK';   // 'KBuf' Default TAG for KBuffer() allocations.
inline constexpr std::uint32_t KTL_TAG_IO_BUFFER           = 'bOIK';   // 'KIOb' Default TAG for KIoBuffer() allocations.
inline constexpr std::uint32_t KTL_TAG_THREAD_POOL         = 'opTK';   // 'KTpo' Default TAG for KThreadPool() allocations.
inline constexpr std::uint32_t KTL_TAG_WSTRING             = 'tsWK';   // 'KWst' Default TAG for KWString() allocations.
inline constexpr std::uint32_t KTL_TAG_FILE                = 'liFK';   // 'KFil' Default TAG for KFile() allocations.
inline constexpr std::uint32_t KTL_TAG_AVL_TREE            = 'lvAK';   // 'KAvl' Default TAG for KAvlTree<> allocations.
inline constexpr std::uint32_t KTL_TAG_TIMER               = 'rmTK';   // 'KTmr' Default TAG for KTimer allocations.
inline constexpr std::uint32_t KTL_TAG_NAMESPACE           = 'maNK';   // 'KNam' Default TAG for KNamespace() allocations.
inline constexpr std::uint32_t KTL_TAG_BITMAP              = 'tiBK';   // 'KBit' Default TAG for KBitmap() allocations.
inline constexpr std::uint32_t KTL_TAG_LOGGER              = 'goLK';   // 'KLog' Default TAG for RvdLogger allocations.
inline constexpr std::uint32_t KTL_TAG_WEAKREF             = 'erWK';   // 'KWre' Default TAG for KWeakRef<> allocations.
inline constexpr std::uint32_t KTL_TAG_TEST                = 'tseT';   // 'Test' Default TAG for Test related allocations.
inline constexpr std::uint32_t KTL_TAG_RANGE_LOCK          = 'olRK';   // 'KRlo' Default TAG for KRangeLock<> allocations.
inline constexpr std::uint32_t KTL_TAG_NET                 = 'teNK';   // 'KNet' Default TAG for KNet* family of objects.
inline constexpr std::uint32_t KTL_TAG_NET_BLOCK           = 'BteN';   // 'NetB' Default TAG for KMemoryChannel block allocations.
inline constexpr std::uint32_t KTL_TAG_SERIAL              = 'reSK';   // 'KSer' Default TAG for KSerial block allocations.
inline constexpr std::uint32_t KTL_TAG_VARIANT             = 'raVK';   // 'KVar' Default TAG for KVariant block allocations.
inline constexpr std::uint32_t KTL_TAG_DGRAMMETA           = 'mgDK';   // 'KDgm' Default TAG for KDatagramMetadata
inline constexpr std::uint32_t KTL_TAG_CMDLINE             = 'lmCK';   // 'KCml' Default TAG for KCmdLineParser block allocations.
inline constexpr std::uint32_t KTL_TAG_UTILITY             = 'litU';   // 'Util' Default TAG for Utility related allocations.
inline constexpr std::uint32_t KTL_TAG_READ_CACHE          = 'acRK';   // 'KRca' Default TAG for KReadCache<> allocations.
inline constexpr std::uint32_t KTL_TAG_CACHED_BLOCK_FILE   = 'fbCK';   // 'KCbf' Default TAG for KCachedBlockFile() allocations.
inline constexpr std::uint32_t KTL_TAG_NAMESVC             = 'vsNK';   // 'KNsv' Default TAG for KNameSvc (Winfab)
inline constexpr std::uint32_t KTL_TAG_WINFAB              = 'baFW';   // 'WFab' Default TAG for Winfab service/client wrappers
inline constexpr std::uint32_t KTL_TAG_NET_CHANNEL         = 'CteN';   // 'NetC' Default TAG for KNetChannel related allocations.
inline constexpr std::uint32_t KTL_TAG_RESOURCE_LOCK       = 'klrK';   // 'Krlk' Default TAG for KResourceLock() allocations.
inline constexpr std::uint32_t KTL_TAG_XMLPARSER           = 'PmXK';   // 'KXmP' Default TAG for KXmlParser objects.
inline constexpr std::uint32_t KTL_TAG_DOM                 = 'moDK';   // 'KDom' Default TAG for KDom objects.
inline constexpr std::uint32_t KTL_TAG_MESSAGE_PORT        = 'pmtK';   // 'Ktmp' Default TAG for KMessagePort() objects.
inline constexpr std::uint32_t KTL_TAG_BUFFERED_STRINGVIEW = 'tSBK';   // 'KBSt' Default TAG for KBufferedStringView objects.
inline constexpr std::uint32_t KTL_TAG_URI                 = 'irUK';   // 'KUri' Default TAG for KHttp* objects.
inline constexpr std::uint32_t KTL_TAG_HTTP                = 'ttHK';   // 'KHtt' Default TAG for KHttp* objects.
inline constexpr std::uint32_t KTL_TAG_WEB_SOCKET          = 'sbWK';   // 'KWbs' Default TAG for KWebSocket objects.
inline constexpr std::uint32_t KTL_TAG_NETWORK_ENDPOINT    = 'peNK';   // 'KNep' Default TAG for KNetworkEndpoint objects
inline constexpr std::uint32_t KTL_TAG_TASK                = 'saTK';   // 'KTas' Default TAG for KTask objects.
inline constexpr std::uint32_t KTL_TAG_ALPC                = 'cpLK';   // 'KLpc' Default TAG for KLpc related objects.
inline constexpr std::uint32_t KTL_TAG_ASYNC_SERVICE       = 'svAK';   // 'KAsv' Default TAG for KAsyncServicebase related objects.
inline constexpr std::uint32_t KTL_TAG_MGMT_SERVER         = 'sgMK';   // 'KMgs' Default TAG for KMgmtServer
inline constexpr std::uint32_t KTL_TAG_SSPI                = 'psSK';   // 'KSsp' Default TAG for KSspi
inline constexpr std::uint32_t KTL_TAG_COM_DLL             = 'lDCK';   // 'KCDl' Default TAG for KtlComDll
inline constexpr std::uint32_t KTL_TAG_Awaitable			= 'twAK';   // 'KAwt' Default TAG for awaitable related allocations

//
// The following class can be used to add an 8 character tag to an object. This is
// especially useful for verifying objects which have been down cast.
//

typedef char KTagType[9];

inline constexpr KTagType KDefaultTypeTag = "KObjType";

class KObjectTypeTag : public KStrongType<KObjectTypeTag, std::uint64_t>
{
public:
    using KStrongType::KStrongType;
    KObjectTypeTag(/* [in] */ const KTagType& Name)
    {
        std::memcpy(&_Value, Name, sizeof(_Value));
    }
};


//
// A KObject object has the commonly used fields such as the "status" field.
//

template <class T>
class KObject
{
public:
    ktl::StatusCode Status() const
    {
        return _Status;
    }

    KObject<T>&
    operator=(/* [in] */ KObject<T> const& Right)
    {
        if (this != &Right)
        {
            _Status = Right._Status;
        }

        return *this;
    }

    KObjectTypeTag GetTypeTag() const
    {
        return _TypeTag;
    }

protected:
    friend class KObjectMixInBase;

    KObject() : _TypeTag(KDefaultTypeTag), _Status(ktl::status::success) {}

    void SetStatus(/* [in] */ ktl::StatusCode Status)
    {
        _Status = Status;
    }

    void SetConstructorStatus(/* [in] */ ktl::StatusCode Status)
    {
        if (!ktl::status::succeeded(Status) && ktl::status::succeeded(_Status))
        {
            _Status = Status;
        }
    }

    void SetTypeTag(/* [in] */ KObjectTypeTag TypeTag)
    {
        _TypeTag = TypeTag;
    }

private:

    //
    // Type information of this object.
    // It is a cheap way to check type safety for down casting.
    // It is also useful in debugging to determine the real type of a base class object.
    //
    // If type T is not derived from KTagBase<>, _TypeTag is set to the default type tag.
    // Otherwise, _TypeTag is automatically set to the leaf-most type tag during construction
    // by the KTagBase<> template ctor.
    //

    KObjectTypeTag _TypeTag;

    ktl::StatusCode    _Status;
};

//* A special concrete friend class of all KObject<> generated types; allowing access to those
// types' KObject related behaviors.
//
class KObjectMixInBase
{
protected:
    KObjectMixInBase() {}       // Only allow use by derivations

    template <class KObjectDerived> inline static
    void FwdSetConstructorStatus(KObjectDerived* thisPtr, ktl::StatusCode Status)
    {
        thisPtr->KObject::SetConstructorStatus(Status);
    }

    template <class KObjectDerived> inline static
    void FwdSetTypeTag(KObjectDerived* thisPtr, std::uint64_t TypeTag)
    {
        thisPtr->KObject::SetTypeTag(TypeTag);
    }
};

constexpr std::uint64_t K_MAKE_TYPE_TAG(std::uint32_t high, std::uint32_t low)
{
    return (static_cast<std::uint64_t>(high) << 32) | low;
}

//
// Template class to automatically set the correct type information during object construction.
//
// Example (assuming the tag values are already created, e.g. via K_MAKE_TYPE_TAG()):
//
//  class Base : public KObject<Base>, public KTagBase<Base, BaseTypeTag>
//  { ... }
//
//  class Derived1 : public Base
//  { ... }
//
//  class Derived2 : public Derived1, public KTagBase<Derived2, Derived2Tag>
//  { ... }
//
//  ...
//
//  Base* p = new Derived2();
//  ktl::Invariant(p->GetTypeTag() == Derived2Tag, "p->GetTypeTag() == Derived2Tag");
//
//  Notes:
//  (1) Use of KTagBase<> is optional. Any class in a class inheritance hierarchy
//      can choose to inherit from its own KTagBase<> class or not.
//  (2) Always put KTagBase<> as the last base class to inherit from in the class definition.
//      This is to ensure that the correct KTagBase<> ctor is called last to set the type value.
//

template <class DerivedType, std::uint64_t TypeTag>
class KTagBase : private KObjectMixInBase
{
protected:
    KTagBase()
    {
        //
        // Set the _TypeTag field in DerivedType.
        // DerivedType must inherit from KObject, directly or indirectly.
        //
        DerivedType* derivedType = static_cast<DerivedType*>(this);
        KObjectMixInBase::FwdSetTypeTag(derivedType, TypeTag);
    }

    ~KTagBase() {}
};

// isSharedClassImp detects the presence of KIsSharedClassImp in T.
template <class T, class = int>
struct isSharedClassImp
{
    static constexpr bool value = false;
};
template <class T>
struct isSharedClassImp<T, decltype((void)T::KIsSharedClassImp, 0)>
{
    static constexpr bool value = true;
};

// isSharedInterface detects the presence of KIsSharedInterface in T.
template <class T, class = int>
struct isSharedInterface
{
    static constexpr bool value = false;
};
template <class T>
struct isSharedInterface<T, decltype((void)T::KIsSharedInterface, 0)>
{
    static constexpr bool value = true;
};


// 4 cases to consider for SharedForwarder
// 1) KIsSharedClassImp is present by itself
// 2) KIsSharedInterface is present by itself
// 3) Both are present
// 4) Neither are present
// We only want special behavior for #2

// SharedForwarder is used by KSharedPtr to call the proper methods based on T,
// specifically if T has K_SHARED_INTERFACE
template <typename T, typename = void>
struct SharedForwarder
{
    static std::int32_t AddRef(T& t)
    {
        return t.AddRef();
    }

    static std::int32_t Release(T& t)
    {
        return t.Release();
    }

#if DBG
    static void AddTrackedSPtr(T& t, LinkListEntry* Linkage)
    {
        return t.AddTrackedSPtr(Linkage);
    }
    static void RemoveTrackedSPtr(T& t, LinkListEntry* Linkage)
    {
        return t.RemoveTrackedSPtr(Linkage);
    }
#endif

};

// specialization for isSharedInterface and NOT isSharedClassImp
template <typename T>
struct SharedForwarder<T, std::enable_if_t<isSharedInterface<T>::value && !isSharedClassImp<T>::value>>
{
    static std::int32_t AddRef(T& t)
    {
        return t.KIfAddRef();
    }

    static std::int32_t Release(T& t)
    {
        return t.KIfRelease();
    }

#if DBG
    static void AddTrackedSPtr(T& t, LinkListEntry* Linkage)
    {
        return t.KIfAddTrackedSPtr(Linkage);
    }
    static void RemoveTrackedSPtr(T& t, LinkListEntry* Linkage)
    {
        return t.KIfRemoveTrackedSPtr(Linkage);
}
#endif
};

//
// KSharedPtr Definition
//
template <class T>
class KSharedPtr
{
public:
    //
    // Default constructor
    //
    KSharedPtr();

    //
    // Constructor which takes a real pointer
    //
    // Parameters:
    //
    //  Obj    A pointer to the object to be bound.  This must support AddRef and Release.
    //
    KSharedPtr(
        /* [in][optional] */ T* Obj
        );

    //
    // Copy constructor
    //
    // This cannot fail, since it doesn't allocate
    //
    KSharedPtr(
        /* [in] */ KSharedPtr const & Src
        );

    //
    // Move constructor
    //
    // This cannot fail, since it doesn't allocate
    //
    KSharedPtr(
        /* [in] */ KSharedPtr&& Src
        );

    //
    //  Destructor
    //
   ~KSharedPtr();

    //
    // Assignment operator
    //
    KSharedPtr& operator=(
        /* [in] */ KSharedPtr const & Src
        );

    //
    // Move assignment operator
    //
    KSharedPtr& operator=(
        /* [in] */ KSharedPtr&& Src
        );

    //
    // Assignment operator from a raw pointer
    //
    KSharedPtr& operator=(
        /* [in][optional] */ T* Src
        );

    //
    // Dereference
    //
    T& operator*() const;

    //
    // Field dereference
    //
    T* operator->() const;

    //
    // Explict 'get-pointer' method.  No automatic conversion.
    //
    T* RawPtr() const;

    //  Reset
    //
    //  A clean Release() and detach from the underlying object.
    //
    //  Returns: TRUE iif the Reset() resulted in the underlying object being destructed.
    //
    bool Reset();

    //  Detach
    //
    //  Detaches from the underlying object without changing the ref count.
    //  This is used in places where the raw pointer has to be extracted without the object
    //  being released so that a KSharedPtr can be reattached later.
    //
    T* Detach();


    // Attach
    //
    // Attaches to an object without changing the ref count.  Note that the constructor
    // does an AddRef() at construct-time.
    //
    void Attach(
        /* [in] */ T* Src
        );

    // Operator ==
    //
    // Tests two pointers for equality.  This tests to see if the address of the underlying object
    // is the same.
    //
    bool operator ==(
        /* [in] */ KSharedPtr const & Comparand
        )  const;

    // Operator ==
    //
    // Tests this smart pointer against a raw pointer for equality.  This tests to see if the address of
    // the underlying object is the same.
    //
    bool operator ==(
        /* [in][optional] */ T* const Comparand
        ) const;

    // Operator !=
    //
    // Tests two pointers for inequality.  This tests to see if the address of the underlying object
    // is different.
    //
    bool operator !=(
        /* [in] */ KSharedPtr const & Comparand
        ) const;

    // Operator !=
    //
    // Tests this smart pointer against a raw pointer for inequality.  This tests to see if the address of
    // the underlying object is different.
    //
    bool operator !=(
        /* [in][optional] */ T* const Comparand
        ) const;

    // Used to test for an empty/NULL shared pointer.
    //
    operator bool() const;

    // DownCast
    //
    // Downcasts this shared ptr to a pointer to its child type.
    //
    // Example:
    //
    // KSharedPtr<BaseType> baseSPtr;
    //
    // ...  // baseSPtr holds a pointer to a DerivedType object
    //
    // DerivedType* derivedPtr = baseSPtr.DownCast<DerivedType>();
    //
    template<class DerivedType>
    DerivedType* DownCast();

protected:
    T* _Proxy;

private:
    //* Inline wrapper methods to support shared-interfaces

    inline std::int32_t AddRef()
    {
        using NonConstT = std::remove_const_t<T>;
        return SharedForwarder<NonConstT>::AddRef((NonConstT&)*_Proxy);
    }

    inline std::int32_t Release()
    {
        using NonConstT = std::remove_const_t<T>;
        return SharedForwarder<NonConstT>::Release((NonConstT&)*_Proxy);
    }

#if DBG
    inline void AddTrackedSPtr(/* [in][out] */ LinkListEntry* Linkage)
    {
        using NonConstT = std::remove_const_t<T>;
        SharedForwarder<NonConstT>::AddTrackedSPtr((NonConstT&)*_Proxy, Linkage);
    }

    inline void RemoveTrackedSPtr(/* [in][out] */ LinkListEntry* Linkage)
    {
        using NonConstT = std::remove_const_t<T>;
        SharedForwarder<NonConstT>::RemoveTrackedSPtr((NonConstT&)*_Proxy, Linkage);
    }

    //
    // _AllocationAddress is the return address of the code segment
    // that invokes a KSharedPtr<> method to acquire a ref count.
    //
    // This address can be used in debugger to pinpoint where the ref count
    // is acquired (e.g. file name, line number etc. with symbol support).
    // It is useful for tracking ref count leaks.
    //

    void* _AllocationAddress = nullptr;
    LinkListEntry _Linkage;

    #define ADD_REF() \
        AddRef(),\
        _AllocationAddress = __builtin_return_address(0), \
        AddTrackedSPtr(&_Linkage)

    #define RELEASE() \
        RemoveTrackedSPtr(&_Linkage), \
        _AllocationAddress = nullptr, \
        Release()

#else

    #define ADD_REF() AddRef()
    #define RELEASE() Release()

#endif
};


}

//
// KSharedPtr Implementation
//
template <class T> inline
KSharedPtr<T>::KSharedPtr()
{
    _Proxy = nullptr;
}

template <class T> inline
KSharedPtr<T>::KSharedPtr(
    /* [in][optional] */ T* Obj
    )
{
    _Proxy = Obj;
    if (_Proxy)
    {
        ADD_REF();
    }
}

template <class T> inline
KSharedPtr<T>::KSharedPtr(
    /* [in] */ KSharedPtr const & Src
    )
{
    _Proxy = Src._Proxy;
    if (_Proxy)
    {
        ADD_REF();
    }
}

// Move constructor
template <class T> inline
KSharedPtr<T>::KSharedPtr(
    /* [in] */ KSharedPtr&& Src
    )
{

    _Proxy = Src._Proxy;
#if DBG
    if (_Proxy)
    {
         _AllocationAddress = Src._AllocationAddress;
         Src.RemoveTrackedSPtr(&Src._Linkage);
         AddTrackedSPtr(&_Linkage);
    }
#endif
    Src._Proxy = nullptr;

}

template <class T> inline
KSharedPtr<T>::~KSharedPtr()
{
    if (_Proxy)
    {
        RELEASE();
    }
}

template <class T> inline
KSharedPtr<T>& KSharedPtr<T>::operator=(
    /* [in] */ KSharedPtr const & Src
    )
{
    if (&Src != this)
    {
        if (_Proxy)
        {
            RELEASE();
        }
        _Proxy = Src._Proxy;
        if (_Proxy)
        {
            ADD_REF();
        }
    }

    return *this;
}

template <class T> inline
KSharedPtr<T>& KSharedPtr<T>::operator=(
    /* [in][optional] */ T* Src
    )
{
  if (_Proxy != Src)
  {
        if (_Proxy)
        {
            RELEASE();
        }
        _Proxy = Src;
        if (_Proxy)
        {
            ADD_REF();
        }
  }

    return *this;
}

// Move assignment
template <class T> inline
KSharedPtr<T>& KSharedPtr<T>::operator=(
    /* [in] */ KSharedPtr&& Src
    )
{
    if (&Src != this)
    {
        if (_Proxy)
        {
            RELEASE();
        }
        _Proxy = Src._Proxy;
#if DBG
        if (_Proxy)
        {
             _AllocationAddress = Src._AllocationAddress;
             Src.RemoveTrackedSPtr(&Src._Linkage);
             AddTrackedSPtr(&_Linkage);
        }
#endif
        Src._Proxy = nullptr;
    }
    return *this;
}

template <class T> inline
T& KSharedPtr<T>::operator*() const
{
    return *_Proxy;
}

template <class T> inline
T* KSharedPtr<T>::operator->() const
{
    return _Proxy;
}

template <class T> inline
T* KSharedPtr<T>::RawPtr() const
{
    return _Proxy;
}

template <class T> inline
void KSharedPtr<T>::Attach(
    /* [in] */ T* Src
    )
{
    if (_Proxy)
    {
        RELEASE();
    }
    _Proxy = Src;

#if DBG
    if (_Proxy)
    {
        _AllocationAddress = __builtin_return_address(0);
        AddTrackedSPtr(&_Linkage);
    }
#endif
}

template <class T> inline
T* KSharedPtr<T>::Detach()
{
    T* Obj = _Proxy;

#if DBG
    if (_Proxy)
    {
        RemoveTrackedSPtr(&_Linkage);
        _AllocationAddress = nullptr;
    }
#endif

    _Proxy = nullptr;
    return(Obj);
}

template <class T> inline
bool KSharedPtr<T>::Reset()
{
    bool wasDestructed = false;

    if (_Proxy)
    {
        wasDestructed = (RELEASE() == 0);
    }
    _Proxy = nullptr;
    return wasDestructed;
}

template <class T> inline
bool KSharedPtr<T>::operator==(
    /* [in] */ KSharedPtr const & Comparand
    ) const
{
    return Comparand._Proxy == _Proxy;
}

template <class T> inline
bool KSharedPtr<T>::operator==(
    /* [in][optional] */ T* const Comparand
    ) const
{
    return Comparand == _Proxy;
}

template <class T> inline
bool KSharedPtr<T>::operator!=(
    /* [in] */ KSharedPtr const & Comparand
    ) const
{
    return !(*this == Comparand);
}

template <class T> inline
bool KSharedPtr<T>::operator!=(
    /* [in][optional] */ T* const Comparand
    ) const
{
    return !(*this == Comparand);
}

template <class T> inline
KSharedPtr<T>::operator bool() const
{
    return _Proxy != nullptr;
}

template <class T> template <class DerivedType> inline
DerivedType* KSharedPtr<T>::DownCast()
{
    return _Proxy ? static_cast<DerivedType*>(_Proxy) : nullptr;
}


export {
//
// KUniquePtr Default Deleter Definition
//
template <class T>
struct DefaultDeleter
{
    static void Delete(T * pointer)
    {
        if (pointer != nullptr)
        {
            _delete(pointer);
        }
    }
};

//
// KUniquePtr Array Deleter Definition
//
template <class T>
struct ArrayDeleter
{
    static void Delete(T * pointer)
    {
        if (pointer != nullptr)
        {
            _deleteArray(pointer);
        }
    }
};

//
// KUniquePtr non-ownership deleter definition.  Allows unique-ptr semantics on externally-owned memory.
// Will failfast if the deleter is called on a non-null ptr.  Before allowing a KUniquePtr using this deleter to
// destruct, the KUniquePtr must be explicitly detached.
//
template <class T>
struct FailFastIfNonNullDeleter
{
    static void Delete(T * pointer)
    {
        ktl::Invariant(pointer == nullptr, "pointer == nullptr");
    }
};

//
// Only use this deleter for objects with a KTL allocator preamble.
template<class T, class Policy>
struct KtlDeleter
{
    void operator()(T* pointer) const noexcept { Policy::Delete(pointer); }
};

template<class T, class Policy = DefaultDeleter<T>>
using KUniquePtr = std::unique_ptr<T, KtlDeleter<T, Policy>>;

// This is the concrete base class of all KShared<> types.
// Any KShared<T> ptr can be casted to a ptr to this base class.
//
// Example:
// class Foo : public KShared<Foo>
// {
//      ...
// }
//
// class Bar : public KShared<Bar>
// {
//      ...
// }
//
// KSharedBase::SPtr baseSPtr;
// baseSPtr = fooSPtr.RawPtr();
// baseSPtr = barSPtr.RawPtr();
//

template <class T>
class KWeakRefType;

class KSharedBase
{

public:

    typedef KSharedPtr<KSharedBase> SPtr;
    typedef KSharedPtr<KSharedBase const> CSPtr;

    std::int32_t AddRef()
    {
        return ++_RefCount;
    }

    std::int32_t Release()
    {
        std::int32_t result = --_RefCount;
        ktl::DebugAssert([&] { return result >= 0; });
        if (result == 0)
        {
            OnDelete();
        }
        return result;
    }

    std::int32_t AddRefs(std::uint32_t ToAdd)
    {
        std::int32_t oldValue = _RefCount.load();
        std::int32_t newValue;
        do
        {
            ktl::Invariant(ToAdd <= UINT32_MAX - static_cast<std::uint32_t>(oldValue),
                "ToAdd <= UINT32_MAX - static_cast<std::uint32_t>(oldValue)");
            newValue = oldValue + ToAdd;
        } while (!_RefCount.compare_exchange_weak(oldValue, newValue));

        return newValue;
    }

    std::int32_t ReleaseRefs(std::uint32_t ToRelease)
    {
        std::int32_t oldValue = _RefCount.load();
        std::int32_t newValue;
        do
        {
            ktl::Invariant(static_cast<std::uint32_t>(oldValue) >= ToRelease,
                "static_cast<std::uint32_t>(oldValue) >= ToRelease");
            newValue = oldValue - ToRelease;
        } while (!_RefCount.compare_exchange_weak(oldValue, newValue));

        if (newValue == 0)
        {
            OnDelete();
        }
        return newValue;
    }

    bool IsUnique() const
    {
        return (_RefCount <= 1);
    }

    std::int32_t GetRefCount() { return _RefCount; }

#if DBG

    void AddTrackedSPtr(/* [in][out] */ LinkListEntry* SptrLinkage)
    {
        std::lock_guard guard(_ListLock);
        _SharedPtrList.InsertBottom(*SptrLinkage);
    }

    void RemoveTrackedSPtr(/* [in][out] */ LinkListEntry* SptrLinkage)
    {
        std::lock_guard guard(_ListLock);
        SptrLinkage->Remove();
    }

#endif

protected:

    //
    // Hide ctor and dtor so that standalone KSharedBase cannot be constructed or destroyed.
    //
    KSharedBase() : _RefCount(0) {}

    ~KSharedBase() { ktl::DebugAssert([&] { return !_RefCount; }); }

    virtual void OnDelete() = 0;

    template <class T> friend class KWeakRefType;
    std::atomic<std::int32_t> _RefCount;

    #if DBG

    //
    // The list of KSharedPtr objects that reference this object.
    //
    LinkListHeader _SharedPtrList;
    std::mutex _ListLock;

    #endif
};

//
// A KShared<T> object has a shared ownership semantic and is intended
// to be used with KSharedPtr<T> only. It should be inherited using the CRTP pattern.
// A standalone KShared<> object cannot be constructed.
//
// Allocate derived objects with new(tag, allocator) and immediately adopt them
// into KSharedPtr<T>. A non-public destructor must grant _delete<T> access.  For example, these parameters are passed to the constructor of T.
//

template <class T>
class KShared : public KSharedBase
{
public:
    KAllocator&
    GetThisAllocator() const
    {
        return KAllocatorSupport::GetAllocator(static_cast<T const *>(this));
    }

    KtlSystem&
    GetThisKtlSystem() const
    {
        return KAllocatorSupport::GetAllocator(static_cast<T const *>(this)).GetKtlSystem();
    }

    std::uint32_t
    GetThisAllocationTag() const
    {
        return KAllocatorSupport::GetAllocationTag(static_cast<T const *>(this));
    }

protected:
    friend class KSharedMixInBase;

    //
    // Hide ctor and dtor so that standalone KShared<> cannot be constructed or destroyed.
    //
    KShared()
    {
#if DBG
        // GetAllocator checks the allocation preamble before returning a reference.
        static_cast<void>(GetThisAllocator());
#endif
    }

    ~KShared() {}

private:

    void OnDelete()
    {
        ::_delete<T>(static_cast<T*>(this));
    }
};

//
// This template converts a class T that is not derived from KShared<T>
// into another type KSharedType<T>. KSharedType<T> has the same public
// interface as T, but can be used with KSharedPtr<>.
// KSharedType<T>::SPtr can be safely upcasted to KSharedType<T>* then T*.
//
// While T may be inherited, KSharedType<T> cannot be inherited.
// Further, KSharedType<T> has no inheritance relationship with
// KSharedType<TypeDerivedFromT>.
//
template <class T>
class KSharedType : public KShared<KSharedType<T>>, public T
{
public:
    typedef KSharedPtr<KSharedType<T>> SPtr;
    typedef KSharedPtr<KSharedType<T> const> CSPtr;

    //
    KSharedType() {}

private:
    friend KShared<KSharedType<T>>;
    friend void ::_delete<KSharedType<T>>(KSharedType<T>*);
    //
    // Hide destructor of this class.
    // A KSharedType<T> object cannot be constructed on the stack,
    // or an embedded object in another object.
    //
    // A KSharedType<T>* raw pointer cannot be deleted using
    // the delete operator either.
    //
    ~KSharedType() {}
};

//* Class used to generate strongly typed weak reference types to type KWeakRefType<T> derivations
//
template <class T>
class KWeakRef : public KObject<KWeakRef<T>>, public KShared<KWeakRef<T>>
{
    friend class KShared<KWeakRef<T>>;
    friend void ::_delete<KWeakRef<T>>(KWeakRef<T>*);
    KWeakRef(KWeakRef const&) = delete;
    KWeakRef& operator=(KWeakRef const&) = delete;
    ~KWeakRef();

public:
    static constexpr bool KIsSharedClassImp = true;
    using SPtr = KSharedPtr<KWeakRef>;
    using CSPtr = KSharedPtr<KWeakRef const>;

    // Validate a KWeakRef is associated with a KWeakRefType<> instance that is alive.
    //
    // Returns: TRUE    - Target is associated and alive
    //          FALSE   - Target has expired
    //
    bool
    IsAlive();

    // Attempt to bind a KSharedPtr to an associated target instance of type T
    //
    // Returns: KSharedPtr<T>.RawPtr() != nullptr if Target is alive; else it has expired.
    //
    // Overloads to get different implementation called
    template <typename U = T>
    KSharedPtr<T> TryGetTarget(std::enable_if_t<isSharedClassImp<U>::value>* p = nullptr);

    template <typename U = T>
    KSharedPtr<T> TryGetTarget(std::enable_if_t<isSharedInterface<U>::value && !isSharedClassImp<U>::value>* p = nullptr);

private:
    friend class KWeakRefType<T>;

    KWeakRef(/* [in] */ KWeakRefType<T>* TargetObj);

    inline void
    TargetIsDestructing(KWeakRefType<T>* Target);

private:
    std::mutex           _ThisLock;
    KWeakRefType<T>*    _TargetObj;

#if EnableKWeakRefUnitTest
private:
    std::atomic<std::int32_t>       _TargetIsDestructing;
public:
    volatile bool _TargetDestructingRaceDetected;
#endif
};

//* Abstract class for an weak ref'ed Interface type mapping to an implementation type.
class KWeakInterfaceRef : public KObject<KWeakInterfaceRef>, public KShared<KWeakInterfaceRef>
{
protected:
    friend class KShared<KWeakInterfaceRef>;
    friend void ::_delete<KWeakInterfaceRef>(KWeakInterfaceRef*);
    KWeakInterfaceRef();
    KWeakInterfaceRef(KWeakInterfaceRef const&) = delete;
    KWeakInterfaceRef& operator=(KWeakInterfaceRef const&) = delete;
    virtual ~KWeakInterfaceRef();

public:
    static constexpr bool KIsSharedClassImp = true;
    using SPtr = KSharedPtr<KWeakInterfaceRef>;
    using CSPtr = KSharedPtr<KWeakInterfaceRef const>;

    virtual bool IsAlive() = 0;
    virtual void* TryGetTarget() = 0;       // returns i/f ptr or nullptr
};


//* template to generate type specfic (Interface AND Imp types) class mapping weak ref'ed Interface types
//  mapping to an implementation type.

template <class IfType, class ImpType>
class KWeakInterfaceRefImp : public KWeakInterfaceRef
{
    friend void ::_delete<KWeakInterfaceRefImp>(KWeakInterfaceRefImp*);
    KWeakInterfaceRefImp(KWeakInterfaceRefImp const&) = delete;
    KWeakInterfaceRefImp& operator=(KWeakInterfaceRefImp const&) = delete;
    ~KWeakInterfaceRefImp() override = default;

public:
    using SPtr = KSharedPtr<KWeakInterfaceRefImp>;
    using CSPtr = KSharedPtr<KWeakInterfaceRefImp const>;

    KWeakInterfaceRefImp(KWeakRef<ImpType>& RealWeakRef, IfType& InterfaceBase)
        :   _WeakRef(&RealWeakRef),
            _IfRef(InterfaceBase)
    {
    }

private:
    bool IsAlive() override
    {
        return _WeakRef->IsAlive();
    }

    void* TryGetTarget() override
    {
        IfType*                  result = nullptr;
        typename ImpType::SPtr   impSPtr = _WeakRef->TryGetTarget();
        if (impSPtr.RawPtr() != nullptr)
        {
            result = impSPtr.Detach();      // imp cast - cause compiler error if something wrong
        }

        return result;
    }

private:
    KSharedPtr<KWeakRef<ImpType>>   _WeakRef;
    IfType&                         _IfRef;
};

//* Class used to generate strongly typed weakly reference-able mix-in for KShared<>
//  derivations.
//
template <class T>
class KWeakRefType : private KObjectMixInBase
{
    // NOTE: No type dependent (T) layout differences can be introduced into this templated
    //       type due to casting that is needed for supporting weakly referenced shared interfaces
    //       (see K_WEAKREF_INTERFACE) documentation above.

public:
    // Gain (safe) access to the KWeakRef<T> instance for a given instance of type T.
    //
    // Returns: A SPtr to the corresponding KWeakRef<T> instance.
    //
    KSharedPtr<KWeakRef<T>>
    GetWeakRef();

protected:
    KWeakRefType();

    virtual
    ~KWeakRefType();

    KWeakRef<T>& GetWeakRefInternal();

private:        // private "API" for KWeakRef<>
    friend class KWeakRef<T>;

    inline bool
    TryTakeRef();

    inline void
    DetachWeakRef(KWeakRef<T>* WeakRef);

private:
    KSharedPtr<KWeakRef<T>> _WeakRef;

#if EnableKWeakRefUnitTest
public:
    std::atomic<std::int32_t>           _TryTakeRefRaceDetected;
#endif
};


}

//* KWeakRefType<> Implementation
//
//  NOTE: Only KShared<> derivations are supported
//
template <class T>
KWeakRefType<T>::KWeakRefType()
{
    static_assert(isSharedClassImp<T>::value, "Only KShared<> derivations are supported");

    // KShared must already be constructed before its weak-reference mix-in.
    ktl::Invariant(((T*)this)->_RefCount == 0, "((T*)this)->_RefCount == 0");

    #if EnableKWeakRefUnitTest
        _TryTakeRefRaceDetected = 0;
    #endif

    // Automatcally generate a parallel KWeakRef for this KWeakRefType instance - using the
    // same allocator used to allocate this instance
    _WeakRef = new(KTL_TAG_WEAKREF, KAllocatorSupport::GetAllocator((T*)this)) KWeakRef<T>(this);
    if (!_WeakRef)
    {
        KObjectMixInBase::FwdSetConstructorStatus((T*)this, ktl::status::insufficient_resources);
        return;
    }

    ktl::DebugAssert([&] { return ktl::status::succeeded(_WeakRef->Status()); });        // KWeakRef ctor is NOFAIL
}

template <class T>
KWeakRefType<T>::~KWeakRefType()
{
    static_assert(isSharedClassImp<T>::value, "Only KShared<> derivations are supported");

    ktl::Invariant(((T*)this)->_RefCount == 0, "((T*)this)->_RefCount == 0");
    if (_WeakRef)                   // Protect against being partially constructed
    {
        _WeakRef->TargetIsDestructing(this);
        ktl::DebugAssert([&] { return !_WeakRef; });         // DetachWeakRef() must be called by KWeakRef::TargetIsDestructing()
    }
}

template <class T> inline
KSharedPtr<KWeakRef<T>>
KWeakRefType<T>::GetWeakRef()
{
    static_assert(isSharedClassImp<T>::value, "Only KShared<> derivations are supported");

    // Some form of "leaky" access is being attempted - should not happen - we assume the caller is
    // making ref to this instance ONLY via a SPtr and thus this->_RefCount must be > 0;
    ktl::Invariant(((T*)this)->_RefCount > 0, "((T*)this)->_RefCount > 0");
    return _WeakRef;
}

template <class T> inline
KWeakRef<T>& KWeakRefType<T>::GetWeakRefInternal()
{
    static_assert(isSharedClassImp<T>::value, "Only KShared<> derivations are supported");

    ktl::Invariant(_WeakRef.RawPtr(), "_WeakRef.RawPtr()");
    return *(_WeakRef.RawPtr());
}

template <class T> inline
bool
KWeakRefType<T>::TryTakeRef()
//
// Returns: FALSE  - instance's refcount == 0 (and latched there)
//          TRUE   - ref count has been AddRef'd
//
{
    static_assert(isSharedClassImp<T>::value, "Only KShared<> derivations are supported");

    auto& refCount = static_cast<T*>(this)->_RefCount;
    std::int32_t refCountValue = refCount.load();

    while (refCountValue > 0)
    {
        // Try and increment ref count; allowing for the count to go to 0 under us. We must never allow
        // the ref count to go above 0 once it goes to 0.
        std::int32_t newRefCount = refCountValue + 1;

        #if EnableKWeakRefUnitTest
                //
                // Add yield here to allow other threads to run in this
                // window where a collision could occur and thus ensure
                // that TakeRefRaceTest unit test will detect a race
                // condition on single proc machines
                //
                std::this_thread::yield();
        #endif

        if (refCount.compare_exchange_strong(refCountValue, newRefCount))
        {
            return true;
        }

        #if EnableKWeakRefUnitTest
            ++_TryTakeRefRaceDetected;
        #endif
    }

    return false;
}

template <class T> inline
void
KWeakRefType<T>::DetachWeakRef(KWeakRef<T>* WeakRef)
//
// NOTE: Only "called" (inlined) by an associated WeakRef that has locked access (including
//       the ~KWeakRefType path).
//
{
    ktl::DebugAssert([&] { return _WeakRef.RawPtr() == WeakRef; });  // must be associated to the referencing (calling) WeakRef
    #if !DBG
    static_cast<void>(WeakRef);
    #endif

    _WeakRef.Reset();
}


//* KWeakRef<T> Implementation
template <class T>
KWeakRef<T>::KWeakRef(/* [in] */ KWeakRefType<T>* TargetObj)
    :   _TargetObj(TargetObj)
{
    // Can't use static_assert as instantiation needs to occur but call should not occur.
    if (!isSharedClassImp<T>::value)
    {
        if (isSharedInterface<T>::value)
        {
            // Only KShared<> derivations can be actually referenced via weak references
            ktl::Invariant(false, "false");
        }
    }
    else
    {
        #if EnableKWeakRefUnitTest
            _TargetIsDestructing = 0;
            _TargetDestructingRaceDetected = false;
        #endif
    }
}

template <class T>
KWeakRef<T>::~KWeakRef()
{
    // Can't use static_assert as instantiation needs to occur but call should not occur.
    if (!isSharedClassImp<T>::value)
    {
        if (isSharedInterface<T>::value)
        {
            // Only KShared<> derivations can be actually referenced via weak references
            ktl::Invariant(false, "false");
        }
    }
    else
    {
        ktl::DebugAssert([&] { return _TargetObj == nullptr; });
    }
}

template <class T>
bool
KWeakRef<T>::IsAlive()
{
    // Can't use static_assert as instantiation needs to occur but call should not occur.
    if (!isSharedClassImp<T>::value)
    {
        if (isSharedInterface<T>::value)
        {
            // Do type mapping

            // NOTE: The this pointer is really pointing at a type specific KWeakInterfaceRefImp<> instance
            //       by the generated when a specfic K_WEAKREF_INTERFACE_IMP() GetWeakIfRef() is called.
            return ((KWeakInterfaceRef*)this)->IsAlive();
        }
    }
    else
    {
        #if EnableKWeakRefUnitTest
            {
                std::lock_guard guard(_ThisLock);
                if (_TargetIsDestructing > 0)
                {
                    _TargetDestructingRaceDetected = true;
                }
            }
        #endif

        return _TargetObj != nullptr;
    }
}

template <typename T>
template <typename U>
KSharedPtr<T>
KWeakRef<T>::TryGetTarget(std::enable_if_t<isSharedClassImp<U>::value>*)
{
    KSharedPtr<T>   result;

    static_assert(isSharedClassImp<T>::value, "Only KShared<> derivations are supported");

    bool haveReference = false;

    {
        std::lock_guard guard(_ThisLock);
        #if EnableKWeakRefUnitTest
            if (_TargetIsDestructing > 0)
            {
                _TargetDestructingRaceDetected = true;
            }
        #endif
        haveReference = (_TargetObj != nullptr) && _TargetObj->TryTakeRef();
    }

    if (haveReference)
    {
        // Call to TryTakeRef() above did an AddRef on _TargetObj
        result.Attach((T*)_TargetObj);          // Take the ref
        ktl::DebugAssert([&] { return _TargetObj != nullptr; });
    }

    return result;
}

template <typename T>
template <typename U>
KSharedPtr<T>
KWeakRef<T>::TryGetTarget(std::enable_if_t<isSharedInterface<U>::value && !isSharedClassImp<U>::value>*)
{
    KSharedPtr<T>   result;

    static_assert(isSharedInterface<T>::value, "Only SharedInterface types are supported");

    // Do type mapping

    // NOTE: The this pointer is really pointing at a type specific KWeakInterfaceRefImp<> instance
    //       by the generated when a specfic K_WEAKREF_INTERFACE_IMP() GetWeakIfRef() is called.

    void* realIfPtr = ((KWeakInterfaceRef*)this)->TryGetTarget();
    result.Attach((T*)realIfPtr);
    return result;
}

template <class T> inline
void
KWeakRef<T>::TargetIsDestructing(KWeakRefType<T>* Target)
//
// Lock the API (and hold KWeakRefType dtor completion) until the issuing Target is detached from the
// KWeakRef, then reset _TargetObj and release Lock. Called ONLY from KWeakRefType<T> dtor.
//
{
    if (!isSharedClassImp<T>::value)
    {
        if (isSharedInterface<T>::value)
        {
            ktl::Invariant(false, "false");          // Should never be called in terms of this type
        }
    }
    else
    {
        #if EnableKWeakRefUnitTest
            ++_TargetIsDestructing;
        #endif

        this->AddRef();           // Hold destruction (0); need to keep _ThisLock valid
        {
            std::lock_guard guard(_ThisLock);
            #if EnableKWeakRefUnitTest
                --_TargetIsDestructing;
            #endif

            // This instance must point to IssuingTarget if
            // IssuingTarget points to the current KWeakRef instance
            ktl::Invariant(((void*)Target) == _TargetObj, "((void*)Target) == _TargetObj");
            _TargetObj = nullptr;
        }

        Target->DetachWeakRef(this);
        this->Release();          // Allow destruction (0)
    }
}


export {
//** down_cast
//
// A KTL-specific cast implementation which is used to convert a base class SPtr
// to its childmost type.
//
template <class Derived, class Base>
Derived* down_cast(const KSharedPtr<Base>& Src)
{
    return static_cast<Derived*>(Src.RawPtr());
}

//** up_cast
//
// A KTL-specific cast implementation which is used to convert a derived class SPtr
// to its base type.
//
template<class Base, class Derived> inline
KSharedPtr<Base>&
up_cast(const KSharedPtr<Derived>& DerivedRef)
{
    return reinterpret_cast<KSharedPtr<Base>&>((KSharedPtr<Derived>&)DerivedRef);
}

}
