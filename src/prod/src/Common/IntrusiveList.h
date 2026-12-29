// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <iterator>
#include <type_traits>
#include <utility>

namespace Common
{
    class FormatOptions;
    class TextWriter;
    template<class T> class TextWritableCollection;
}

namespace Common::intrusive
{
    struct list_entry
    {
        bool inserted() const { return previous_ != nullptr; }

    private:
        template<class, class> friend class list;
        list_entry* next_ = nullptr;
        list_entry* previous_ = nullptr;
        // Only the sentinel has no owner while linked. Storing the owner also
        // avoids computing member offsets from a null pointer.
        void* owner_ = nullptr;
    };

    namespace detail
    {
        template<class T> struct base_adapter
        {
            static list_entry& hook(T* value) { return *value; }
        };
    }

    template<class T, list_entry T::*Hook> struct member_hook
    {
        static list_entry& hook(T* value) { return value->*Hook; }
    };

    // Nodes and their lifetimes belong to the caller.
    template<class T, class A = detail::base_adapter<T>>
    class list
    {
    public:
        template<bool Const>
        class basic_iterator
        {
        public:
            using iterator_category = std::bidirectional_iterator_tag;
            using value_type = T;
            using difference_type = std::ptrdiff_t;
            using pointer = std::conditional_t<Const, T const*, T*>;
            using reference = std::conditional_t<Const, T const&, T&>;

            basic_iterator() = default;
            basic_iterator(list_entry const* entry) : entry_(entry) {}
            template<bool Other> requires (Const && !Other)
            basic_iterator(basic_iterator<Other> const& other) : entry_(other.entry_) {}

            basic_iterator& operator++() { entry_ = entry_->next_; return *this; }
            basic_iterator& operator--() { entry_ = entry_->previous_; return *this; }
            basic_iterator operator++(int) { auto old = *this; ++*this; return old; }
            basic_iterator operator--(int) { auto old = *this; --*this; return old; }
            reference operator*() const { return *operator->(); }
            pointer operator->() const { return static_cast<pointer>(entry_->owner_); }
            bool operator==(basic_iterator const&) const = default;
            bool at_end() const { return !entry_ || !entry_->owner_; }

        private:
            template<bool> friend class basic_iterator;
            list_entry const* entry_ = nullptr;
        };

        using iterator = basic_iterator<false>;
        using const_iterator = basic_iterator<true>;

        list() { reset_head(); }
        list(list const&) = delete;
        list& operator=(list const&) = delete;

        bool empty() const { return head_.next_ == &head_; }
        iterator begin() { return head_.next_; }
        iterator end() { return &head_; }
        const_iterator begin() const { return head_.next_; }
        const_iterator end() const { return &head_; }
        const_iterator cbegin() const { return begin(); }
        const_iterator cend() const { return end(); }

        T& front() { return *begin(); }
        T const& front() const { return *begin(); }
        T& back() { return *iterator(head_.previous_); }
        T const& back() const { return *const_iterator(head_.previous_); }

        void push_back(T* value) { insert_before(&head_, value); }
        void push_front(T* value) { insert_before(head_.next_, value); }
        T* pop_back() { return pop(head_.previous_); }
        T* pop_front() { return pop(head_.next_); }

        static bool erase(T* value)
        {
            auto& entry = A::hook(value);
            bool last = entry.previous_ == entry.next_;
            entry.previous_->next_ = entry.next_;
            entry.next_->previous_ = entry.previous_;
            // A BiqueRange can still traverse forward through a popped buffer.
            entry.previous_ = nullptr;
            return last;
        }

        static T* get_next(T* value)
        {
            auto next = A::hook(value).next_;
            return next ? static_cast<T*>(next->owner_) : nullptr;
        }

        void detach_chain()
        {
            if (empty()) return;
            head_.next_->previous_ = nullptr;
            head_.previous_->next_ = nullptr;
            reset_head();
        }

        void swap(list& other)
        {
            if (this == &other) return;
            std::swap(head_, other.head_);
            rebind_head(other.head_);
            other.rebind_head(head_);
        }

        void WriteTo(TextWriter& w, FormatOptions const&) const
        {
            w.Write(TextWritableCollection<list>(*this));
        }

    private:
        void reset_head() { head_.next_ = head_.previous_ = &head_; }

        void rebind_head(list_entry const& oldHead)
        {
            if (head_.next_ == &oldHead) return reset_head();
            head_.next_->previous_ = head_.previous_->next_ = &head_;
        }

        static void insert_before(list_entry* before, T* value)
        {
            auto& entry = A::hook(value);
            entry.owner_ = value;
            entry.next_ = before;
            entry.previous_ = before->previous_;
            before->previous_->next_ = &entry;
            before->previous_ = &entry;
        }

        T* pop(list_entry* entry)
        {
            if (entry == &head_) return nullptr;
            auto value = static_cast<T*>(entry->owner_);
            erase(value);
            return value;
        }

        list_entry head_;
    };

    template<class T, class A>
    void swap(list<T, A>& a, list<T, A>& b) { a.swap(b); }
}
