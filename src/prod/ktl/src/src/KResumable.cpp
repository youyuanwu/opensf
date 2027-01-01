// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

#include <KResumable.h>

import std;

//** KTL++ Support
#if defined(K_UseResumable)
//** CTOR/DTOR for StartAwaiter
namespace ktl
{
    namespace kasync
    {
        InplaceStartAwaiter::~InplaceStartAwaiter()
        {
            KInvariant(!_awaiterHandle);
        }

        StartAwaiter::~StartAwaiter()
        {
        }
    }

#if defined(K_UseResumableDbgExt)
    std::mutex      Task::promise_type::gs_GlobalLock;
    LinkListHeader              Task::promise_type::gs_List;

    std::mutex      PromiseCommon::gs_GlobalLock;
    LinkListHeader              PromiseCommon::gs_List;

    void Task::EnumActiveTasks(EnumCallback Callback)
    {
        K_LOCK_BLOCK(promise_type::gs_GlobalLock)
        {
            LinkListEntry*  next = &promise_type::gs_List.GetTop();
            while (!promise_type::gs_List.IsEndOfList(*next))
            {
                promise_type* pt = (promise_type*)(((char*)next) - offsetof(promise_type, _ListEntry));
                Callback(*pt);
                next = &next->GetNext();
            }
        }
    }

    void PromiseCommon::EnumActiveAwaitables(EnumCallback Callback)
    {
        K_LOCK_BLOCK(PromiseCommon::gs_GlobalLock)
        {
            LinkListEntry*  next = &PromiseCommon::gs_List.GetTop();
            while (!PromiseCommon::gs_List.IsEndOfList(*next))
            {
                PromiseCommon* pt = (PromiseCommon*)next;
                Callback(*pt);
                next = &next->GetNext();
            }
        }
    }
#endif
}
#endif
