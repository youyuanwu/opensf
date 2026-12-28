/*++

    (c) 2016 by Microsoft Corp. All Rights Reserved.

    kinstrumentop.cpp

    Description:
      Kernel Template Library (KTL): Operation instrumentation framework

      Class that can be used by a component to track and report information
      that is used to provide instrumentation information about the
      operations that it performs. The class tracks things such as

          * Min, max and average time for an operation over a period
          * Min, max and average size for an operation over a period
          * Min, max and average time between operations over a period
      
      The component calls BeginOperation() with the size of the
      operation right before the operation is started and then
      EndOperation() right when the operation is completed. KInstr

      The component will call Create() and pass a name for the
      operation type and an optional reporting timer. 



      An example would be KBlockFile using this to 


    History:
      alanwar          25-APR-2017         Initial version.

--*/

#include <format>
#include <opensf/detail/guid_text.h>
#include <ktl.h>
#include <ktrace.h>
#include <kinstrumentop.h>

KInstrumentedOperation::~KInstrumentedOperation()
{
    _InstrumentedComponent = nullptr;
}

KInstrumentedOperation::KInstrumentedOperation()
{
}

KInstrumentedOperation::KInstrumentedOperation(
    __in KInstrumentedComponent& InstrumentedComponent
    )
{
    _InstrumentedComponent = &InstrumentedComponent; 
}


NTSTATUS KInstrumentedComponent::Create(
    __out KInstrumentedComponent::SPtr& IC,
    __in KAllocator& Allocator,
    __in ULONG AllocationTag
    )
{
    NTSTATUS status;
    KInstrumentedComponent::SPtr ic;

    ic = _new(AllocationTag, Allocator) KInstrumentedComponent();
    if (ic == nullptr)
    {
        return(STATUS_INSUFFICIENT_RESOURCES);
    }

    status = ic->Status();
    if (! NT_SUCCESS(status))
    {
        return(status);
    }

    IC = std::move(ic);
    return(STATUS_SUCCESS); 
}



KInstrumentedComponent::~KInstrumentedComponent()
{
}

KInstrumentedComponent::KInstrumentedComponent(
    )
{
    SetConstructorStatus(SetComponentName(L"Unspecified"));
    SetReportFrequency(MAXULONGLONG);
    Reset();
    StartSampling();
}

namespace
{
    template<class... Ids>
    NTSTATUS component_name(std::string& result, std::wstring_view prefix, Ids... ids)
    {
        try
        {
            auto name = Utf16To8(prefix);
            for (auto id : std::array<GUID, sizeof...(Ids)>{ids...})
            {
                auto text = opensf::guid_text::format<opensf::guid_text::layout::braced>(id);
                std::format_to(std::back_inserter(name), ":{}", std::string_view(text.data(), text.size()));
            }
            result = std::move(name);
            return STATUS_SUCCESS;
        }
        catch (const std::bad_alloc&) { return STATUS_INSUFFICIENT_RESOURCES; }
        catch (const std::range_error&) { return STATUS_INVALID_PARAMETER; }
    }
}

NTSTATUS KInstrumentedComponent::SetComponentName(std::wstring_view component)
{
    return component_name(_ComponentName, component);
}

NTSTATUS KInstrumentedComponent::SetComponentName(std::wstring_view prefix, GUID id)
{
    return component_name(_ComponentName, prefix, id);
}

NTSTATUS KInstrumentedComponent::SetComponentName(std::wstring_view prefix, GUID first, GUID second)
{
    return component_name(_ComponentName, prefix, first, second);
}
