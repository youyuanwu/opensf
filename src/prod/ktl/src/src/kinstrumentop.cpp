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

module opensf.ktl.instrumentation;
import std;
import opensf.ktl.trace;
import opensf.ktl.utf;

KInstrumentedOperation::~KInstrumentedOperation() = default;
KInstrumentedOperation::KInstrumentedOperation() = default;

KInstrumentedOperation::KInstrumentedOperation(
    /* [in] */ KInstrumentedComponent& InstrumentedComponent
    )
{
    _InstrumentedComponent = &InstrumentedComponent; 
}


ktl::StatusCode KInstrumentedComponent::Create(
    /* [out] */ KInstrumentedComponent::SPtr& IC,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    ktl::StatusCode status;
    KInstrumentedComponent::SPtr ic;

    ic = new (AllocationTag, Allocator) KInstrumentedComponent();
    if (ic == nullptr)
    {
        return(ktl::status::insufficient_resources);
    }

    status = ic->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    IC = std::move(ic);
    return(ktl::status::success);
}



KInstrumentedComponent::~KInstrumentedComponent()
{
}

KInstrumentedComponent::KInstrumentedComponent(
    )
{
    SetConstructorStatus(SetComponentName(L"Unspecified"));
    SetReportFrequency(std::numeric_limits<std::uint64_t>::max());
    Reset();
    StartSampling();
}

void KInstrumentedComponent::Report()
{
    KDbgPrintfInformational("%s: %d Operations, %lld Total Size, %lld Min Size, %lld Max Size, "
        "%lld Total ms, %lld Min ms, %lld Max ms, %lld Between Total ms, %lld Between Min ms, %lld Between Max ms",
        _ComponentName.c_str(), _OperationCount.load(),
        static_cast<long long>(_OperationTotalSize.load()),
        static_cast<long long>(_OperationMinSize),
        static_cast<long long>(_OperationMaxSize),
        static_cast<long long>(_OperationTotalTime.load()),
        static_cast<long long>(_OperationMinTime),
        static_cast<long long>(_OperationMaxTime),
        static_cast<long long>(_BetweenOperationTotalTime.load()),
        static_cast<long long>(_BetweenOperationMinTime),
        static_cast<long long>(_BetweenOperationMaxTime));
    _LastReportTime = Clock::now();
}

namespace
{
    template<class... Ids>
    ktl::StatusCode component_name(std::string& result, std::wstring_view prefix, Ids... ids)
    {
        try
        {
            auto name = Utf16To8(prefix);
            for (auto id : std::array<opensf::guid, sizeof...(Ids)>{ids...})
            {
                auto text = opensf::guid_text::format<opensf::guid_text::layout::braced>(id);
                std::format_to(std::back_inserter(name), ":{}", std::string_view(text.data(), text.size()));
            }
            result = std::move(name);
            return ktl::status::success;
        }
        catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }
        catch (const std::range_error&) { return ktl::status::invalid_parameter; }
    }
}

ktl::StatusCode KInstrumentedComponent::SetComponentName(/* [in] */ std::wstring_view component)
{
    return component_name(_ComponentName, component);
}

ktl::StatusCode KInstrumentedComponent::SetComponentName(/* [in] */ std::wstring_view prefix, /* [in] */ opensf::guid id)
{
    return component_name(_ComponentName, prefix, id);
}

ktl::StatusCode KInstrumentedComponent::SetComponentName(/* [in] */ std::wstring_view prefix, /* [in] */ opensf::guid first, /* [in] */ opensf::guid second)
{
    return component_name(_ComponentName, prefix, first, second);
}
