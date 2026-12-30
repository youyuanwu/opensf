// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "ServiceGroup.ServiceBase.h"

namespace ServiceModel { class CServiceGroupDescription; }

namespace ServiceGroup
{
    class CStatelessServiceUnit;

    //
    // Class implementing a service group made of all stateless services.
    //
    class CStatelessServiceGroup : 
        public IFabricStatelessServicePartition3,
        public IFabricStatelessServiceInstance, 
        public IFabricServiceGroupPartition,
        public CBaseServiceGroup
    {
        DENY_COPY(CStatelessServiceGroup)
    
    public:
        //
        // Constructor/Destructor.
        //
        CStatelessServiceGroup(FABRIC_INSTANCE_ID instanceId);
        virtual ~CStatelessServiceGroup(void);
    
        BEGIN_COM_INTERFACE_LIST(CStatelessServiceGroup)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricStatelessServicePartition)
            COM_INTERFACE_ITEM(IID_IFabricStatelessServicePartition, IFabricStatelessServicePartition)
            COM_INTERFACE_ITEM(IID_IFabricStatelessServiceInstance, IFabricStatelessServiceInstance)
            COM_INTERFACE_ITEM(IID_IFabricServiceGroupPartition, IFabricServiceGroupPartition)
            COM_INTERFACE_ITEM(IID_IServiceGroupReport, IServiceGroupReport)
            COM_INTERFACE_ITEM(IID_IFabricStatelessServicePartition1, IFabricStatelessServicePartition1)
            COM_INTERFACE_ITEM(IID_IFabricStatelessServicePartition2, IFabricStatelessServicePartition2)
            COM_INTERFACE_ITEM(IID_IFabricStatelessServicePartition3, IFabricStatelessServicePartition3)
        END_COM_INTERFACE_LIST()
        //
        // IFabricStatelessServiceInstance methods.
        //
        STDMETHOD(BeginOpen)(
            /* [in] */ IFabricStatelessServicePartition* partition,
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndOpen)(
            /* [in] */ IFabricAsyncOperationContext* context,
            /* [out] */ IFabricStringResult** serviceEndpoint
            );
        STDMETHOD(BeginClose)(
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndClose)(/* [in] */ IFabricAsyncOperationContext* context);
        STDMETHOD_(void, Abort)();
        //
        // IFabricStatelessServicePartition methods.
        //
        STDMETHOD(GetPartitionInfo)(/* [out] */ const FABRIC_SERVICE_PARTITION_INFORMATION** bufferedValue);
        STDMETHOD(ReportLoad)(/* [in] */ ULONG metricCount, /* [in] */ const FABRIC_LOAD_METRIC* metrics);
        STDMETHOD(ReportFault)(/* [in] */ FABRIC_FAULT_TYPE faultType);
        //
        // IFabricStatelessServicePartition1 methods
        //
        STDMETHOD(ReportMoveCost)(/* [in] */ FABRIC_MOVE_COST moveCost);
        //
        // IFabricStatelessServicePartition2 methods
        //
        STDMETHOD(ReportInstanceHealth)(/* [in] */ const FABRIC_HEALTH_INFORMATION* healthInformation);
        STDMETHOD(ReportPartitionHealth)(/* [in] */ const FABRIC_HEALTH_INFORMATION* healthInformation);
        //
        // IFabricStatefulServicePartition3 methods.
        //
        STDMETHOD(ReportInstanceHealth2)(const FABRIC_HEALTH_INFORMATION* healthInformation, const FABRIC_HEALTH_REPORT_SEND_OPTIONS *sendOptions);
        STDMETHOD(ReportPartitionHealth2)(const FABRIC_HEALTH_INFORMATION* healthInformation, const FABRIC_HEALTH_REPORT_SEND_OPTIONS *sendOptions);
        //
        // IFabricServiceGroupPartition methods.
        //
        STDMETHOD(ResolveMember)(
            /* [in] */ FABRIC_URI name,
            /* [in] */ REFIID riid,
            /* [out] */ void ** member);
        //
        // IServiceGroupReport methods.
        //
        STDMETHOD(ReportLoad)(/* [in] */ FABRIC_PARTITION_ID partitionId, /* [in] */ ULONG metricCount, /* [in] */ const FABRIC_LOAD_METRIC* metrics);
        STDMETHOD(ReportFault)(/* [in] */ FABRIC_PARTITION_ID partitionId, /* [in] */ FABRIC_FAULT_TYPE faultType);
        STDMETHOD(ReportMoveCost)(/* [in] */ FABRIC_PARTITION_ID partitionId, /* [in] */ FABRIC_MOVE_COST moveCost);
        //
        // Initialize/Cleanup of the service group. Overriden from base class.
        //
        STDMETHOD(FinalConstruct)(
            /* [in] */ ServiceModel::CServiceGroupDescription* serviceGroupActivationInfo,
            /* [in] */ const std::map<std::wstring, IFabricStatelessServiceFactory*>& statelessServiceFactories
            );
        STDMETHOD(FinalDestruct)(void);
    
    protected:
        //
        // Helper methods.
        //
        STDMETHOD(DoOpen)(
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        STDMETHOD(DoClose)(
            /* [in] */ IFabricAsyncOperationCallback* callback,
            /* [out] */ IFabricAsyncOperationContext** context
            );
        void FixUpFailedOpen(void);
    
    private:
        //
        // Instance id of this stateless service group. System provided.
        //
        FABRIC_INSTANCE_ID instanceId_;
        //
        // Simulated partition to stateless service unit map.
        //
        std::map<Common::Guid, CStatelessServiceUnit*> innerStatelessServiceUnits_;
        //
        // Common typedefs.
        //
        typedef std::pair<Common::Guid, CStatelessServiceUnit*> PartitionId_StatelessServiceUnit_Pair;
        typedef std::map<Common::Guid, CStatelessServiceUnit*>::iterator  PartitionId_StatelessServiceUnit_Iterator;
        typedef std::pair<PartitionId_StatelessServiceUnit_Iterator, bool> PartitionId_StatelessServiceUnit_Insert;
        //
        // The stateless service partition. System provided.
        //
        IFabricStatelessServicePartition3* outerStatelessServicePartition_;
    };
}

