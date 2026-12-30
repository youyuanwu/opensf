/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    kpointer.h

    Description:
      Kernel Tempate Library (KTL) 'smart pointer' types

      KSharedPtr     Thread-safe smart pointer
      KUniquePtr     Single-owner smart poitner. Similar to unique_ptr in STL

    History:
      raymcc          16-Aug-2010         Initial version.

--*/

#pragma once

#include <mutex>
#include <KLinkList.h>
#include <atomic>
#include <memory>
#include <thread>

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
    NOFAIL KSharedPtr();

    //
    // Constructor which takes a real pointer
    //
    // Parameters:
    //
    //  Obj    A pointer to the object to be bound.  This must support AddRef and Release.
    //
    NOFAIL KSharedPtr(
        /* [in][optional] */ T* Obj
        );

    //
    // Copy constructor
    //
    // This cannot fail, since it doesn't allocate
    //
    NOFAIL KSharedPtr(
        /* [in] */ KSharedPtr const & Src
        );

    //
    // Move constructor
    //
    // This cannot fail, since it doesn't allocate
    //
    NOFAIL KSharedPtr(
        /* [in] */ KSharedPtr&& Src
        );

    //
    //  Destructor
    //
   ~KSharedPtr();

    //
    // Assignment operator
    //
    NOFAIL KSharedPtr& operator=(
        /* [in] */ KSharedPtr const & Src
        );

    //
    // Move assignment operator
    //
    NOFAIL KSharedPtr& operator=(
        /* [in] */ KSharedPtr&& Src
        );

    //
    // Assignment operator from a raw pointer
    //
    NOFAIL KSharedPtr& operator=(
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
KSharedPtr<typename T>& KSharedPtr<T>::operator=(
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
KSharedPtr<typename T>& KSharedPtr<T>::operator=(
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
KSharedPtr<typename T>& KSharedPtr<T>::operator=(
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
        KInvariant(pointer == nullptr);
    }
};

//
// Objects allocated with _new carry a KTL allocator preamble.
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
        KAssert(result >= 0);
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
            KInvariant(ToAdd <= UINT32_MAX - static_cast<std::uint32_t>(oldValue));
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
            KInvariant(static_cast<std::uint32_t>(oldValue) >= ToRelease);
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
    NOFAIL KSharedBase() : _RefCount(0) {}

    ~KSharedBase() { KAssert(!_RefCount); }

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
// To declare a class T as sharable, follow these steps:
//  (1) Inherit from KShared<T>, e.g. class T : public KShared<T>
//  (2) Declare K_FORCE_SHARED(T) or K_FORCE_SHARED_WITH_INHERITANCE(T) macro in the class declaration.
//  (3) Define one or more factory methods. A factory method should look like the following:
//          KSharedPtr<T> CreateShared(KAllocator& Allocator, ULONG Tag, ...)
//  The ... list is a set of parameters that an user can pass to the factory method.
//  For example, these parameters are passed to the constructor of T.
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
    NOFAIL KShared()
    {
        // No KShared<> should be ctors w/o a KAllocator
        KAssert((&GetThisAllocator()) != nullptr);
    }

    ~KShared() {}

private:

    void OnDelete()
    {
        ::_delete<T>(static_cast<T*>(this));
    }
};

//
// This macro should be applied to a derivation of KShared<class_name>
// that is NOT intended to be inherited.
//
// By using this macro, an instance of class "class_name"
// can only be constructed using a factory method. It cannot be
// constructed on the stack, or created using the new operator.
// It cannot be destroyed using the delete operator either.
//
// Class "class_name" cannot be inherited.
//

#define K_FORCE_SHARED(class_name) \
    private: \
        friend KShared<class_name>; \
        friend void ::_delete<class_name>(class_name* HeapObj); \
        class_name(); \
        class_name(const class_name&); \
        class_name& operator = (class_name const&); \
        ~class_name(); \
    public: \
        const static bool KIsSharedClassImp = true;\
        typedef KSharedPtr<class_name> SPtr; \
        typedef KSharedPtr<class_name const> CSPtr; \
    private:

//
// This macro should be applied to a derivation of KShared<class_name>
// that is intended to be inherited.
// It prevents an instance of class "class_name" from being constructed on the stack.
//
#define K_FORCE_SHARED_WITH_INHERITANCE(class_name) \
    protected: \
        friend KShared<class_name>; \
        friend void ::_delete<class_name>(class_name* HeapObj); \
        class_name(); \
        class_name(const class_name&); \
        class_name& operator = (class_name const&); \
        virtual ~class_name(); \
    public: \
        const static bool KIsSharedClassImp = true;\
        typedef KSharedPtr<class_name> SPtr; \
        typedef KSharedPtr<class_name const> CSPtr; \
    private:

//
//  Default (no dependencies and default constructor) Create() declaration for a KShared derivation
//
#define KDeclareDefaultCreate(className, outputArgName, defaultTag) \
    static ktl::StatusCode \
    Create( \
        /* [out] */ className::SPtr& outputArgName, \
        /* [in] */ KAllocator& Allocator, \
        /* [in] */ std::uint32_t AllocationTag = defaultTag \
        );

//
//  Default (no dependencies and default constructor) Create() definition for a KShared derivation
//
#define KDefineDefaultCreate(className, outputArgName) \
    ktl::StatusCode \
    className::Create( \
        /* [out] */ className::SPtr& outputArgName, \
        /* [in] */ KAllocator& Allocator, \
        /* [in] */ std::uint32_t AllocationTag \
        ) \
    { \
        ktl::StatusCode status; \
        className::SPtr output; \
        \
        outputArgName = nullptr; \
        \
        output = _new(AllocationTag, Allocator) className(); \
        \
        if (! output) \
        { \
            status = ktl::status::insufficient_resources; \
            KTraceOutOfMemory(0, status, nullptr, 0, 0); \
            return status; \
        } \
        \
        if (! ktl::status::succeeded(output->Status())) \
        { \
            return output->Status(); \
        } \
        \
        outputArgName = std::move(output); \
        return ktl::status::success; \
    }

//
//  Create() declaration with a single argument passed to the constructor for a KShared derivation
//
#define KDeclareSingleArgumentCreate(outputClassName, implementationClassName, outputArgName, defaultTag, argType, argName) \
    static ktl::StatusCode \
    Create( \
        /* [out] */ outputClassName##::SPtr& outputArgName, \
        /* [in] */ argType argName, \
        /* [in] */ KAllocator& Allocator, \
        /* [in] */ std::uint32_t AllocationTag = defaultTag \
        );

//
//  Create() definition with a single argument passed to the constructor for a KShared derivation
//
#define KDefineSingleArgumentCreate(outputClassName, implementationClassName, outputArgName, argType, argName) \
    ktl::StatusCode \
    implementationClassName##::Create( \
        /* [out] */ outputClassName##::SPtr& outputArgName, \
        /* [in] */ argType argName, \
        /* [in] */ KAllocator& Allocator, \
        /* [in] */ std::uint32_t AllocationTag\
        ) \
    { \
        ktl::StatusCode status; \
        outputClassName##::SPtr output; \
        \
        outputArgName = nullptr; \
        \
        output = _new(AllocationTag, Allocator) implementationClassName##(argName); \
        \
        if (! output) \
        { \
            status = ktl::status::insufficient_resources; \
            KTraceOutOfMemory(0, status, nullptr, 0, 0); \
            return status; \
        } \
        \
        if (! ktl::status::succeeded(output->Status())) \
        { \
            return output->Status(); \
        } \
        \
        outputArgName = std::move(output); \
        return ktl::status::success; \
    }


