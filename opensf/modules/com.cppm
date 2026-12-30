module;

#include <opensf/com.h>

export module opensf.com;

export using ::IUnknown;
export using ::operator==;
export using ::operator!=;

export namespace opensf
{
    inline constexpr auto no_interface = E_NOINTERFACE;
    using ::opensf::check_hresult;
    using ::opensf::com_ptr;
    using ::opensf::hresult_error;
    using ::opensf::implements;
    using ::opensf::make;
    using ::opensf::make_self;
}
