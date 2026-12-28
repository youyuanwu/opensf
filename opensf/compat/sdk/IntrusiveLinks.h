#pragma once

#include <FabricAbi.h>

inline void InitializeListHead(LIST_ENTRY *head)
{
    head->Flink = head->Blink = head;
}

inline bool IsListEmpty(LIST_ENTRY const *head)
{
    return head->Flink == head;
}

inline bool RemoveEntryList(LIST_ENTRY *entry)
{
    entry->Blink->Flink = entry->Flink;
    entry->Flink->Blink = entry->Blink;
    return entry->Flink == entry->Blink;
}

inline LIST_ENTRY *RemoveHeadList(LIST_ENTRY *head)
{
    auto entry = head->Flink;
    RemoveEntryList(entry);
    return entry;
}

inline LIST_ENTRY *RemoveTailList(LIST_ENTRY *head)
{
    auto entry = head->Blink;
    RemoveEntryList(entry);
    return entry;
}

inline void InsertTailList(LIST_ENTRY *head, LIST_ENTRY *entry)
{
    entry->Blink = head->Blink;
    entry->Flink = head;
    head->Blink->Flink = entry;
    head->Blink = entry;
}

inline void InsertHeadList(LIST_ENTRY *head, LIST_ENTRY *entry)
{
    InsertTailList(head->Flink, entry);
}
