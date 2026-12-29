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
ktl::StatusCode
KLocalTaskManager::Create(
    KAllocator& Alloc,
    KITaskManager::SPtr& TaskMgr
    )
{
    TaskMgr = _new(KTL_TAG_TASK, Alloc) KLocalTaskManager();
    if (!TaskMgr)
    {
        return ktl::status::insufficient_resources;
    }
    return ktl::status::success;
}

//
//  KLocalTaskManager::RegisterTaskFactory
//
ktl::StatusCode
KLocalTaskManager::RegisterTaskFactory(
      KUri& TaskTypeId,
      std::uint32_t Flags,
      KITaskFactory::SPtr& TaskFactory
    )
{
    ktl::StatusCode Res;
    KITaskFactory::SPtr Existing;

    static_cast<void>(Flags);

    if (!TaskTypeId.IsValid() || !TaskFactory)
    {
        return ktl::status::invalid_parameter;
    }

    std::uint8_t BRes = Find(TaskTypeId, Existing);
    if (BRes)
    {
        return ktl::status::object_name_exists;
    }

    TaskReg NewReg;
    NewReg._Factory = TaskFactory;
    Res = TaskTypeId.Clone(NewReg._TaskUri);
    if (!ktl::status::succeeded(Res))
    {
        return Res;
    }

    try { _TaskRegs.push_back(std::move(NewReg)); }
    catch (std::bad_alloc const&) { return ktl::status::insufficient_resources; }

    return ktl::status::success;
}

//
//  KLocalTaskManager::NewTask
//
ktl::StatusCode
KLocalTaskManager::NewTask(
     KUri& TaskTypeId,
    KITask::SPtr& NewInstance
    )
{
    KITaskFactory::SPtr Factory;
    std::uint8_t BRes = Find(TaskTypeId, Factory);
    if (!BRes)
    {
        return ktl::status::object_name_not_found;
    }

    ktl::StatusCode Res = Factory->NewTask(TaskTypeId, this, NewInstance);
    return Res;
}

//
//  KLocalTaskManager::GetTaskDb
//
ktl::StatusCode
KLocalTaskManager::GetTaskDb(
    KIDb::SPtr& Database
    )
{
    std::lock_guard guard(_DbLock);

    if (_Database)
    {
        Database = _Database;
        return ktl::status::success;
    }

    // If here, there is no database yet.  Create one.
    //
    KInMemoryDb* NewDb = _new(KTL_TAG_TASK, GetThisAllocator()) KInMemoryDb();
    if (!NewDb)
    {
        return ktl::status::insufficient_resources;
    }

    _Database = NewDb;
    Database = _Database;
    return ktl::status::success;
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
ktl::StatusCode
KInMemoryDb::CreateTable(
     KUri& TableId,
     std::uint32_t Flags,
    KITable::SPtr& Table
    )
{
    ktl::StatusCode Res;
    KITable::SPtr Existing;

    if (GetTable(TableId, Existing) == ktl::status::success)
    {
        return ktl::status::object_name_exists;
    }

    // If here, we can create the new table.
    //
    KInMemoryDb::Table::SPtr NewTable = _new(KTL_TAG_TASK, GetThisAllocator()) KInMemoryDb::Table();
    if (!NewTable)
    {
        return ktl::status::insufficient_resources;
    }

    Res = TableId.Clone(NewTable->_TableId);
    if (!ktl::status::succeeded(Res))
    {
        return Res;
    }

    NewTable->_TableFlags = Flags;

    K_LOCK_BLOCK(_TableLock)
    {
        try { _Tables.push_back(NewTable); }
        catch (std::bad_alloc const&) { return ktl::status::insufficient_resources; }
    }
    Table = NewTable.RawPtr();
    return ktl::status::success;
}

//
//  KInMemoryDb::DeleteTable
//
ktl::StatusCode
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
            return ktl::status::success;
        }
    }

    return ktl::status::object_name_not_found;
}

