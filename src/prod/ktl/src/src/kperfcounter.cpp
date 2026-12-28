

/*++

    (c) 2011-201 by Microsoft Corp. All Rights Reserved.

    KPerfCounter.cpp

    Description:
      Kernel Tempate Library (KTL): Windows Performance Counters

    History:
      raymcc          1-Dec-2011         Initial version.

--*/

#include <ktl.h>
#include <winperf.h>


//
//  KPerfCounterSetInstance::SetCounterAddress
//
NTSTATUS
KPerfCounterSetInstance::SetCounterAddress(
    __in ULONG CounterId,
    __in PVOID Address
    )
{
    NTSTATUS Result;
    ULONG Pos, Type;

    KFatal(_State == eSetAddresses);
    KFatal(_Parent->LookupCounter(CounterId, Pos, Type));

    // Verify this is not a duplicate.
    //
    for (ULONG i = 0; i < _Definitions.Count(); i++)
    {
        if (_Definitions[i]._Id == CounterId)
        {
            return STATUS_DUPLICATE_OBJECTID;
        }
    }

    // Add a new definition
    //
    _CounterDef NewDef;
    NewDef._Address = Address;
    NewDef._Id = CounterId;

    // Keep the same ordering as the parent KPerfCounterSet.
    Result = _Definitions.InsertAt(Pos, NewDef);
    if (!NT_SUCCESS(Result))
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    return Result;
}



//
//  KPerfCounterSetInstance::Start
//  (User Mode)
//
NTSTATUS
KPerfCounterSetInstance::Start()
{
    // If already started no harm done.
    //
    if (_State == eStart)
    {
        return STATUS_SUCCESS;
    }

    // Can't start if no values have been mapped.
    //
    if (_Definitions.Count() == 0)
    {
        return STATUS_BUFFER_ALL_ZEROS;
    }

    // Auto-cleanup on partial failure.
    //
    KFinally([&]() {  if (_State != eStart) { Stop(); } });

    // Create the instance.
    //
    _CounterSetInst = PerfCreateInstance(_Parent->_Parent->GetProvider(), LPCGUID(&_Parent->_CounterSetGuid), PWSTR(_InstanceName), _InstanceId);
    if (_CounterSetInst == NULL)
    {
        _State = eStop;
        return STATUS_INTERNAL_ERROR;
    }

    // Map the addresses of the counter values.
    //
    for (ULONG i = 0; i < _Definitions.Count(); i++)
    {
        ULONG Status = PerfSetCounterRefValue(_Parent->_Parent->GetProvider(), _CounterSetInst, _Definitions[i]._Id,  _Definitions[i]._Address);
        if (Status != ERROR_SUCCESS)
        {
            _State = eStop;
            return STATUS_INTERNAL_ERROR;
        }
    }

    _State = eStart;
    return STATUS_SUCCESS;
}


//
//  KPerfCounterSetInstance::Stop
//
NTSTATUS
KPerfCounterSetInstance::Stop()
{
    Cleanup();
    _State = eStop;
    return STATUS_SUCCESS;
}


//
//  KPerfCounterSetInstance::~KPerfCounterSetInstance
//
KPerfCounterSetInstance::~KPerfCounterSetInstance()
{
    Stop();
}

//
// KPerfCounterSetInstance::Cleanup
//
VOID
KPerfCounterSetInstance::Cleanup()
{
    if (_CounterSetInst)
    {
        PerfDeleteInstance(_Parent->_Parent->GetProvider(), _CounterSetInst);
        _CounterSetInst = NULL;
    }
}

//
//  KPerfCounterSet::CommitDefinition
//
NTSTATUS
KPerfCounterSet::CommitDefinition()
{
    NTSTATUS Result;

    KFatal(_State == eDefining);
    _State = eCommitted;

    Result = AllocateAndMap();
    return Result;
}

