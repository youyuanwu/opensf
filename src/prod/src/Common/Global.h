#pragma once

#include <utility>
#include "Common/Formatter.h"
#include "Common/GlobalFwd.h"
#include "Common/TextWriter.h"
#include "Common/VariableArgument.h"

namespace Common
{
    // A process-lifetime allocation. Copies refer to the same object and never delete it.
    template <class T>
    class Global
    {
    public:
        Global() = default;

        Global(T* data)
            : data_(data)
        {
        }

        T const* get() const noexcept
        {
            return data_;
        }

        T* get() noexcept
        {
            return data_;
        }

        T const* operator->() const
        {
            return data_;
        }

        T* operator->()
        {
            return data_;
        }

        T const & operator*() const
        {
            return *data_;
        }

        T & operator*()
        {
            return *data_;
        }

        operator T const & ()
        {
            return *data_;
        }

        operator bool() const
        {
            return data_ != nullptr;
        }

        void WriteTo(TextWriter& w, FormatOptions const &) const
        {
            w.Write(*data_);
        }

    private:
        T* data_ = nullptr;
    };

    template <class T, class... Args>
    Global<T> make_global(Args &&... args)
    {
        return Global<T>(new T(std::forward<Args>(args)...));
    }
}
