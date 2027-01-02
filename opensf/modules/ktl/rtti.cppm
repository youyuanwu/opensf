/*++

    (c) 2012 by Microsoft Corp. All Rights Reserved.

    opensf.ktl.rtti

    Description:
      Kernel Tempate Library (KTL) Runtime typing

      This version is limited to a single inheritance chain for the type inquiry.
      While the user class itself can multiply inherit from other classes & templates, there can only be one inheritance
      chain from KRTT.

    History:
      raymcc          11-May-2012         Initial version.

--*/

export module opensf.ktl.rtti;
import std;
export import opensf.ktl.memory;

export class KRTT
{
public:
    // Retain the virtual inquiry contract for legacy K_RUNTIME_TYPED derivations.
    using TypeAddr = const char* (KRTT::*)();
    const char* _TypeInquiry_() { return __FUNCTION__; }
    virtual bool IsType(TypeAddr candidate) { return candidate == &KRTT::_TypeInquiry_; }
};

// Only a class's own inquiry identifies it. A macro-free subclass inherits
// its base's inquiry, which would otherwise match every sibling as well.
export template <class T, class U>
    requires (!std::is_const_v<U> && std::derived_from<U, KRTT> &&
              requires { { &T::_TypeInquiry_ } -> std::same_as<const char* (T::*)()>; })
bool is_type(U* candidate)
{
    return candidate && static_cast<KRTT*>(candidate)->IsType(static_cast<KRTT::TypeAddr>(&T::_TypeInquiry_));
}

export template <class T>
bool is_type(KRTT const* candidate) noexcept
{
    return dynamic_cast<T const*>(candidate) != nullptr;
}

export template <class T, class U>
bool is_type(KSharedPtr<U> const& candidate) noexcept(noexcept(is_type<T>(candidate.RawPtr())))
{
    return is_type<T>(candidate.RawPtr());
}
