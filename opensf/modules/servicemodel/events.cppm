module;

#include <cstdint>
#include "ServiceModel/EventTypes.h"

export module opensf.servicemodel.events;
import std;
import opensf.common.com;

// Clang may select this fragment's delayed COM copy constructor in settings importers.
template Common::ComPointer<IUnknown>::ComPointer(Common::ComPointer<IUnknown> const &) noexcept;

// Parse each trace writer arity here, before Clang delays its body in importers.
template void Common::TraceEventWriter<std::wstring>::operator()(std::wstring const &) const;
template void Common::TraceEventWriter<std::uint16_t, std::wstring>::operator()(
    std::uint16_t const &, std::wstring const &) const;
template void Common::TraceEventWriter<std::uint16_t, std::wstring, std::wstring>::operator()(
    std::uint16_t const &, std::wstring const &, std::wstring const &) const;
template void Common::TraceEventWriter<std::uint16_t, std::wstring, std::wstring, std::wstring>::operator()(
    std::uint16_t const &, std::wstring const &, std::wstring const &, std::wstring const &) const;
template void Common::TraceEventWriter<std::uint16_t, std::wstring, std::uint64_t, std::uint64_t, std::wstring>::operator()(
    std::uint16_t const &, std::wstring const &, std::uint64_t const &, std::uint64_t const &, std::wstring const &) const;
template void Common::TraceEventWriter<std::uint16_t, std::wstring, std::uint64_t, std::uint64_t, std::uint64_t, std::wstring>::operator()(
    std::uint16_t const &, std::wstring const &, std::uint64_t const &, std::uint64_t const &, std::uint64_t const &, std::wstring const &) const;
template void Common::TraceEventWriter<std::uint16_t, std::wstring, std::uint64_t, std::uint64_t, std::uint64_t, std::wstring, ServiceModel::HealthEvaluationBase>::operator()(
    std::uint16_t const &, std::wstring const &, std::uint64_t const &, std::uint64_t const &, std::uint64_t const &, std::wstring const &,
    ServiceModel::HealthEvaluationBase const &) const;
template void Common::TraceEventWriter<std::uint16_t, Reliability::ServiceDescription, int, std::int64_t, std::wstring,
    std::int64_t, std::int64_t, std::wstring>::operator()(std::uint16_t const &, Reliability::ServiceDescription const &,
    int const &, std::int64_t const &, std::wstring const &, std::int64_t const &, std::int64_t const &, std::wstring const &) const;
template void Common::TraceEventWriter<std::uint16_t, std::wstring, std::wstring, std::wstring, std::wstring,
    ServiceModel::ServicePackageActivationMode::Trace, ServiceModel::ServicePackageVersionInstance,
    std::int32_t, std::int32_t, std::int32_t, std::wstring>::operator()(std::uint16_t const &, std::wstring const &, std::wstring const &,
    std::wstring const &, std::wstring const &, ServiceModel::ServicePackageActivationMode::Trace const &,
    ServiceModel::ServicePackageVersionInstance const &, std::int32_t const &, std::int32_t const &, std::int32_t const &, std::wstring const &) const;
template void Common::TraceEventWriter<std::uint16_t, std::wstring, std::wstring, int, Common::TimeSpan,
    FABRIC_SEQUENCE_NUMBER, Common::DateTime, std::wstring, Common::DateTime, bool, bool,
    Common::DateTime, Common::DateTime, Common::DateTime>::operator()(
    std::uint16_t const &, std::wstring const &, std::wstring const &, int const &, Common::TimeSpan const &,
    FABRIC_SEQUENCE_NUMBER const &, Common::DateTime const &, std::wstring const &, Common::DateTime const &,
    bool const &, bool const &, Common::DateTime const &, Common::DateTime const &, Common::DateTime const &) const;

export namespace ServiceModel
{
    using ::ServiceModel::ServiceModelEventSource;
}