class KSPtrBrokerBase
{
protected:
    void Store(KSharedBase* object, std::int32_t blockSize, bool transfer);
    KSharedBase* Take(std::int32_t blockSize);

private:
    struct Batch
    {
        std::uint64_t ownedRefs;
        KSharedBase* object;
    };
    static_assert(sizeof(Batch) == 16);
    std::atomic<Batch> _Current{};
};

// Publish the pointer and its batch of owned references as one atomic value.
template<typename TShared>
class KSPtrBroker : private KSPtrBrokerBase
{
    K_DENY_COPY(KSPtrBroker);

    // no move support at this time
    KSPtrBroker(KSPtrBroker&&) = delete;
    KSPtrBroker& operator=(KSPtrBroker&&) = delete;

public:
    KSPtrBroker() {}

    ~KSPtrBroker()
    {
        Put(nullptr);
    }

    // Publish a batch of at least two references, or clear the broker with nullptr.
    void Put(/* [in][optional] */ TShared* const NewCurrent, /* [in][optional] */ std::int32_t AllocBlkSize = 100)
    {
        Store(NewCurrent, AllocBlkSize, false);
    }

    void Put(/* [in] */ KSharedPtr<TShared>& NewCurrent, /* [in][optional] */ std::int32_t AllocBlkSize = 100)
    {
        Put(NewCurrent.RawPtr(), AllocBlkSize);
    }