//
// KInMemoryDb::GetTable
//
ktl::StatusCode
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
            return ktl::status::success;
        }
    }

    return ktl::status::object_name_not_found;
}



//
// KInMemoryDb::Table::Get
//
ktl::StatusCode
KInMemoryDb::Table::Get(
      const KStringView& Key,
     KIMutableDomNode::SPtr& Row,
     RowMetadata* Metadata
     )
{
    ktl::StatusCode Res;
    std::lock_guard guard(_RowLock);

    for (auto const& Current : _Rows)
    {
        if (Key.Compare(Current->_Key) == 0)
        {
            Res = KDom::CloneAs((KIDomNode::SPtr&)Current->_RowData, Row);
            if (!ktl::status::succeeded(Res))
            {
                return Res;
            }
            if (Metadata)
            {
                *Metadata = Current->_Metadata;
            }
            return ktl::status::success;
        }
    }

    return ktl::status::object_name_not_found;
}

//
//  KInMemoryDb::Table::Delete
//
ktl::StatusCode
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
            return ktl::status::success;
        }
    }

    return ktl::status::object_name_not_found;
}


//
//  KInMemoryDb::Table::Update
//
ktl::StatusCode
KInMemoryDb::Table::Update(
       const KStringView& Key,
       KIMutableDomNode::SPtr& Row,
       std::uint64_t ProposedRowVersion,
      RowMetadata* Metadata
    )
{
    ktl::StatusCode Res;

    std::lock_guard guard(_RowLock);

    for (auto const& Current : _Rows)
    {
        if (Key.Compare(Current->_Key) == 0)
        {

            if ( ProposedRowVersion &&
                 (Current->_Metadata._Version +1 != ProposedRowVersion)
               )
            {
                return ktl::status::revision_mismatch;
            }
            KIMutableDomNode::SPtr Copy;
            Res = KDom::CloneAs((KIDomNode::SPtr&)Row, Copy);
            if (!ktl::status::succeeded(Res))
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
            return ktl::status::success;
        }
    }

    return ktl::status::object_name_not_found;
}


//
//  KInMemoryDb::Table::Insert
//
ktl::StatusCode
KInMemoryDb::Table::Insert(
      const KStringView& Key,
     KIMutableDomNode::SPtr& Row,
     RowMetadata* Metadata
     )
{
    static_cast<void>(Metadata);

    ktl::StatusCode Res;
    std::lock_guard guard(_RowLock);

    if (!_Rows.empty() && (_TableFlags & eSingleton))
    {
        return ktl::status::unsuccessful;
    }

    for (auto const& Current : _Rows)
    {
        if (Key.Compare(Current->_Key) == 0)
        {
            return ktl::status::object_name_exists;
        }
    }

    // If here, append.
    //
    Row::SPtr NewRow = _new(KTL_TAG_TASK, GetThisAllocator()) KInMemoryDb::Row(GetThisAllocator());
    if (!NewRow)
    {
        return ktl::status::insufficient_resources;
    }

    std::uint8_t bRes = NewRow->_Key.Resize(Key.Length() + 1);
    if (!bRes)
    {
        return ktl::status::insufficient_resources;
    }

    NewRow->_Key.CopyFrom(Key);

    KIMutableDomNode::SPtr Copy;
    Res = KDom::CloneAs((KIDomNode::SPtr&)Row, Copy);
    if (!ktl::status::succeeded(Res))
    {
        return Res;
    }
    NewRow->_RowData = Copy;
    NewRow->_Metadata._Version = 1;
    NewRow->_Metadata._Timestamp = KDateTime::Now();

    try { _Rows.push_back(std::move(NewRow)); }
    catch (std::bad_alloc const&) { return ktl::status::insufficient_resources; }
    return ktl::status::success;
}

//
//  KInMemoryDb::Table::Truncate
//
ktl::StatusCode
KInMemoryDb::Table::Truncate()
{
    std::lock_guard guard(_RowLock);
    _Rows.clear();
    return ktl::status::success;
}
