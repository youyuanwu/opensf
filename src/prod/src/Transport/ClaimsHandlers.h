#pragma once

#include <functional>
#include <string>
#include "Transport/TransportFwd.h"

namespace Transport
{
    class ClaimsRetrievalMetadata;
    using ClaimsRetrievalMetadataSPtr = std::shared_ptr<ClaimsRetrievalMetadata>;

    using ClaimsHandler = std::function<void(std::wstring const & claims, SecurityContextSPtr const & context)>;
    using ClaimsRetrievalHandler = std::function<void(ClaimsRetrievalMetadataSPtr const & metadata, SecurityContextSPtr const & context)>;
}
