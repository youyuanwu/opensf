#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>
#include <exec/static_thread_pool.hpp>
#include <exec/task.hpp>
#include <unicode/ustring.h>
import opensf.async;
import opensf.fabricruntime;
import opensf.win32.scalars;

namespace opensf
{
    struct service_context
    {
        FABRIC_PARTITION_ID partition_id;
        std::int64_t id;
        std::string service_name;
        std::vector<std::byte> initialization_data;
    };

    inline auto service_scheduler()
    {
        static exec::static_thread_pool workers(2);
        return workers.get_scheduler();
    }

    namespace detail
    {
        inline std::string to_utf8(LPCWSTR text)
        {
            std::u16string input;
            while (*text) { input.push_back(*text++); }
            if (input.size() > INT32_MAX / 3) { throw hresult_error(Common::HResultValues::InvalidArgument); }
            std::string result(3 * input.size(), '\0');
            std::int32_t length = 0;
            UErrorCode error = U_ZERO_ERROR;
            u_strToUTF8(result.data(), result.size(), &length, input.data(), input.size(), &error);
            if (U_FAILURE(error)) { throw hresult_error(Common::HResultValues::InvalidArgument); }
            result.resize(length);
            return result;
        }

        class string_result final : public implements<IFabricStringResult>
        {
        public:
            explicit string_result(std::string const & text)
            {
                if (text.size() > INT32_MAX || text.find('\0') != std::string::npos)
                {
                    throw hresult_error(Common::HResultValues::InvalidArgument);
                }
                std::u16string buffer(text.size(), u'\0');
                std::int32_t length = 0;
                UErrorCode error = U_ZERO_ERROR;
                u_strFromUTF8(buffer.data(), buffer.size(), &length, text.data(), text.size(), &error);
                if (U_FAILURE(error)) { throw hresult_error(Common::HResultValues::InvalidArgument); }
                value_.assign(buffer.data(), buffer.data() + length);
                value_.push_back(0);
            }

            LPCWSTR __cdecl get_String() noexcept override { return value_.data(); }

        private:
            std::vector<WCHAR> value_;
        };

        struct open_operation {};
        struct role_operation {};
        struct close_operation {};

        template<class Tag>
        HRESULT end_address(IFabricAsyncOperationContext * context, IFabricStringResult ** address,
            IUnknown * owner) noexcept
        {
            if (!address) { return Common::HResultValues::ArgumentNull; }
            *address = nullptr;
            std::string text;
            auto hr = end_async<std::string, Tag>(context, &text, owner);
            if (hr < 0) { return hr; }
            try { *address = make<string_result>(text).detach(); }
            catch (...) { return exception_hresult(std::current_exception()); }
            return Common::HResultValues::Success;
        }

        template<class Service>
        struct construct_service
        {
            Service operator()(service_context context) const
            {
                if constexpr (std::constructible_from<Service, service_context>) { return Service(std::move(context)); }
                else { return Service(); }
            }
        };

        template<class Interface, class Service, class Scheduler>
        class service_adapter : public implements<Interface>
        {
        public:
            service_adapter(Scheduler scheduler, auto const & create, service_context context)
                : scheduler_(std::move(scheduler)), service_(create(std::move(context))) {}

            HRESULT __cdecl BeginClose(IFabricAsyncOperationCallback * callback,
                IFabricAsyncOperationContext ** context) noexcept final
            {
                return begin_async<void, close_operation>(scheduler_,
                    [this] { return service_.close(); }, callback, context, this);
            }

            HRESULT __cdecl EndClose(IFabricAsyncOperationContext * context) noexcept final
            {
                return end_async<void, close_operation>(context, nullptr, this);
            }

            void __cdecl Abort() noexcept final { service_.abort(); }

        protected:
            Scheduler scheduler_;
            Service service_;
        };

        template<class Interface, class Adapter, class Scheduler, class Create>
        class factory_adapter : public implements<Interface>
        {
        public:
            factory_adapter(LPCWSTR type, Scheduler scheduler, Create create)
                : scheduler_(std::move(scheduler)), create_(std::move(create))
            {
                if (!type) { throw hresult_error(Common::HResultValues::ArgumentNull); }
                type_ = to_utf8(type);
            }

        protected:
            HRESULT create(LPCWSTR type, FABRIC_URI name, ULONG size, ::byte const * data,
                FABRIC_PARTITION_ID partition, std::int64_t id, typename Adapter::default_interface ** result) noexcept
            {
                if (!result) { return Common::HResultValues::ArgumentNull; }
                *result = nullptr;
                if (!type || !name || (size && !data)) { return Common::HResultValues::ArgumentNull; }
                try
                {
                    if (to_utf8(type) != type_) { return Common::HResultValues::InvalidArgument; }
                    service_context info{partition, id, to_utf8(name), {}};
                    if (size) { info.initialization_data.assign_range(std::as_bytes(std::span(data, size))); }
                    *result = make<Adapter>(scheduler_, create_, std::move(info)).detach();
                    return Common::HResultValues::Success;
                }
                catch (...) { return exception_hresult(std::current_exception()); }
            }

        private:
            Scheduler scheduler_;
            Create create_;
            std::string type_;
        };
    }
}
