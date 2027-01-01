/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    kpointer.h

    Description:
      Compatibility macros for KTL callers using opensf.ktl.memory through ktl.h.

    History:
      raymcc          16-Aug-2010         Initial version.

--*/

#pragma once

#define _new(Tag, Allocator) new((Tag), (Allocator))
#define gs_AllocsRemaining AllocsRemaining()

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
//      NOTE: Construct KShared<T> before KWeakRefType<T> in the base class list.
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
