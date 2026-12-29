/*++

    (c) 2012 by Microsoft Corp. All Rights Reserved.

    KTask

    Description:
      Kernel Tempate Library (KTL)

      Task manager

    History:
      raymcc          20-Feb-2012         Initial version.

--*/

#pragma once

#include <ktl.h>

//
//  KLocalTaskManager::Create
//
NTSTATUS
KLocalTaskManager::Create(
    KAllocator& Alloc,
    KITaskManager::SPtr& TaskMgr
    )
{
    TaskMgr = _new(KTL_TAG_TASK, Alloc) KLocalTaskManager();
    if (!TaskMgr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    return STATUS_SUCCESS;
}

//
//  KLocalTaskManager::RegisterTaskFactory
//
NTSTATUS
KLocalTaskManager::RegisterTaskFactory(
      KUri& TaskTypeId,
      std::uint32_t Flags,
      KITaskFactory::SPtr& TaskFactory
    )
{
    NTSTATUS Res;
    KITaskFactory::SPtr Existing;

    static_cast<void>(Flags);

    if (!TaskTypeId.IsValid() || !TaskFactory)
    {
        return STATUS_INVALID_PARAMETER;
    }

    std::uint8_t BRes = Find(TaskTypeId, Existing);
    if (BRes)
    {
        return STATUS_OBJECT_NAME_EXISTS;
    }

    TaskReg NewReg;
    NewReg._Factory = TaskFactory;
    Res = TaskTypeId.Clone(NewReg._TaskUri);
    if (!NT_SUCCESS(Res))
    {
        return Res;
    }

    try { _TaskRegs.push_back(std::move(NewReg)); }
    catch (std::bad_alloc const&) { return STATUS_INSUFFICIENT_RESOURCES; }

    return STATUS_SUCCESS;
}

//
//  KLocalTaskManager::NewTask
//
NTSTATUS
KLocalTaskManager::NewTask(
     KUri& TaskTypeId,
    KITask::SPtr& NewInstance
    )
{
    KITaskFactory::SPtr Factory;
    std::uint8_t BRes = Find(TaskTypeId, Factory);
    if (!BRes)
    {
        return STATUS_OBJECT_NAME_NOT_FOUND;
    }

    NTSTATUS Res = Factory->NewTask(TaskTypeId, this, NewInstance);
    return Res;
}

//
//  KLocalTaskManager::GetTaskDb
//
NTSTATUS
KLocalTaskManager::GetTaskDb(
    KIDb::SPtr& Database
    )
{
    std::lock_guard guard(_DbLock);

    if (_Database)
    {
        Database = _Database;
        return STATUS_SUCCESS;
    }

    // If here, there is no database yet.  Create one.
    //
    KInMemoryDb* NewDb = _new(KTL_TAG_TASK, GetThisAllocator()) KInMemoryDb();
    if (!NewDb)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    _Database = NewDb;
    Database = _Database;
    return STATUS_SUCCESS;
}



//
// KLocalTaskManager::Find
//
std::uint8_t
KLocalTaskManager::Find(
     KUri& TaskUri,
    KITaskFactory::SPtr& _Factory
    )
{
    if (!TaskUri.IsValid())
    {
        return false;
    }

    for (auto const& current : _TaskRegs)
    {
        if (current._TaskUri->Compare(TaskUri) == true)
        {
            _Factory = current._Factory;
            return true;
        }
    }

    return false;
}


//
//  KInMemoryDb::CreateTable
//
NTSTATUS
KInMemoryDb::CreateTable(
     KUri& TableId,
     std::uint32_t Flags,
    KITable::SPtr& Table
    )
{
    NTSTATUS Res;
    KITable::SPtr Existing;

    if (GetTable(TableId, Existing) == STATUS_SUCCESS)
    {
        return STATUS_OBJECT_NAME_EXISTS;
    }

    // If here, we can create the new table.
    //
    KInMemoryDb::Table::SPtr NewTable = _new(KTL_TAG_TASK, GetThisAllocator()) KInMemoryDb::Table();
    if (!NewTable)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    Res = TableId.Clone(NewTable->_TableId);
    if (!NT_SUCCESS(Res))
    {
        return Res;
    }

    NewTable->_TableFlags = Flags;

    K_LOCK_BLOCK(_TableLock)
    {
        try { _Tables.push_back(NewTable); }
        catch (std::bad_alloc const&) { return STATUS_INSUFFICIENT_RESOURCES; }
    }
    Table = NewTable.RawPtr();
    return STATUS_SUCCESS;
}

//
//  KInMemoryDb::DeleteTable
//
NTSTATUS
KInMemoryDb::DeleteTable(
    KUri& TableId
    )
{
    std::lock_guard guard(_TableLock);

    for (auto it = _Tables.begin(); it != _Tables.end(); ++it)
    {
        if ((*it)->_TableId->Compare(TableId))
        {
            _Tables.erase(it);
            return STATUS_SUCCESS;
        }
    }

    return STATUS_OBJECT_NAME_NOT_FOUND;
}

//
// KInMemoryDb::GetTable
//
NTSTATUS
KInMemoryDb::GetTable(
    KUri& TableId,
    KITable::SPtr& Table
    )
{
    std::lock_guard guard(_TableLock);

    for (auto const& Current : _Tables)
    {
        if (Current->_TableId->Compare(TableId))
        {
            Table = Current.RawPtr();
            return STATUS_SUCCESS;
        }
    }

    return STATUS_OBJECT_NAME_NOT_FOUND;
}



//
// KInMemoryDb::Table::Get
//
NTSTATUS
KInMemoryDb::Table::Get(
      const KStringView& Key,
     KIMutableDomNode::SPtr& Row,
     RowMetadata* Metadata
     )
{
    NTSTATUS Res;
    std::lock_guard guard(_RowLock);

    for (auto const& Current : _Rows)
    {
        if (Key.Compare(Current->_Key) == 0)
        {
            Res = KDom::CloneAs((KIDomNode::SPtr&)Current->_RowData, Row);
            if (!NT_SUCCESS(Res))
            {
                return Res;
            }
            if (Metadata)
            {
                *Metadata = Current->_Metadata;
            }
            return STATUS_SUCCESS;
        }
    }

    return STATUS_OBJECT_NAME_NOT_FOUND;
}

//
//  KInMemoryDb::Table::Delete
//
NTSTATUS
KInMemoryDb::Table::Delete(
      KStringView& Key
     )
{
    std::lock_guard guard(_RowLock);

    for (auto it = _Rows.begin(); it != _Rows.end(); ++it)
    {
        if (Key.Compare((*it)->_Key) == 0)
        {
            _Rows.erase(it);
            return STATUS_SUCCESS;
        }
    }

    return STATUS_OBJECT_NAME_NOT_FOUND;
}


//
//  KInMemoryDb::Table::Update
//
NTSTATUS
KInMemoryDb::Table::Update(
       const KStringView& Key,
       KIMutableDomNode::SPtr& Row,
       std::uint64_t ProposedRowVersion,
      RowMetadata* Metadata
    )
{
    NTSTATUS Res;

    std::lock_guard guard(_RowLock);

    for (auto const& Current : _Rows)
    {
        if (Key.Compare(Current->_Key) == 0)
        {

            if ( ProposedRowVersion &&
                 (Current->_Metadata._Version +1 != ProposedRowVersion)
               )
            {
                return STATUS_REVISION_MISMATCH;
            }
            KIMutableDomNode::SPtr Copy;
            Res = KDom::CloneAs((KIDomNode::SPtr&)Row, Copy);
            if (!NT_SUCCESS(Res))
            {
                return Res;
            }
            Current->_RowData = Copy;
            Current->_Metadata._Version++;
            Current->_Metadata._Timestamp = KDateTime::Now();

            if (Metadata)
            {
                *Metadata = Current->_Metadata;
            }
            return STATUS_SUCCESS;
        }
    }

    return STATUS_OBJECT_NAME_NOT_FOUND;
}


//
//  KInMemoryDb::Table::Insert
//
NTSTATUS
KInMemoryDb::Table::Insert(
      const KStringView& Key,
     KIMutableDomNode::SPtr& Row,
     RowMetadata* Metadata
     )
{
    static_cast<void>(Metadata);

    NTSTATUS Res;
    std::lock_guard guard(_RowLock);

    if (!_Rows.empty() && (_TableFlags & eSingleton))
    {
        return STATUS_UNSUCCESSFUL;
    }

    for (auto const& Current : _Rows)
    {
        if (Key.Compare(Current->_Key) == 0)
        {
            return STATUS_OBJECT_NAME_EXISTS;
        }
    }

    // If here, append.
    //
    Row::SPtr NewRow = _new(KTL_TAG_TASK, GetThisAllocator()) KInMemoryDb::Row(GetThisAllocator());
    if (!NewRow)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    std::uint8_t bRes = NewRow->_Key.Resize(Key.Length() + 1);
    if (!bRes)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    NewRow->_Key.CopyFrom(Key);

    KIMutableDomNode::SPtr Copy;
    Res = KDom::CloneAs((KIDomNode::SPtr&)Row, Copy);
    if (!NT_SUCCESS(Res))
    {
        return Res;
    }
    NewRow->_RowData = Copy;
    NewRow->_Metadata._Version = 1;
    NewRow->_Metadata._Timestamp = KDateTime::Now();

    try { _Rows.push_back(std::move(NewRow)); }
    catch (std::bad_alloc const&) { return STATUS_INSUFFICIENT_RESOURCES; }
    return STATUS_SUCCESS;
}

//
//  KInMemoryDb::Table::Truncate
//
NTSTATUS
KInMemoryDb::Table::Truncate()
{
    std::lock_guard guard(_RowLock);
    _Rows.clear();
    return STATUS_SUCCESS;
}
