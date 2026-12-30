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
            IFabricStatelessServicePartition* partition,
            IFabricAsyncOperationCallback* callback,
            IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndOpen)(
            IFabricAsyncOperationContext* context,
            IFabricStringResult** serviceEndpoint
            );
        STDMETHOD(BeginClose)(
            IFabricAsyncOperationCallback* callback,
            IFabricAsyncOperationContext** context
            );
        STDMETHOD(EndClose)(IFabricAsyncOperationContext* context);
        STDMETHOD_(void, Abort)();
        //
        // IFabricStatelessServicePartition methods.
        //
        STDMETHOD(GetPartitionInfo)(const FABRIC_SERVICE_PARTITION_INFORMATION** bufferedValue);
        STDMETHOD(ReportLoad)(ULONG metricCount, const FABRIC_LOAD_METRIC* metrics);
        STDMETHOD(ReportFault)(FABRIC_FAULT_TYPE faultType);
        //
        // IFabricStatelessServicePartition1 methods
        //
        STDMETHOD(ReportMoveCost)(FABRIC_MOVE_COST moveCost);
        //
        // IFabricStatelessServicePartition2 methods
        //
        STDMETHOD(ReportInstanceHealth)(const FABRIC_HEALTH_INFORMATION* healthInformation);
        STDMETHOD(ReportPartitionHealth)(const FABRIC_HEALTH_INFORMATION* healthInformation);
        //
        // IFabricStatefulServicePartition3 methods.
        //
        STDMETHOD(ReportInstanceHealth2)(const FABRIC_HEALTH_INFORMATION* healthInformation, const FABRIC_HEALTH_REPORT_SEND_OPTIONS *sendOptions);
        STDMETHOD(ReportPartitionHealth2)(const FABRIC_HEALTH_INFORMATION* healthInformation, const FABRIC_HEALTH_REPORT_SEND_OPTIONS *sendOptions);
        //
        // IFabricServiceGroupPartition methods.
        //
        STDMETHOD(ResolveMember)(
            FABRIC_URI name,
            REFIID riid,
            void ** member);
        //
        // IServiceGroupReport methods.
        //
        STDMETHOD(ReportLoad)(FABRIC_PARTITION_ID partitionId, ULONG metricCount, const FABRIC_LOAD_METRIC* metrics);
        STDMETHOD(ReportFault)(FABRIC_PARTITION_ID partitionId, FABRIC_FAULT_TYPE faultType);
        STDMETHOD(ReportMoveCost)(FABRIC_PARTITION_ID partitionId, FABRIC_MOVE_COST moveCost);
        //
        // Initialize/Cleanup of the service group. Overriden from base class.
        //
        STDMETHOD(FinalConstruct)(
            ServiceModel::CServiceGroupDescription* serviceGroupActivationInfo,
            const std::map<std::wstring, IFabricStatelessServiceFactory*>& statelessServiceFactories
            );
        STDMETHOD(FinalDestruct)(void);
    
    protected:
        //
        // Helper methods.
        //
        STDMETHOD(DoOpen)(
            IFabricAsyncOperationCallback* callback,
            IFabricAsyncOperationContext** context
            );
        STDMETHOD(DoClose)(
            IFabricAsyncOperationCallback* callback,
            IFabricAsyncOperationContext** context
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