    void Put(/* [in] */ KSharedPtr<TShared>&& NewCurrent, /* [in][optional] */ std::int32_t AllocBlkSize = 100)
    {
        Store(NewCurrent.Detach(), AllocBlkSize, true);
    }

    // Return a snapshot that stays alive across racing Put calls. AllocBlkSize
    // controls the number of new references to acquire when the batch runs low.
    KSharedPtr<TShared> Get(/* [in][optional] */ std::int32_t AllocBlkSize = 100)
    {
        KSharedPtr<TShared> result;
        result.Attach(static_cast<TShared*>(Take(AllocBlkSize)));
        return result;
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
    // The constructor is public so that a KSharedType<T> object
    // can be created using the _new operator. Client of this class
    // is encouraged to immediately wrap a KSharedType<T>* in
    // a KSharedPtr<> object. Use of raw pointers is highly discouraged.
    //
    // Example:
    //  KSharedType<Foo>::SPtr sptr(new KSharedType<Foo>);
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

//** Support for ref-counted interface and multiple inheritance for KShared<> derivations - aka shared-interfaces.
//
// Any KShared<> derivation can implement one or many base classes or pure interfaces so long as those base
// classes do not derive from KShared<> or KObject<> themselves by using the pattern and macros defined below.
//
// By using these tools, such shared-interfaces can be treated as ref-counted objects via the normal KSharedPtr<>
// KTL facilities transparently. The only restriction is that the AddRef() and Release() methods can't be
// called directly on such shared-interfaces - those semantics can be met using the KSharedPtr::Attach/Detach
// methods.
//
// Defining KShared<> implementable "shared-interface":
//
//      interface MyPublicIf
//      {
//          K_SHARED_INTERFACE(MyPublicIf);
//
//      public:
//          <My interface members>
//      };
//
//                  -- or --
//
//      interface MyPublicIfExt : MyPublicIf
//      {
//          K_SHARED_INTERFACE(MyPublicIfExt);
//
//      public:
//          <My interface ext members>
//      };
//
//
// Defining a KShared<> deriavation implementaing shared-interfaces is accomplished using the following pattern:
//
//      interface AnotherSharedIf : ...                     // Yet another example shared-interface for good measure
//      {                                                   // NOTE: Can derive from anything except KShared<> or KObject<>
//          K_SHARED_INTERFACE(AnotherSharedIf);
//
//      public:
//          .
//          .
//          .
//      };
//
//      class MyImpClass : public KShared<MyImpClass>, public KObject<MyImpClass>, public MyPublicIfExt, public AnotherSharedIf
//      {
//          K_FORCE_SHARED(TestImp);
//          K_SHARED_INTERFACE_IMP(MyPublicIf);
//          K_SHARED_INTERFACE_IMP(MyPublicIfExt);
//          K_SHARED_INTERFACE_IMP(AnotherSharedIf);
//
//          <my concrete class imp>
//      };
//
// Beyond this, all usage of MyPublicIfExt, MyPublicIf, and AnotherSharedIf as ref-counted objects is transparent from a coding
// perspective:
//
//      MyPublicIfExt::SPtr, MyPublicIf::SPtr, and AnotherSharedIf::SPtr (or their KSharedPtr<>) form) all work exactly as one
//      would expect with any KShared<> derivation SPtr. All actual reference counting is done only on the implementing KShared<>
//      derivation.
//
// NOTE: Performance: There is extra runtime overhead when using KSharedPtr<> to these shared interfaces for ref-counting
//                    activities. Where direct KShared<> derivations enjoy a direct call to AddRef/Release, such activity
//                    thru a shared-interface SPtr is one vir function call and then the direct call.
//

// Macro to declare an "interface" type or non-KShared<> derivation class as trackable via KSharedPtr<>
#if DBG
#define K_SHARED_INTERFACE(if_name) \
        private: \
            friend KShared<if_name>; \
            friend KSharedPtr<if_name>; \
            friend KSharedPtr<if_name const>; \
            template <typename, typename>\
            friend struct SharedForwarder;\
        /*protected:*/public:\
            virtual std::int32_t if_name##_KIfAddRef() = 0;\
            inline std::int32_t KIfAddRef() {return if_name##_KIfAddRef();} \
            \
            virtual std::int32_t if_name##_KIfRelease() = 0; \
            inline std::int32_t KIfRelease() {return if_name##_KIfRelease();} \
            \
            virtual void if_name##_KIfAddTrackedSPtr(LinkListEntry* SptrLinkage) = 0; \
            inline void KIfAddTrackedSPtr(LinkListEntry* SptrLinkage) {if_name##_KIfAddTrackedSPtr(SptrLinkage);} \
            \
            virtual void if_name##_KIfRemoveTrackedSPtr(LinkListEntry* SptrLinkage) = 0; \
            inline void KIfRemoveTrackedSPtr(LinkListEntry* SptrLinkage) {if_name##_KIfRemoveTrackedSPtr(SptrLinkage);} \
        public: \
            const static bool KIsSharedInterface = true;\
            typedef KSharedPtr<if_name> SPtr; \
            typedef KSharedPtr<if_name const> CSPtr; \
        private:
#else
#define K_SHARED_INTERFACE(if_name) \
        private: \
            friend KShared<if_name>; \
            friend KSharedPtr<if_name>; \
            friend KSharedPtr<if_name const>; \
            template <typename, typename>\
            friend struct SharedForwarder;\
        /*protected:*/public:\
            virtual std::int32_t if_name##_KIfAddRef() = 0;\
            inline std::int32_t KIfAddRef() {return if_name##_KIfAddRef();} \
            \
            \
            virtual std::int32_t if_name##_KIfRelease() = 0; \
            inline std::int32_t KIfRelease() {return if_name##_KIfRelease();} \
        public: \
            const static bool KIsSharedInterface = true;\
            typedef KSharedPtr<if_name> SPtr; \
            typedef KSharedPtr<if_name const> CSPtr; \
        private:
#endif

// Macro to declare a KShared<>-based implementation of a K_SHARED_INTERFACE-marked base class
#if DBG
#define K_SHARED_INTERFACE_IMP(IfName) \
        private: \
            \
            std::int32_t IfName##_KIfAddRef() override \
            { \
                return KSharedBase::AddRef(); \
            } \
            std::int32_t IfName##_KIfRelease() override \
            { \
                return KSharedBase::Release(); \
            } \
            void IfName##_KIfAddTrackedSPtr(LinkListEntry* SptrLinkage) override \
            { \
                return KSharedBase::AddTrackedSPtr(SptrLinkage); \
            } \
            void IfName##_KIfRemoveTrackedSPtr(LinkListEntry* SptrLinkage) override \
            { \
                return KSharedBase::RemoveTrackedSPtr(SptrLinkage); \
            } \
        private:

#else
#define K_SHARED_INTERFACE_IMP(IfName) \
        private: \
            \
            std::int32_t IfName##_KIfAddRef() override \
            { \
                return KSharedBase::AddRef(); \
            } \
            std::int32_t IfName##_KIfRelease() override \
            { \
                return KSharedBase::Release(); \
            } \
        private:
#endif




//** Weak Reference Support for KShared<> Types
//
// Any KShared<> derivation can enable support for weak references for its instances via the following mix-in
// template patterns:
//
//      class Derived : public KObject<Derive>, public KShared<Derived>, public KWeakRefType<Derived>
//      {
//          �
//      };
//
//      -- or �-
//
//      class Derived : public KObject<Derive>, public KShared<Derived>
//      {
//          �
//      };
//
//      class NextDerived : public Derived, public KWeakRefType<NextDerived>
//      {
//          �
//      };
//
//  Notice that the enabling KWeakRefType<> mix-in template can be applied either as a peer mix-in to
//  KShared<>/KObject<> or to a further derivation. From a declaration point of view applying the
//  KWeakRefType mix-in template is all that must be done to enable weak reference access to a KShared<>
//  derivative. A KWeakRefType<> derivation must also have KObject<> mixed into its inheritance aggregation.
//
//  NOTE: The KWeakRefType<> ctor is FAILABLE - check status after construction. The KWeakRefType<> constructor
//        attempts to allocate a parallel KWeakRef<> instance using the KAllocator used to to allocate the
//        corresponding KWeakRefType<> instance. If that allocation fails, that KWeakRefType instance's
//        KObject::Status() method will return at least a STATUS_INSUFFICIENT_RESOURCES failure status.
//
//
//* Weak Reference support for Shared Interfaces (K_SHARED_INTERFACE()):
//
//  When exposing a shared interface on a weakly reference-able KShared<> derivation, that concrete derivation
//  MUST include a K_WEAKREF_INTERFACE_IMP() macro call in it's defintion for each shareable interface implemented
//  on which weak ref support is desired. Likewise each shareable interface on which weak referencing is to be allowed
//  MUST include a K_WEAKREF_INTERFACE() macro call in its definition:
//
//      class MyIf
//      {
//          K_SHARED_INTERFACE(MyIf);
//          K_WEAKREF_INTERFACE(MyIf);
//          �
//      };
//
//      class Derived : public KObject<Derive>, public KShared<Derived>, public KWeakRefType<Derived>, public MyIf
//      {
//          K_FORCE_SHARED(Derived);
//          K_SHARED_INTERFACE_IMP(MyIf);
//          K_WEAKREF_INTERFACE_IMP(MyIf, Derived);
//          �
//      };
//
//  In order to use weak refs from an interface user's perspective a fixed method - GetWeakIfRef() - is used to create
//  and return a SPtr to a KWeakRef<> for the interface. NOTE: Unlike the concrete GetWeakRef() available on the implementation
//  classes, this call can return an empty SPtr indicating an out-of-memory condition. Beyond these differences, all other
//  weak reference behavior works the same for shared interfaces as it does for concrete imp class. There is however two levels
//  of call indirection for the IsActive() and TryGetTarget() more than for concrete imp classes.
//
//      NOTE: KWeakRefType<T> MUST be listed in T's base class list (directly or indirectly) BEFORE the KShared<T> declaration
//

#define K_WEAKREF_INTERFACE(IType) \
    public:  virtual ktl::StatusCode IType##_GetWeakIfRef(/* [out] */ KSharedPtr<KWeakRef<IType>>& Result) = 0; \
             inline ktl::StatusCode GetWeakIfRef(/* [out] */ KSharedPtr<KWeakRef<IType>>& Result) {return IType##_GetWeakIfRef(Result); }


#define K_WEAKREF_INTERFACE_IMP(IfType,ImpType) \
    private: \
        ktl::StatusCode IfType##_GetWeakIfRef(/* [out] */ KSharedPtr<KWeakRef<IfType>>& Result) override \
        { \
            KSharedPtr<KWeakRef<ImpType>>    realWeakRefSPtr = GetWeakRef(); \
            \
            auto interfaceMap = _new(KTL_TAG_WEAKREF, GetThisAllocator()) KWeakInterfaceRefImp<IfType, ImpType>(*realWeakRefSPtr, *this); \
            if (interfaceMap == nullptr) \
            { \
                Result = nullptr; \
                return ktl::status::insufficient_resources; \
            } \
            Result = (KWeakRef<IfType>*)interfaceMap; \
            return ktl::status::success; \
        }

//* Class used to generate strongly typed weak reference types to type KWeakRefType<T> derivations
//
template <class T>
class KWeakRef sealed : public KObject<KWeakRef<T>>, public KShared<KWeakRef<T>>
{
    K_FORCE_SHARED(KWeakRef);

public:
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

    NOFAIL
    KWeakRef(/* [in] */ KWeakRefType<T>* TargetObj);

    __inline void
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
    K_FORCE_SHARED_WITH_INHERITANCE(KWeakInterfaceRef);

public:
    virtual bool IsAlive() = 0;
    virtual void* TryGetTarget() = 0;       // returns i/f ptr or nullptr
};



//* template to generate type specfic (Interface AND Imp types) class mapping weak ref'ed Interface types
//  mapping to an implementation type.

template <class IfType, class ImpType>
class KWeakInterfaceRefImp : public KWeakInterfaceRef
{
    K_FORCE_SHARED(KWeakInterfaceRefImp);

public:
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

template <class IfType, class ImpType>
KWeakInterfaceRefImp<IfType, ImpType>::~KWeakInterfaceRefImp() {}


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
    FAILABLE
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


//* KWeakRefType<> Implementation
//
//  NOTE: Only KShared<> derivations are supported
//
template <class T>
KWeakRefType<T>::KWeakRefType()
{
    static_assert(isSharedClassImp<T>::value, "Only KShared<> derivations are supported");

    KInvariant(((T*)this)->_RefCount == 0); // NOTE: KWeakRefType<T> MUST be listed in T's base class list (directly or indirectly) 
                                            //       BEFORE the KShared<T> declaration or this WILL HAPPEN

    #if EnableKWeakRefUnitTest
        _TryTakeRefRaceDetected = 0;
    #endif

    // Automatcally generate a parallel KWeakRef for this KWeakRefType instance - using the
    // same allocator used to allocate this instance
    _WeakRef = _new(KTL_TAG_WEAKREF, KAllocatorSupport::GetAllocator((T*)this)) KWeakRef<T>(this);
    if (!_WeakRef)
    {
        KObjectMixInBase::FwdSetConstructorStatus((T*)this, ktl::status::insufficient_resources);
        return;
    }

    KAssert(ktl::status::succeeded(_WeakRef->Status()));        // KWeakRef ctor is NOFAIL
}

template <class T>
KWeakRefType<T>::~KWeakRefType()
{
    static_assert(isSharedClassImp<T>::value, "Only KShared<> derivations are supported");

    KInvariant(((T*)this)->_RefCount == 0);
    if (_WeakRef)                   // Protect against being partially constructed
    {
        _WeakRef->TargetIsDestructing(this);
        KAssert(!_WeakRef);         // DetachWeakRef() must be called by KWeakRef::TargetIsDestructing()
    }
}

template <class T> __inline
KSharedPtr<KWeakRef<T>>
KWeakRefType<T>::GetWeakRef()
{
    static_assert(isSharedClassImp<T>::value, "Only KShared<> derivations are supported");

    // Some form of "leaky" access is being attempted - should not happen - we assume the caller is
    // making ref to this instance ONLY via a SPtr and thus this->_RefCount must be > 0;
    KInvariant(((T*)this)->_RefCount > 0);
    return _WeakRef;
}

template <class T> __inline
KWeakRef<T>& KWeakRefType<T>::GetWeakRefInternal()
{
    static_assert(isSharedClassImp<T>::value, "Only KShared<> derivations are supported");

    KInvariant(_WeakRef.RawPtr());
    return *(_WeakRef.RawPtr());
}

template <class T> __inline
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

template <class T> __inline
void
KWeakRefType<T>::DetachWeakRef(KWeakRef<T>* WeakRef)
//
// NOTE: Only "called" (inlined) by an associated WeakRef that has locked access (including
//       the ~KWeakRefType path).
//
{
    KAssert(_WeakRef.RawPtr() == WeakRef);  // must be associated to the referencing (calling) WeakRef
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
            KInvariant(false);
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
            KInvariant(false);
        }
    }
    else
    {
        KAssert(_TargetObj == nullptr);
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
            K_LOCK_BLOCK(_ThisLock)
            {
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

    K_LOCK_BLOCK(_ThisLock)
    {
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
        KAssert(_TargetObj != nullptr);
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

template <class T> __inline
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
            KInvariant(false);          // Should never be called in terms of this type
        }
    }
    else
    {
        #if EnableKWeakRefUnitTest
            ++_TargetIsDestructing;
        #endif

        this->AddRef();           // Hold destruction (0); need to keep _ThisLock valid
        K_LOCK_BLOCK(_ThisLock)
        {
            #if EnableKWeakRefUnitTest
                --_TargetIsDestructing;
            #endif

            // This instance must point to IssuingTarget if
            // IssuingTarget points to the current KWeakRef instance
            KInvariant(((void*)Target) == _TargetObj);
            _TargetObj = nullptr;
        }

        Target->DetachWeakRef(this);
        this->Release();          // Allow destruction (0)
    }
}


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
template<class Base, class Derived> __inline
KSharedPtr<Base>&
up_cast(const KSharedPtr<Derived>& DerivedRef)
{
    return reinterpret_cast<KSharedPtr<Base>&>((KSharedPtr<Derived>&)DerivedRef);
}
