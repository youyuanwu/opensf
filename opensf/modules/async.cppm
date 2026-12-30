module;

#include <opensf/async_com.h>
#include <opensf/async_context.h>

export module opensf.async;
export import opensf.com;
export import opensf.stdexec;

export namespace opensf::detail
{
    using ::opensf::detail::exception_hresult;
    using ::opensf::detail::timed_async_com;
}

export namespace opensf
{
    using ::opensf::async_com;
    using ::opensf::begin_async;
    using ::opensf::end_async;
}
