module;

#include "Common/ComPointer.h"
#include "ServiceModel/EventTypes.h"

export module opensf.servicemodel.events;

// Clang may select this fragment's delayed COM copy constructor in settings importers.
template Common::ComPointer<IUnknown>::ComPointer(Common::ComPointer<IUnknown> const &) noexcept;

// Parse each trace writer arity here, before Clang delays its body in importers.
template void Common::TraceEventWriter<std::wstring>::operator()(std::wstring const &) const;
template void Common::TraceEventWriter<uint16, std::wstring>::operator()(
    uint16 const &, std::wstring const &) const;
template void Common::TraceEventWriter<uint16, std::wstring, std::wstring>::operator()(
    uint16 const &, std::wstring const &, std::wstring const &) const;
template void Common::TraceEventWriter<uint16, std::wstring, std::wstring, std::wstring>::operator()(
    uint16 const &, std::wstring const &, std::wstring const &, std::wstring const &) const;
template void Common::TraceEventWriter<uint16, std::wstring, uint64, uint64, std::wstring>::operator()(
    uint16 const &, std::wstring const &, uint64 const &, uint64 const &, std::wstring const &) const;
template void Common::TraceEventWriter<uint16, std::wstring, uint64, uint64, uint64, std::wstring>::operator()(
    uint16 const &, std::wstring const &, uint64 const &, uint64 const &, uint64 const &, std::wstring const &) const;
template void Common::TraceEventWriter<uint16, std::wstring, uint64, uint64, uint64, std::wstring, ServiceModel::HealthEvaluationBase>::operator()(
    uint16 const &, std::wstring const &, uint64 const &, uint64 const &, uint64 const &, std::wstring const &,
    ServiceModel::HealthEvaluationBase const &) const;
template void Common::TraceEventWriter<uint16, Reliability::ServiceDescription, int, int64, std::wstring,
    int64, int64, std::wstring>::operator()(uint16 const &, Reliability::ServiceDescription const &,
    int const &, int64 const &, std::wstring const &, int64 const &, int64 const &, std::wstring const &) const;
template void Common::TraceEventWriter<uint16, std::wstring, std::wstring, std::wstring, std::wstring,
    ServiceModel::ServicePackageActivationMode::Trace, ServiceModel::ServicePackageVersionInstance,
    int32, int32, int32, std::wstring>::operator()(uint16 const &, std::wstring const &, std::wstring const &,
    std::wstring const &, std::wstring const &, ServiceModel::ServicePackageActivationMode::Trace const &,
    ServiceModel::ServicePackageVersionInstance const &, int32 const &, int32 const &, int32 const &, std::wstring const &) const;
template void Common::TraceEventWriter<uint16, std::wstring, std::wstring, int, Common::TimeSpan,
    FABRIC_SEQUENCE_NUMBER, Common::DateTime, std::wstring, Common::DateTime, bool, bool,
    Common::DateTime, Common::DateTime, Common::DateTime>::operator()(
    uint16 const &, std::wstring const &, std::wstring const &, int const &, Common::TimeSpan const &,
    FABRIC_SEQUENCE_NUMBER const &, Common::DateTime const &, std::wstring const &, Common::DateTime const &,
    bool const &, bool const &, Common::DateTime const &, Common::DateTime const &, Common::DateTime const &) const;

export namespace ServiceModel
{
    using ::ServiceModel::ServiceModelEventSource;
}
