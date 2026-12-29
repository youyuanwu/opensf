#pragma once

#include <cstdint>

namespace Common { struct Guid; }

namespace Data::LoggingReplicator::LogObjectTrace
{
    void Ctor(Common::Guid const & partition, std::int64_t replica, wchar_t const * name, void const * object);
    void Dtor(Common::Guid const & partition, std::int64_t replica, wchar_t const * name, void const * object);
}
