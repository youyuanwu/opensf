#pragma once

#include <atomic>
#include <concepts>
#include <cstddef>
#include <cstring>
#include <exception>
#include <tuple>
#include <type_traits>
#include <utility>
#include <Unknwn.h>
#ifdef OPENSF_IMPORT_FABRIC_TYPES
#include <winerror.h>
#else
#include <windows.h>
#endif

namespace opensf
{
    class hresult_error : public std::exception
    {
    public:
        explicit hresult_error(HRESULT code) noexcept : code_(code) {}
        HRESULT code() const noexcept { return code_; }
        char const * what() const noexcept override { return "COM operation failed"; }

    private:
        HRESULT code_;
    };

    inline void check_hresult(HRESULT hr)
    {
        if (FAILED(hr)) { throw hresult_error(hr); }
    }

    template<class T>
    class com_ptr
    {
    public:
        com_ptr() noexcept = default;
        com_ptr(std::nullptr_t) noexcept {}
        com_ptr(com_ptr const & other) noexcept { copy_from(other.get()); }
        com_ptr(com_ptr && other) noexcept : ptr_(other.detach()) {}

        template<class U> requires std::convertible_to<U *, T *>
        com_ptr(com_ptr<U> const & other) noexcept { copy_from(other.get()); }

        template<class U> requires std::convertible_to<U *, T *>
        com_ptr(com_ptr<U> && other) noexcept : ptr_(other.detach()) {}

        ~com_ptr() { reset(); }

        com_ptr & operator=(com_ptr other) noexcept
        {
            std::swap(ptr_, other.ptr_);
            return *this;
        }

        T * get() const noexcept { return ptr_; }
        T & operator*() const noexcept { return *ptr_; }
        T * operator->() const noexcept { return ptr_; }
        explicit operator bool() const noexcept { return ptr_ != nullptr; }
        bool operator==(com_ptr const &) const noexcept = default;

        void reset() noexcept { attach(nullptr); }

        // attach/detach transfer an owned reference; copy_from borrows and retains.
        void attach(T * owned) noexcept
        {
            if (auto previous = std::exchange(ptr_, owned)) { previous->Release(); }
        }

        [[nodiscard]] T * detach() noexcept { return std::exchange(ptr_, nullptr); }

        void copy_from(T * borrowed) noexcept
        {
            if (borrowed) { borrowed->AddRef(); }
            attach(borrowed);
        }

        [[nodiscard]] HRESULT copy_to(T ** result) const noexcept
        {
            if (!result) { return E_POINTER; }
            if (ptr_) { ptr_->AddRef(); }
            *result = ptr_;
            return S_OK;
        }

        [[nodiscard]] T ** put() noexcept
        {
            reset();
            return &ptr_;
        }

        [[nodiscard]] void ** put_void() noexcept { return reinterpret_cast<void **>(put()); }

        template<std::derived_from<IUnknown> U>
        [[nodiscard]] HRESULT query_to(com_ptr<U> & result) const noexcept
        {
            // Query before replacing the destination: it may own the source.
            void * value = nullptr;
            auto hr = ptr_ ? ptr_->QueryInterface(__uuidof(U), &value) : E_POINTER;
            result.attach(SUCCEEDED(hr) ? static_cast<U *>(value) : nullptr);
            return hr;
        }

        template<std::derived_from<IUnknown> U>
        [[nodiscard]] com_ptr<U> as() const
        {
            com_ptr<U> result;
            check_hresult(query_to(result));
            return result;
        }

        template<std::derived_from<IUnknown> U>
        [[nodiscard]] com_ptr<U> try_as() const noexcept
        {
            com_ptr<U> result;
            if (FAILED(query_to(result))) { return nullptr; }
            return result;
        }

    private:
        T * ptr_ = nullptr;
    };

    namespace detail
    {
        // An advertised base IID must use the existing subobject of the newer interface.
        template<class I> struct inherited_interface {};

        template<class I, class... Interfaces>
        using interface_base = std::conditional_t<
            ((std::derived_from<Interfaces, I> && !std::same_as<Interfaces, I>) || ...),
            inherited_interface<I>, I>;
    }

    template<std::derived_from<IUnknown>... Interfaces> requires (sizeof...(Interfaces) > 0)
    class implements : public detail::interface_base<Interfaces, Interfaces...>...
    {
    public:
        using default_interface = std::tuple_element_t<0, std::tuple<Interfaces...>>;

        HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void ** result) noexcept final
        {
            if (!result) { return E_POINTER; }
            auto match = [&]<class I>(I * candidate)
            {
                if (iid != __uuidof(I)) { return false; }
                *result = candidate;
                return true;
            };

            // Every interface must return the same controlling IUnknown.
            auto first = static_cast<default_interface *>(this);
            if (match(static_cast<IUnknown *>(first)) || (match(static_cast<Interfaces *>(this)) || ...))
            {
                AddRef();
                return S_OK;
            }
            *result = nullptr;
            return E_NOINTERFACE;
        }

        ULONG STDMETHODCALLTYPE AddRef() noexcept final
        {
            return references_.fetch_add(1, std::memory_order_relaxed) + 1;
        }

        ULONG STDMETHODCALLTYPE Release() noexcept final
        {
            auto remaining = references_.fetch_sub(1, std::memory_order_acq_rel) - 1;
            if (!remaining) { delete this; }
            return remaining;
        }

    protected:
        implements() = default;
        virtual ~implements() = default;

    private:
        std::atomic<ULONG> references_{1};
    };

    template<class T, class... Args>
    [[nodiscard]] com_ptr<T> make_self(Args &&... args)
    {
        com_ptr<T> result;
        result.attach(new T(std::forward<Args>(args)...));
        return result;
    }

    template<class T, class... Args>
    [[nodiscard]] com_ptr<typename T::default_interface> make(Args &&... args)
    {
        return make_self<T>(std::forward<Args>(args)...);
    }
}
