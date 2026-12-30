// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <map>
#include <string>
#include "Common/TextTraceWriter.h"
#include "Common/TraceTaskCodes.h"
#include "ServiceGroup.InternalPublic.h"

namespace ServiceGroup
{
    //
    // Class implementing the service factory for a stateless service group.
    //
    class CStatelessServiceGroupFactory : 
        public IFabricStatelessServiceFactory, 
        public IFabricServiceGroupFactory, 
        private Common::ComUnknownBase,
        public Common::TextTraceComponent<Common::TraceTaskCodes::ServiceGroupStateless>
    {
        DENY_COPY(CStatelessServiceGroupFactory)
        
    public:
        //
        // Constructor/Destructor.
        //
        CStatelessServiceGroupFactory();
        virtual ~CStatelessServiceGroupFactory();

        BEGIN_COM_INTERFACE_LIST(CStatelessServiceGroupFactory) 
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricStatelessServiceFactory) 
            COM_INTERFACE_ITEM(IID_IFabricStatelessServiceFactory, IFabricStatelessServiceFactory)  
            COM_INTERFACE_ITEM(IID_IFabricServiceGroupFactory, IFabricServiceGroupFactory) 
            COM_INTERFACE_ITEM(IID_InternalStatelessServiceGroupFactory, IFabricStatelessServiceFactory)  
        END_COM_INTERFACE_LIST()

        //
        // IFabricStatelessServiceFactory methods.
        //
        STDMETHOD(CreateInstance)(
            /* [in] */ LPCWSTR serviceType,
            /* [in] */ LPCWSTR serviceName,
            /* [in] */ ULONG initializationDataLength,
            /* [in] */ const byte * initializationData,
            /* [in] */ FABRIC_PARTITION_ID partitionId,
            /* [in] */ FABRIC_INSTANCE_ID instanceId,
            /* [out] */ IFabricStatelessServiceInstance** serviceInstance
            );
        //
        // Initialize.
        //
        HRESULT FinalConstruct(/* [in] */ const std::map<std::wstring, IFabricStatelessServiceFactory*>& statelessServiceFactories);

    protected:
        //
        // Map of service types to class factories.
        //
        std::map<std::wstring, IFabricStatelessServiceFactory*> statelessServiceFactories_;
    };
}
