// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

export module opensf.ktl.collections:queue;

import std;
import opensf.ktl.memory;

export template<class T>
class KQueue : public KObject<KQueue<T>>
{
public:
    bool IsEmpty() const { return _items.empty(); }
    std::uint32_t Count() const { return static_cast<std::uint32_t>(_items.size()); }
    T& Peek() { return _items.front(); }
    T& PeekTail() { return _items.back(); }

    bool Enq(/* [in] */ T value)
    {
        try
        {
            _items.push_back(std::move(value));
            return true;
        }
        catch (std::bad_alloc const&)
        {
            this->SetStatus(ktl::status::insufficient_resources);
            return false;
        }
    }

    bool Deq()
    {
        if (_items.empty()) { return false; }
        _items.pop_front();
        if (_cursor) { --_cursor; }
        return true;
    }

    bool Deq(/* [out] */ T& result)
    {
        if (_items.empty()) { return false; }
        result = std::move(_items.front());
        return Deq();
    }

    // Deferred network buffers can be enumerated without consuming them.
    void ResetCursor() { _cursor = 0; }

    bool Next(/* [out] */ T& result)
    {
        if (_cursor >= _items.size()) { return false; }
        result = _items[_cursor++];
        return true;
    }

private:
    std::deque<T> _items;
    std::size_t _cursor = 0;
};
