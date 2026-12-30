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
    // Class implementing the service factory for a stateful service group.
    //
    class CStatefulServiceGroupFactory : 
        public IFabricStatefulServiceFactory,
        public IFabricServiceGroupFactory, 
        private Common::ComUnknownBase, 
        public Common::TextTraceComponent<Common::TraceTaskCodes::ServiceGroupStateful>
    {
        DENY_COPY(CStatefulServiceGroupFactory)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatefulServiceGroupFactory();
        virtual ~CStatefulServiceGroupFactory();

        BEGIN_COM_INTERFACE_LIST(CStatefulServiceGroupFactory) 
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricStatefulServiceFactory) 
            COM_INTERFACE_ITEM(IID_IFabricStatefulServiceFactory, IFabricStatefulServiceFactory)  
            COM_INTERFACE_ITEM(IID_IFabricServiceGroupFactory, IFabricServiceGroupFactory) 
            COM_INTERFACE_ITEM(IID_InternalIStatefulServiceGroupFactory, IFabricStatefulServiceFactory)  
        END_COM_INTERFACE_LIST()

        //
        //  IFabricStatefulServiceFactory methods.
        //
        STDMETHOD(CreateReplica)(
            /* [in] */ LPCWSTR serviceType,
            /* [in] */ LPCWSTR serviceName,
            /* [in] */ ULONG initializationDataLength,
            /* [in] */ const byte* initializationData,
            /* [in] */ FABRIC_PARTITION_ID partitionId,
            /* [in] */ FABRIC_REPLICA_ID replicaId,
            /* [out] */ IFabricStatefulServiceReplica** serviceReplica
            );
        //
        // Initialize.
        //
        HRESULT FinalConstruct(
            /* [in] */ const std::map<std::wstring, IFabricStatefulServiceFactory*>& statefulServiceFactories,
            /* [in] */ const std::map<std::wstring, IFabricStatelessServiceFactory*>& statelessServiceFactories,
            /* [in] */ IFabricCodePackageActivationContext * activationContext
            );

    protected:
        //
        // Map of service types to class factories.
        //
        std::map<std::wstring, IFabricStatefulServiceFactory*> statefulServiceFactories_;
        std::map<std::wstring, IFabricStatelessServiceFactory*> statelessServiceFactories_;

        IFabricCodePackageActivationContext * activationContext_;
    };
}
