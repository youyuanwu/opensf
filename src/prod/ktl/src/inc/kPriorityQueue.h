// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

#pragma once

#include <queue>

template<class T>
class KPriorityQueue : public KObject<KPriorityQueue<T>>
{
public:
    using ComparisonFunctionType = int (*)(T const&, T const&);

    explicit KPriorityQueue(ComparisonFunctionType compare = [](T const& a, T const& b) {
        return a < b ? -1 : 0;
    }) : _items(Later{compare}) {}

    bool IsEmpty() const { return _items.empty(); }

    bool Peek(T& value) const
    {
        if (_items.empty()) { return false; }
        value = _items.top();
        return true;
    }

    bool Pop(T& value)
    {
        if (!Peek(value)) { return false; }
        _items.pop();
        return true;
    }

    NTSTATUS Push(T const& value)
    {
        try
        {
            _items.push(value);
            return STATUS_SUCCESS;
        }
        catch (std::bad_alloc const&) { return STATUS_INSUFFICIENT_RESOURCES; }
    }

private:
    struct Later
    {
        ComparisonFunctionType compare;
        bool operator()(T const& a, T const& b) const { return compare(b, a) < 0; }
    };

    std::priority_queue<T, std::vector<T>, Later> _items;
};