//
//  KPerfCounterSet::DefineCounter
//
NTSTATUS
KPerfCounterSet::DefineCounter(
    __in ULONG CounterId,
    __in ULONG Type
    )
{
    NTSTATUS Res;
    KFatal(_State == eDefining);

    ULONG ExistingType, ExistingPosition;

    if (LookupCounter(CounterId, ExistingPosition, ExistingType))
    {
        return STATUS_DUPLICATE_OBJECTID;
    }
    _CounterDef Def;
    Def._Id = CounterId;
    Def._Type = Type;
    Res = _Definitions.Append(Def);
    return Res;
}


//
//  KPerfCounterSet::LookupCounter
//
BOOLEAN
KPerfCounterSet::LookupCounter(
    __in ULONG Id,
    __out ULONG& OrdinalPos,
    __out ULONG& Type
    )
{
    for (ULONG i = 0; i < _Definitions.Count(); i++)
    {
        if (Id == _Definitions[i]._Id)
        {
            OrdinalPos = i;
            Type = _Definitions[i]._Type;
            return TRUE;
        }
    }

    OrdinalPos = ULONG(-1);
    Type = Type_NULL;
    return FALSE;
}


//
//  KPerfCounterSet::AllocateAndMap
//  (User mode)
//  This maps the counter set (the 'template' or type of perf counter, not instances.
//
//

NTSTATUS
KPerfCounterSet::AllocateAndMap()
{
    // Allocate the perf-related structs, back to back.
    //
    ULONG SetInfSize = sizeof(PERF_COUNTERSET_INFO);
    ULONG CtrDefSize = sizeof(PERF_COUNTER_INFO);

	ULONG AllocSize;
	HRESULT hr;
	hr = ULongMult(CtrDefSize, _Definitions.Count(), &AllocSize);
	KInvariant(SUCCEEDED(hr));
	hr = ULongAdd(AllocSize, SetInfSize, &AllocSize);
	KInvariant(SUCCEEDED(hr));

	PVOID NewMem = _new(KTL_TAG_PERFCTR, _Allocator) UCHAR[AllocSize];

    if (!NewMem)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    RtlZeroMemory(NewMem, AllocSize);

    _PCounterSetInf = (PERF_COUNTERSET_INFO *) NewMem;
    _PCounterArray =  (PPERF_COUNTER_INFO) (PUCHAR(NewMem) + SetInfSize);


    // Now initialize everything.
    //
    _PCounterSetInf->CounterSetGuid = _CounterSetGuid;
    _PCounterSetInf->ProviderGuid = _Parent->_ProviderGuid;
    _PCounterSetInf->NumCounters = _Definitions.Count();
    _PCounterSetInf->InstanceType =  _CSetType == CounterSetSingleton ? PERF_COUNTERSET_SINGLE_INSTANCE :  PERF_COUNTERSET_MULTI_INSTANCES;

    for (ULONG ix = 0; ix < _Definitions.Count(); ix++)
    {
        PERF_COUNTER_INFO* Tmp = &_PCounterArray[ix];

        ULONG Size = 0;
        switch (_Definitions[ix]._Type)
        {
            case Type_ULONG : Size = sizeof(ULONG); break;
            case Type_ULONGLONG: Size = sizeof(ULONGLONG); break;
        }

        Tmp->CounterId = _Definitions[ix]._Id;
        Tmp->Type = PERF_COUNTER_RAWCOUNT;
        Tmp->Attrib = PERF_ATTRIB_BY_REFERENCE;
        Tmp->Size = Size;
        Tmp->DetailLevel = PERF_DETAIL_NOVICE;
        Tmp->Scale = 0;    // TBD: See if this can override what is in the manifest or if we care
        Tmp->Offset = 0;
    }

    ULONG Res = PerfSetCounterSetInfo(_Parent->_hThisProvider, _PCounterSetInf, AllocSize);
    if (Res != 0)
    {
        _delete(_PCounterSetInf);
        _PCounterSetInf = nullptr;
         return STATUS_INTERNAL_ERROR;
    }

    return STATUS_SUCCESS;
}



