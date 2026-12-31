// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <map>
#include "Common/RwLock.h"
#include "Transport/TransportFwd.h"

export module opensf.transport.memory;
import std;

export namespace Transport
{
    IDatagramTransportSPtr CreateMemoryTransport(std::wstring const & address, std::wstring const & id);
}

namespace Transport
{
    class TransportTable
    {
    public:
        TransportTable();

        ~TransportTable();

        void Add(std::wstring const & name, std::weak_ptr<IDatagramTransport> const & item);

        bool Contains(std::wstring const & name);

        bool Remove(std::wstring const & name);

        bool TryGet(std::wstring const & name, std::weak_ptr<IDatagramTransport> & item);

        size_t Count()
        {
            return this->transportTable_.size();
        }

    private:
        using TransportLookupTable = std::map<std::wstring, std::weak_ptr<IDatagramTransport>>;
        TransportLookupTable transportTable_;
        Common::ExclusiveLock transportTableLock_;
    };
}