//
//  KPerfCounterSet::SpawnInstance
//
//  InstanceName not required for singletons and can be NULL.
//
NTSTATUS
KPerfCounterSet::SpawnInstance(
    __in  LPCWSTR InstanceName,
    __out KPerfCounterSetInstance::SPtr& NewInst
    )
{
    KWString Tmp(_Allocator);
    KFatal(_State == eCommitted);

    if (InstanceName == nullptr)
    {
        if (_CSetType == CounterSetMultiInstance)
        {
            return STATUS_OBJECT_TYPE_MISMATCH;
        }
        else
        {
            Tmp = L"<singleton>";
        }
    }
    else
    {
        Tmp = InstanceName;
    }

    ULONG NextId = InterlockedIncrement(PLONG(&_NextInstanceId));
    NewInst = _new(KTL_TAG_PERFCTR, _Allocator) KPerfCounterSetInstance(Tmp, this, NextId);
    if (!NewInst)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    return STATUS_SUCCESS;
}


//
//  KPerfCounterSet::~KPerfCounterSet
//
KPerfCounterSet::~KPerfCounterSet()
{
    Cleanup();
}

//
//  KPerfCounterSet::Cleanup
//
VOID
KPerfCounterSet::Cleanup()
{
    _delete(_PCounterSetInf);
    _PCounterSetInf = nullptr;
}


//
//  KPerfCounterManager::Create
//
NTSTATUS
KPerfCounterManager::Create(
    __in  const GUID& ProviderGuid,
    __in  KAllocator& Alloc,
    __out KPerfCounterManager::SPtr& Mgr
    )
{
    Mgr = _new (KTL_TAG_PERFCTR, Alloc) KPerfCounterManager(ProviderGuid, Alloc);
    if (!Mgr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    NTSTATUS Res = Mgr->Initialize();
    return Res;
}


//
//  KPerfCounterManager::Initialize
//
NTSTATUS
KPerfCounterManager::Initialize()
{
    PERF_PROVIDER_CONTEXT ProviderContext{};
    ProviderContext.ContextSize = sizeof(PERF_PROVIDER_CONTEXT);
    ProviderContext.ControlCallback = nullptr;
    ProviderContext.MemAllocRoutine = nullptr;
    ProviderContext.MemFreeRoutine = nullptr;
    ProviderContext.pMemContext = nullptr;

    ULONG Status = PerfStartProviderEx(&_ProviderGuid,
                                 &ProviderContext,
                                 &_hThisProvider);

    if (Status != ERROR_SUCCESS)
    {
        return STATUS_INTERNAL_ERROR;
    }

    return STATUS_SUCCESS;
}


//
// KPerfCounterManager::~KPerfCounterManager
//
KPerfCounterManager::~KPerfCounterManager()
{
    Cleanup();
}

//
//  KPerfCounterManager::Cleanup
//

VOID
KPerfCounterManager::Cleanup()
{
    if (_hThisProvider)
    {
        PerfStopProvider(_hThisProvider);
        _hThisProvider = NULL;
    }
}


//
//  KPerfCounterManager::CreatePerfCounterSet
//
NTSTATUS
KPerfCounterManager::CreatePerfCounterSet(
    __in const KWString& CounterSetName,
    __in const GUID& CounterSetId,
    __in KPerfCounterSet::CounterSetType Type,
    __out KPerfCounterSet::SPtr& NewSet
    )
{
    if (!(Type == KPerfCounterSet::CounterSetSingleton || Type == KPerfCounterSet::CounterSetMultiInstance))
    {
        return STATUS_INVALID_PARAMETER;
    }

    NewSet = _new(KTL_TAG_PERFCTR, _Allocator) KPerfCounterSet(CounterSetId, CounterSetName, this, Type, _Allocator);

    if (!NewSet)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    return STATUS_SUCCESS;
}




