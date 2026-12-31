// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "PrimaryTypes.h"
#include <cstdint>
#include "Common/Random.h"
#include "TransportTypes.h"
#include "ComTestStateProvider.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace ReplicationUnitTest
{
    using namespace Common;
    using namespace Reliability::ReplicationComponent;

    static StringLiteral const TestReplicaManagerSource("ReplicaManagerSourceTest");

    typedef std::shared_ptr<REConfig> REConfigSPtr;
    class ReplicaManagerWrapper;
    typedef std::pair<FABRIC_REPLICA_ID, FABRIC_SEQUENCE_NUMBER> UpdateConfigEntry;
    typedef std::map<FABRIC_REPLICA_ID, FABRIC_SEQUENCE_NUMBER> UpdateConfigMap;

    class TestReplicaManager
    {
    protected:
        TestReplicaManager() { expect(Setup()) << fatal; }
        bool Setup();
                
    };

    static FABRIC_EPOCH const ReplicaManagerEpoch = {120, 37643, NULL};
    class ReplicaManagerWrapper : public ComponentRoot
    {
    public:
        ReplicaManagerWrapper() :
            ComponentRoot(),
            guid_(Guid::NewGuid()),
            oldConfig_(CreateGenericConfig()),
            perfCounters_(),
            endpointUniqueId_(guid_, 1),
            transport_(CreateTransport(oldConfig_)),
            stateProvider_(ComTestStateProvider::GetProvider(1, -1, GetRoot())),
            replicaManagerSPtr_()
        {
        }
     
        ~ReplicaManagerWrapper() 
        {
        }

        void CreateAndOpenReplicaManager()
        {
            perfCounters_ = REPerformanceCounters::CreateInstance(PartitionId,1);
            IReplicatorHealthClientSPtr temp;
            ApiMonitoringWrapperSPtr temp2;
            config_ = REInternalSettings::Create(nullptr,oldConfig_),
            replicaManagerSPtr_ = std::shared_ptr<ReplicaManager>(new ReplicaManager(
                config_,
                false,
                perfCounters_,
                1, /* ReplicaId*/
                false, /* requireserviceACK */
                endpointUniqueId_, 
                transport_,
                0, /* initialProgress */
                ReplicaManagerEpoch, 
                stateProvider_,
                partition_,
                temp,
                temp2,
                PartitionId));
            expect(replicaManagerSPtr_->Open().IsSuccess()) << "Replica manager opened" << fatal;
        }

        void CloseReplicaManager()
        {
            expect(replicaManagerSPtr_->Close(false).IsSuccess()) << "Replica manager closed" << fatal;
        }

        void UpdateConfiguration(
            std::wstring const & previousReplicasDescription,
            std::wstring const & currentReplicasDescription);

        void UpdateConfiguration(
            std::wstring const & previousReplicasDescription,
            ULONG previousQuorum,
            std::wstring const & currentReplicasDescription,
            ULONG currentQuorum);

        void UpdateConfiguration(
            std::wstring const & replicasDescription,
            ULONG quorum);

        void UpdateConfiguration(
            std::wstring const & replicasDescription);

        void CheckState(
            std::wstring const & expectedActiveReplicas,
            std::wstring const & expectedPreviousActiveReplicas,
            std::wstring const & expectedIdleReplicas,
            bool expectedQuorumAchieved,
            FABRIC_SEQUENCE_NUMBER expectedCommittedLSN,
            FABRIC_SEQUENCE_NUMBER expectedCompletedLSN);

        void AddIdles(std::wstring const & idleReplica);

    private:
        static REConfigSPtr CreateGenericConfig();
        static ReplicationTransportSPtr CreateTransport(REConfigSPtr const & config);
        static void AddIncarnationIdIfNecessary(std::wstring & replica);

        class DummyRoot : public Common::ComponentRoot
        {
        public:
            ~DummyRoot() {}
        };
        static Common::ComponentRoot const & GetRoot();
        static bool CompareStrings(std::wstring const & s1, std::wstring const & s2, bool doVerify);

        void GenerateActiveReplicas(
            std::wstring const & replicasDescription,
            /* [out] */ std::size_t & replicaCount,
            /* [out] */ std::vector<ReplicaInformation> & replicas);

        void UpdateConfiguration(
            ReplicaInformationVector const & previousActiveReplicas,
            ULONG previousQuorum,
            ReplicaInformationVector const & currentActiveReplicas,
            ULONG currentQuorum);

        static std::wstring PartitionId;

        Guid guid_;
        REConfigSPtr oldConfig_;
        REInternalSettingsSPtr config_;
        REPerformanceCountersSPtr perfCounters_;
        ReplicationEndpointId endpointUniqueId_;
        ReplicationTransportSPtr transport_; 
        ComProxyStateProvider stateProvider_;
        std::shared_ptr<ReplicaManager> replicaManagerSPtr_;
        ComProxyStatefulServicePartition partition_;
    };

    std::wstring ReplicaManagerWrapper::PartitionId(Common::Guid::NewGuid().ToString());

    /***********************************
    * TestReplicaManager methods
    **********************************/
    namespace TestReplicaManagerSuite
    {
    struct Cases : TestReplicaManager
    {
        void TestUpdateConfigurationWithQuorumIgnorePreviousConfig();
        void TestUpdateConfigurationNoQuorumIgnorePreviousConfig();
        void TestUpdateConfigurationWithQuorumWithPreviousConfig();
        void TestUpdateConfigurationNoQuorumWithPreviousConfig();
        void TestUpdateConfigurationWithSToIReadyIdleReplica1();
        void TestUpdateConfigurationWithSToIReadyIdleReplica2();
        void TestUpdateConfigurationWithPrimaryAbsentInPC();
    };

    void Cases::TestUpdateConfigurationWithQuorumIgnorePreviousConfig()
    {
        // UpdateConfiguration params: 
        //      - current active replicas and quorum
        //      - previous active replicas and quorum
        //      - expected committed LSN
        //      - expected completed LSN

        // Test with default quorum, ignoring the previous config entry
        ReplicaManagerWrapper wrapper;
        wrapper.CreateAndOpenReplicaManager();

        std::wstring cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-100:2";
        std::this_thread::sleep_for(std::chrono::milliseconds(1222));

        std::wstring ccState = L"100:2";
        wrapper.UpdateConfiguration(cc);
        wrapper.CheckState(ccState, L"", L"", true /*quorumAchieved*/, 2, 2);

        // Quorum = 3/2 + 1 = 2
        // We need just one ACK from an active replica, so expected committed is 6
        cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-200:5;27f0e7b6-8caf-4f30-9f49-193fd31ee870-201:6";
        ccState = L"200:5;201:6";
        wrapper.UpdateConfiguration(cc);
        wrapper.CheckState(ccState, L"", L"", true /*quorumAchieved*/, 6, 5);

        cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-300:2;27f0e7b6-8caf-4f30-9f49-193fd31ee870-301:3;27f0e7b6-8caf-4f30-9f49-193fd31ee870-302:5";
        ccState = L"300:2;301:3;302:5";

        wrapper.UpdateConfiguration(cc);
        wrapper.CheckState(ccState, L"", L"", true /*quorumAchieved*/, 3, 2);

        // Quorum = 6/2 + 1 = 4
        cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-300:2;27f0e7b6-8caf-4f30-9f49-193fd31ee870-401:3;27f0e7b6-8caf-4f30-9f49-193fd31ee870-402:4;27f0e7b6-8caf-4f30-9f49-193fd31ee870-403:4;27f0e7b6-8caf-4f30-9f49-193fd31ee870-302:5";
        ccState = L"300:2;401:3;402:4;403:4;302:5";

        wrapper.UpdateConfiguration(cc);
        wrapper.CheckState(ccState, L"", L"", true /*quorumAchieved*/, 4, 2);

        // {2, 3, 3, 4, 6, 10}; Quorum = 7/2 + 1 = 4
        cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-400:2;27f0e7b6-8caf-4f30-9f49-193fd31ee870-401:3;27f0e7b6-8caf-4f30-9f49-193fd31ee870-502:3;27f0e7b6-8caf-4f30-9f49-193fd31ee870-503:4;27f0e7b6-8caf-4f30-9f49-193fd31ee870-504:6;27f0e7b6-8caf-4f30-9f49-193fd31ee870-505:10";
        ccState = L"400:2;401:3;502:3;503:4;504:6;505:10";

        wrapper.UpdateConfiguration(cc);
        wrapper.CheckState(ccState, L"", L"", true /*quorumAchieved*/, 4, 2);
        wrapper.CloseReplicaManager();
    }

    void Cases::TestUpdateConfigurationNoQuorumIgnorePreviousConfig()
    {
        ReplicaManagerWrapper wrapper;
        wrapper.CreateAndOpenReplicaManager();
        // Test quorum higher than expected per number of replicas
        // {1, 4, 7, 8, 9, 11};  expected Quorum = 7/2 + 1 = 4; forced quorum 5
        std::wstring cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-100:1;27f0e7b6-8caf-4f30-9f49-193fd31ee870-101:4;27f0e7b6-8caf-4f30-9f49-193fd31ee870-102:7;27f0e7b6-8caf-4f30-9f49-193fd31ee870-103:8;27f0e7b6-8caf-4f30-9f49-193fd31ee870-104:9;27f0e7b6-8caf-4f30-9f49-193fd31ee870-105:11";
        std::wstring ccState = L"100:1;101:4;102:7;103:8;104:9;105:11";
        wrapper.UpdateConfiguration(cc, 5);
        wrapper.CheckState(ccState, L"", L"", true /*quorumAchieved*/, 7, 1);

        // {3, 6, 6, 8, 19}; expected Quorum = 6/2 + 1 = 4
        cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-200:3;27f0e7b6-8caf-4f30-9f49-193fd31ee870-201:6;27f0e7b6-8caf-4f30-9f49-193fd31ee870-202:6;27f0e7b6-8caf-4f30-9f49-193fd31ee870-203:8;27f0e7b6-8caf-4f30-9f49-193fd31ee870-204:19";
        ccState = L"200:3;201:6;202:6;203:8;204:19";
        wrapper.UpdateConfiguration(cc, 7);
        wrapper.CheckState(ccState, L"", L"", false /*quorumAchieved*/, 0, 0);

        wrapper.UpdateConfiguration(L"", 2);
        wrapper.CheckState(L"", L"", L"", false /*quorumAchieved*/, 0, 0);
        wrapper.CloseReplicaManager();
    }

    void Cases::TestUpdateConfigurationWithQuorumWithPreviousConfig()
    {
        ReplicaManagerWrapper wrapper;
        wrapper.CreateAndOpenReplicaManager();

        wrapper.AddIdles(L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-200:4;27f0e7b6-8caf-4f30-9f49-193fd31ee870-300:3");
        wrapper.CheckState(L"", L"", L"200:4;300:3;", true /*quorumAchieved*/, -1, 3);

        // PC: 100, 101, 200
        // CC: 200, 300, 400
        std::wstring pc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-100:3;27f0e7b6-8caf-4f30-9f49-193fd31ee870-101:1;27f0e7b6-8caf-4f30-9f49-193fd31ee870-200:4";
        std::wstring pcState = L"100:3;101:1;200:4";
        std::wstring cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-200:4;27f0e7b6-8caf-4f30-9f49-193fd31ee870-300:3;27f0e7b6-8caf-4f30-9f49-193fd31ee870-400:5";
        std::wstring ccState = L"200:4;300:3;400:5";

        wrapper.UpdateConfiguration(pc, cc);
        wrapper.CheckState(ccState, pcState, L"", true /*quorumAchieved*/, 3, 1);
        // 100 should be closed
        wrapper.UpdateConfiguration(cc);
        wrapper.CheckState(ccState, L"", L"", true /*quorumAchieved*/, 4, 3);

        // PC: 300, 400 (200 is removed, so it should be closed)
        // CC: 400, 500, 600
        pc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-300:3;27f0e7b6-8caf-4f30-9f49-193fd31ee870-400:5";
        cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-400:5;27f0e7b6-8caf-4f30-9f49-193fd31ee870-500:7;27f0e7b6-8caf-4f30-9f49-193fd31ee870-600:4";
        pcState = L"300:3;400:5";
        ccState = L"400:5;500:7;600:4"; 

        wrapper.UpdateConfiguration(pc, cc);
        wrapper.CheckState(ccState, pcState, L"", true /*quorumAchieved*/, 5, 3);
        // 300 should be closed
        wrapper.UpdateConfiguration(cc);
        wrapper.CheckState(ccState, L"", L"", true /*quorumAchieved*/, 5, 4);

        std::wstring idles = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-555:4;27f0e7b6-8caf-4f30-9f49-193fd31ee870-666:3";
        std::wstring idlesState = L"555:4;666:3";
        wrapper.AddIdles(idles);
        wrapper.CheckState(ccState, L"", idlesState, true /*quorumAchieved*/, 5, 3);

        // PC: 400, 500, 600
        // CC: 700, 800
        pc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-400:5;27f0e7b6-8caf-4f30-9f49-193fd31ee870-500:7;27f0e7b6-8caf-4f30-9f49-193fd31ee870-600:4";
        cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-700:8;27f0e7b6-8caf-4f30-9f49-193fd31ee870-800:9";
        pcState = L"400:5;500:7;600:4";
        ccState = L"700:8;800:9";

        wrapper.UpdateConfiguration(pc, cc);
        wrapper.CheckState(ccState, pcState, idlesState,  true /*quorumAchieved*/, 5, 3);

        // Update config again, on top of the pending one
        pc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-400:5;27f0e7b6-8caf-4f30-9f49-193fd31ee870-500:7";
        cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-700:8;27f0e7b6-8caf-4f30-9f49-193fd31ee870-800:9;27f0e7b6-8caf-4f30-9f49-193fd31ee870-600:4";
        pcState = L"400:5;500:7";
        ccState = L"700:8;800:9;600:4";
        wrapper.UpdateConfiguration(pc, cc);
        wrapper.CheckState(ccState, pcState, idlesState,  true /*quorumAchieved*/, 7, 3);

        wrapper.UpdateConfiguration(cc);
        wrapper.CheckState(ccState, L"", idlesState, true /*quorumAchieved*/, 8, 3);

        // Remove all active replicas, then update config again with different previous replicas
        pc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-700:8;27f0e7b6-8caf-4f30-9f49-193fd31ee870-800:9";
        pcState = L"700:8;800:9";
        cc = L"";
        ccState = L"";
        wrapper.UpdateConfiguration(pc, cc);
        wrapper.CheckState(ccState, pcState, idlesState,  true /*quorumAchieved*/, 9, 3);

        // 700 should be closed, 800 should be moved to current
        cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-800:9;27f0e7b6-8caf-4f30-9f49-193fd31ee870-900:4";
        ccState = L"800:9;900:4";
        wrapper.UpdateConfiguration(L"", cc);
        wrapper.CheckState(ccState, L"", idlesState,  true /*quorumAchieved*/, 9, 3);
        wrapper.UpdateConfiguration(cc);
        wrapper.CheckState(ccState, L"", idlesState,  true /*quorumAchieved*/, 9, 3);
        wrapper.CloseReplicaManager();
    }

        void Cases::TestUpdateConfigurationNoQuorumWithPreviousConfig()
    {
        ReplicaManagerWrapper wrapper;
        wrapper.CreateAndOpenReplicaManager();

        // PC: 100, 200 (not enough replicas for quorum)
        // CC: 300, 400, 500 (enough replicas for quorum)
        std::wstring pc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-100:3;27f0e7b6-8caf-4f30-9f49-193fd31ee870-200:4";
        std::wstring cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-300:3;27f0e7b6-8caf-4f30-9f49-193fd31ee870-400:5;27f0e7b6-8caf-4f30-9f49-193fd31ee870-500:4";
        std::wstring pcState = L"100:3;200:4";
        std::wstring ccState = L"300:3;400:5;500:4";
        wrapper.UpdateConfiguration(
            pc, 4,
            cc, 3);
        wrapper.CheckState(ccState, pcState, L"", false, -1, -1);
        wrapper.UpdateConfiguration(cc, 3);
        wrapper.CheckState(ccState, L"", L"", true, 4, 3);

        // PC: 300, 400, 500 (enough replicas for quorum)
        // CC: 500 (not enough replicas for quorum)
        pc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-300:3;27f0e7b6-8caf-4f30-9f49-193fd31ee870-400:5;27f0e7b6-8caf-4f30-9f49-193fd31ee870-500:4";
        cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-500:4";
        pcState = L"300:3;400:5;500:4";
        ccState = L"500:4";
        wrapper.UpdateConfiguration(
            pc, 3,
            cc, 3);
        wrapper.CheckState(ccState, pcState, L"", false, -1, -1);
        wrapper.UpdateConfiguration(cc, 3);
        wrapper.CheckState(L"500:4;", L"", L"", false, -1, -1);
        wrapper.CloseReplicaManager();
    }

    void Cases::TestUpdateConfigurationWithSToIReadyIdleReplica1()
    {
        ReplicaManagerWrapper wrapper;
        wrapper.CreateAndOpenReplicaManager();

        // PC : empty
        // CC : 999
        std::wstring cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-999:0";
        std::wstring ccState = L"999:0";

        wrapper.UpdateConfiguration(cc);
        wrapper.CheckState(ccState,L"",L"",true,0,0);
        
        // PC : 999
        // CC : 999
        std::wstring pc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-999:0";
        std::wstring pcState = L"999:0";
        cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-999:0";
        ccState = L"999:0";
        
        wrapper.UpdateConfiguration(pc, cc);
        wrapper.CheckState(ccState,pcState,L"",true,0,0);
        
        // Idle : 9999
        wrapper.AddIdles(L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-9999:-1");
        wrapper.CheckState(ccState,pcState,L"9999:0",true,0,0);

        // PC : 999, 9999
        // CC : 999
        pc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-999:0;27f0e7b6-8caf-4f30-9f49-193fd31ee870-9999:0";
        // Verify that 9999 is in both PC and IDle list
        pcState = L"999:0;9999:0";
        cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-999:0";
        ccState = L"999:0";
        
        wrapper.UpdateConfiguration(pc, cc);
        wrapper.CheckState(ccState,pcState,L"9999:0",true,0,0);

        // PC : empty
        // CC : 999
        cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-999:0";
        ccState = L"999:0";
        
        wrapper.UpdateConfiguration(cc);
        // Verify the idle is still present
        wrapper.CheckState(ccState,L"",L"9999:0",true,0,0);

        // PC : 999
        // CC : 999 , 9999 
        pc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-999:0";
        pcState = L"999:0";
        cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-999:0;27f0e7b6-8caf-4f30-9f49-193fd31ee870-9999:0";
        ccState = L"999:0;9999:0";
        
        wrapper.UpdateConfiguration(pc, cc);
        // Verify the idle has been promoted to active
        wrapper.CheckState(ccState,pcState,L"",true,0,0);

        wrapper.CloseReplicaManager();
    }

    void Cases::TestUpdateConfigurationWithSToIReadyIdleReplica2()
    {
        ReplicaManagerWrapper wrapper;
        wrapper.CreateAndOpenReplicaManager();

        // PC : NULL
        // CC : 111,222,444
        std::wstring cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-111:0;27f0e7b6-8caf-4f30-9f49-193fd31ee870-222:0;27f0e7b6-8caf-4f30-9f49-193fd31ee870-444:0";
        std::wstring ccState = L"111:0;222:0;444:0";
        std::wstring pc = L"";
        std::wstring pcState = L"";

        wrapper.UpdateConfiguration(cc);
        wrapper.CheckState(ccState,pcState,L"",true,0,0);
         
        // Idle : 333
        wrapper.AddIdles(L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-333:-1");
        wrapper.CheckState(ccState,pcState,L"333:0",true,0,0);

       
        // PC : 111,222,444
        // CC : 111,222,444
        pc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-111:0;27f0e7b6-8caf-4f30-9f49-193fd31ee870-222:0;27f0e7b6-8caf-4f30-9f49-193fd31ee870-444:0";
        pcState = L"111:0;222:0;444:0";
        cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-111:0;27f0e7b6-8caf-4f30-9f49-193fd31ee870-222:0;27f0e7b6-8caf-4f30-9f49-193fd31ee870-444:0";
        ccState = L"111:0;222:0;444:0";
        
        wrapper.UpdateConfiguration(pc, cc);
        wrapper.CheckState(ccState,pcState,L"333:0;",true,0,0);

        // PC : 111,222
        // CC : 111,222
        pc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-111:0;27f0e7b6-8caf-4f30-9f49-193fd31ee870-222:0";
        pcState = L"111:0;222:0";
        cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-111:0;27f0e7b6-8caf-4f30-9f49-193fd31ee870-222:0";
        ccState = L"111:0;222:0";
        // 444 is removed twice
        wrapper.UpdateConfiguration(pc, cc);
        wrapper.CheckState(ccState,pcState,L"333:0;",true,0,0);

        // PC : 111,222,333
        // CC : 111,222
        pc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-111:0;27f0e7b6-8caf-4f30-9f49-193fd31ee870-222:0;27f0e7b6-8caf-4f30-9f49-193fd31ee870-333:0";
        // Verify 333 is in idle and PC list
        pcState = L"111:0;222:0;333:0";
        cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-111:0;27f0e7b6-8caf-4f30-9f49-193fd31ee870-222:0";
        ccState = L"111:0;222:0";
        // verify idle is not removed
        wrapper.UpdateConfiguration(pc, cc);
        wrapper.CheckState(ccState,pcState,L"333:0;",true,0,0);
        
        // Repeat step above again
        // PC : 111,222,333
        // CC : 111,222
        pc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-111:0;27f0e7b6-8caf-4f30-9f49-193fd31ee870-222:0;27f0e7b6-8caf-4f30-9f49-193fd31ee870-333:0";
        // Verify 333 is in idle and PC list
        pcState = L"111:0;222:0;333:0";
        cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-111:0;27f0e7b6-8caf-4f30-9f49-193fd31ee870-222:0";
        ccState = L"111:0;222:0";
        // verify idle is not removed
        wrapper.UpdateConfiguration(pc, cc);
        wrapper.CheckState(ccState,pcState,L"333:0;",true,0,0);

        // PC : empty
        // CC : 111,222
        cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-111:0;27f0e7b6-8caf-4f30-9f49-193fd31ee870-222:0";
        ccState = L"111:0;222:0";
        wrapper.UpdateConfiguration(cc);
        wrapper.CheckState(ccState,L"",L"333:0;",true,0,0);
        
        // PC : 111,222
        // CC : 111,222,333
        // Verify 333 is promoted to Active
        pc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-111:0;27f0e7b6-8caf-4f30-9f49-193fd31ee870-222:0";
        pcState = L"111:0;222:0";
        cc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-111:0;27f0e7b6-8caf-4f30-9f49-193fd31ee870-222:0;27f0e7b6-8caf-4f30-9f49-193fd31ee870-333:0";
        ccState = L"111:0;222:0;333:0";
        // verify idle is promoted 
        wrapper.UpdateConfiguration(pc, cc);
        wrapper.CheckState(ccState,pcState,L"",true,0,0);

        // verify idle is promoted
        wrapper.CloseReplicaManager();
    }

    void Cases::TestUpdateConfigurationWithPrimaryAbsentInPC()
    {
        ReplicaManagerWrapper wrapper;
        wrapper.CreateAndOpenReplicaManager();
 
        // PC : 111:10, 222:8
        // CC : empty
        std::wstring pc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-111:10;27f0e7b6-8caf-4f30-9f49-193fd31ee870-222:8;";
        std::wstring pcState = L"111:10;222:8";
        std::wstring cc = L"";
        std::wstring ccState = L"";

        wrapper.UpdateConfiguration(pc, 2, cc, 1);
        // VERIFY completed LSN is 8
        wrapper.CheckState(ccState, pcState, L"", true, 10, 8);

       
        // PC : 111:10
        // CC : empty
        pc = L"27f0e7b6-8caf-4f30-9f49-193fd31ee870-111:10;";
        pcState = L"111:10;";
        cc = L"";
        ccState = L"";
        
        wrapper.UpdateConfiguration(pc, 1, cc, 1);
        // VERIFY completed LSN is 10 and NOT -1
        wrapper.CheckState(ccState,pcState,L"",true,10,10);

        wrapper.CloseReplicaManager();
    }

    static const boost::ut::suite<"TestReplicaManagerSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestReplicaManagerSuite/TestUpdateConfigurationWithQuorumIgnorePreviousConfig"_test = [] { Cases().TestUpdateConfigurationWithQuorumIgnorePreviousConfig(); };
        "TestReplicaManagerSuite/TestUpdateConfigurationNoQuorumIgnorePreviousConfig"_test = [] { Cases().TestUpdateConfigurationNoQuorumIgnorePreviousConfig(); };
        "TestReplicaManagerSuite/TestUpdateConfigurationWithQuorumWithPreviousConfig"_test = [] { Cases().TestUpdateConfigurationWithQuorumWithPreviousConfig(); };
        "TestReplicaManagerSuite/TestUpdateConfigurationNoQuorumWithPreviousConfig"_test = [] { Cases().TestUpdateConfigurationNoQuorumWithPreviousConfig(); };
        "TestReplicaManagerSuite/TestUpdateConfigurationWithSToIReadyIdleReplica1"_test = [] { Cases().TestUpdateConfigurationWithSToIReadyIdleReplica1(); };
        "TestReplicaManagerSuite/TestUpdateConfigurationWithSToIReadyIdleReplica2"_test = [] { Cases().TestUpdateConfigurationWithSToIReadyIdleReplica2(); };
        "TestReplicaManagerSuite/TestUpdateConfigurationWithPrimaryAbsentInPC"_test = [] { Cases().TestUpdateConfigurationWithPrimaryAbsentInPC(); };
    };
    }


    bool TestReplicaManager::Setup()
    {
        return true;
    }
 
    /***********************************
    * ReplicaManagerWrapper methods
    **********************************/
    void ReplicaManagerWrapper::UpdateConfiguration(
        std::wstring const & currentReplicasDescription)
    {
        ReplicaInformationVector previousActiveReplicas;
        ULONG previousQuorum = 0;

        ReplicaInformationVector currentActiveReplicas;
        std::size_t currentReplicaCount;
        GenerateActiveReplicas(currentReplicasDescription, currentReplicaCount, currentActiveReplicas);
        
        ULONG currentQuorum = static_cast<ULONG>((currentReplicaCount + 1) / 2 + 1);
        Trace.WriteInfo(TestReplicaManagerSource,
            "*********** UpdateConfiguration with current replicas: {0}, quorum {1}, no previous config",
            currentReplicasDescription,
            currentQuorum);

        auto error = replicaManagerSPtr_->UpdateConfiguration(
            previousActiveReplicas,
            previousQuorum,
            currentActiveReplicas, 
            currentQuorum, 
            false,
            true);
        expect(error.IsSuccess()) << "UpdateConfiguration (catchup replicas set) should succeed" << fatal;
    }

    void ReplicaManagerWrapper::UpdateConfiguration(
        std::wstring const & currentReplicasDescription,
        ULONG currentQuorum)
    {
        ReplicaInformationVector previousActiveReplicas;
        ULONG previousQuorum = 0;

        ReplicaInformationVector currentActiveReplicas;
        std::size_t currentReplicaCount;
        GenerateActiveReplicas(currentReplicasDescription, currentReplicaCount, currentActiveReplicas);
        
        Trace.WriteInfo(TestReplicaManagerSource,
            "*********** UpdateConfiguration with current replicas: {0}, quorum {1}, no previous config", 
            currentReplicasDescription,
            currentQuorum);

        auto error = replicaManagerSPtr_->UpdateConfiguration(
            previousActiveReplicas,
            previousQuorum,
            currentActiveReplicas, 
            currentQuorum, 
            false,
            true);
        expect(error.IsSuccess()) << "UpdateConfiguration (catchup replicas set) should succeed" << fatal;
    }
    
    void ReplicaManagerWrapper::UpdateConfiguration(
        std::wstring const & previousReplicasDescription,
        std::wstring const & currentReplicasDescription)
    {
        ReplicaInformationVector previousActiveReplicas;
        std::size_t previousReplicaCount;
        GenerateActiveReplicas(previousReplicasDescription, previousReplicaCount, previousActiveReplicas);
        ULONG previousQuorum = static_cast<ULONG>((previousReplicaCount + 1) / 2 + 1);
        
        ReplicaInformationVector currentActiveReplicas;
        std::size_t currentReplicaCount;
        GenerateActiveReplicas(currentReplicasDescription, currentReplicaCount, currentActiveReplicas);
        ULONG currentQuorum = static_cast<ULONG>((currentReplicaCount + 1) / 2 + 1);
        
        Trace.WriteInfo(TestReplicaManagerSource,
            "*********** UpdateConfiguration with current replicas: {0}, quorum {1}, previous: {2}, quorum {3}", 
            currentReplicasDescription,
            currentQuorum,
            previousReplicasDescription,
            previousQuorum);

        auto error = replicaManagerSPtr_->UpdateConfiguration(
            previousActiveReplicas,
            previousQuorum,
            currentActiveReplicas, 
            currentQuorum, 
            true,
            true);
        expect(error.IsSuccess()) << "UpdateConfiguration (catchup replicas set) should succeed" << fatal;
    }

    void ReplicaManagerWrapper::UpdateConfiguration(
        std::wstring const & previousReplicasDescription,
        ULONG previousQuorum,
        std::wstring const & currentReplicasDescription,
        ULONG currentQuorum)
    {
        ReplicaInformationVector previousActiveReplicas;
        std::size_t previousReplicaCount;
        GenerateActiveReplicas(previousReplicasDescription, previousReplicaCount, previousActiveReplicas);

        ReplicaInformationVector currentActiveReplicas;
        std::size_t currentReplicaCount;
        GenerateActiveReplicas(currentReplicasDescription, currentReplicaCount, currentActiveReplicas);
        
        Trace.WriteInfo(TestReplicaManagerSource,
            "*********** UpdateConfiguration with current replicas: {0}, quorum {1}, previous: {2}, quorum {3}", 
            currentReplicasDescription,
            currentQuorum,
            previousReplicasDescription,
            previousQuorum);

        auto error = replicaManagerSPtr_->UpdateConfiguration(
            previousActiveReplicas,
            previousQuorum,
            currentActiveReplicas, 
            currentQuorum, 
            true,
            true);
        expect(error.IsSuccess()) << "UpdateConfiguration (catchup replicas set) should succeed" << fatal;
    }

    void ReplicaManagerWrapper::UpdateConfiguration(
        ReplicaInformationVector const & previousActiveReplicas,
        ULONG previousQuorum,
        ReplicaInformationVector const & currentActiveReplicas,
        ULONG currentQuorum)
    {
        auto error = replicaManagerSPtr_->UpdateConfiguration(
            previousActiveReplicas,
            previousQuorum,
            currentActiveReplicas, 
            currentQuorum, 
            true,
            true);
        expect(error.IsSuccess()) << "UpdateConfiguration (catchup replicas set) should succeed" << fatal;
    }

    void ReplicaManagerWrapper::CheckState(
        std::wstring const & expectedActiveReplicas,
        std::wstring const & expectedPreviousActiveReplicas,
        std::wstring const & expectedIdleReplicas,
        bool expectedQuorumAchieved,
        FABRIC_SEQUENCE_NUMBER expectedCommittedLSN,
        FABRIC_SEQUENCE_NUMBER expectedCompletedLSN)
    {
        std::wstring activeReplicas;
        std::wstring previousActiveReplicas;
        std::wstring idleReplicas;
        FABRIC_SEQUENCE_NUMBER committedLSN;
        FABRIC_SEQUENCE_NUMBER completedLSN;
        bool quorumAchieved;

        for (int count = 1; ; count++)
        {
            bool replicationAckProcessingInProgress = false;
            quorumAchieved = replicaManagerSPtr_->Test_TryGetProgress(
                activeReplicas, 
                previousActiveReplicas, 
                idleReplicas,
                committedLSN, 
                completedLSN,
                replicationAckProcessingInProgress);
            
            if (!replicationAckProcessingInProgress)
            {
                bool reachedDesiredState = CompareStrings(activeReplicas, expectedActiveReplicas, false);
                reachedDesiredState &= CompareStrings(previousActiveReplicas, expectedPreviousActiveReplicas, false);
                reachedDesiredState &= CompareStrings(idleReplicas, expectedIdleReplicas, false);

                if (!reachedDesiredState)
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                }
                else if (count >= 100)
                {
                    break;
                }
            }
            else
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        }

        expect(quorumAchieved == expectedQuorumAchieved) << Common::formatString(// wait for the ack to be completely processed
                "Expected quorum status = {0}, achieved = {1}", expectedQuorumAchieved, quorumAchieved) << fatal;

        if (!expectedQuorumAchieved)
        {
            return;
        }

        expect(expectedCommittedLSN == committedLSN) << Common::formatString("Expected committedLSN {0} = committedLSN {1}", expectedCommittedLSN, committedLSN) << fatal;

        expect(expectedCompletedLSN == completedLSN) << Common::formatString("Expected completedLSN {0} = completedLSN {1}", expectedCompletedLSN, completedLSN) << fatal;
    }

    bool ReplicaManagerWrapper::CompareStrings(
        std::wstring const & s1,
        std::wstring const & s2,
        bool doVerify)
    {
        std::vector<std::wstring> s1Tokens;
        std::vector<std::wstring> s2Tokens;
        
        if (!s1.empty() && s1[s1.size() - 1] != L';')
        {
            StringUtility::Split<std::wstring>(s1 + L";", s1Tokens, L";");
        }
        else
        {
            StringUtility::Split<std::wstring>(s1, s1Tokens, L";");
        }

        if (!s2.empty() && s2[s2.size() - 2] != L';')
        {
            StringUtility::Split<std::wstring>(s2 + L";", s2Tokens, L";");
        }
        else
        {
            StringUtility::Split<std::wstring>(s2, s2Tokens, L";");
        }

        std::sort(s1Tokens.begin(), s1Tokens.end());
        std::sort(s2Tokens.begin(), s2Tokens.end());

        if (doVerify)
        {
            expect(s1Tokens == s2Tokens) << Common::formatString("Expected = \"{0}\", actual = \"{1}\"", s2, s1) << fatal;
        }
        return (s1Tokens == s2Tokens);
    }

    void ReplicaManagerWrapper::AddIncarnationIdIfNecessary(std::wstring & replica)
    {
        if (replica.find(L'@') == std::wstring::npos)
        {
            auto dex = replica.find(L':');
            std::wstring r;
            StringWriter w(r);
            w << replica.substr(0, dex) << Constants::ReplicaIncarnationDelimiter << Common::Guid::NewGuid().ToString() << ':' << replica.substr(dex+1);
            replica = r;
        }
    }

    void ReplicaManagerWrapper::AddIdles(std::wstring const & idleReplicas)
    {
        Trace.WriteInfo(TestReplicaManagerSource, "** AddIdles {0}", idleReplicas);

        ReplicaInformationVector idles;
        std::vector<std::wstring> replicas;
        StringUtility::Split<std::wstring>(idleReplicas, replicas, L";");
        std::size_t replicaCount = replicas.size();
        
        FABRIC_SEQUENCE_NUMBER replLSN;
        for(std::size_t i = 0; i < replicaCount; ++i)
        {
            std::vector<std::wstring> replicaDetails;
            AddIncarnationIdIfNecessary(replicas[i]);
            StringUtility::Split<std::wstring>(replicas[i], replicaDetails, L":");

            ReplicationEndpointId endpointUniqueId = ReplicationEndpointId::FromString(replicaDetails[0]);
            std::wstring endpoint;

            transport_->GeneratePublishEndpoint(endpointUniqueId, endpoint);

            ReplicaInformation replica(
                endpointUniqueId.ReplicaId,
                ::FABRIC_REPLICA_ROLE_IDLE_SECONDARY,
                endpoint,
                false,
                -1,
                -1);
            
            ReplicationSessionSPtr session;
            ErrorCode error = replicaManagerSPtr_->TryAddIdleReplica(replica, session, replLSN);
            expect(error.IsSuccess()) << Common::formatString("Added idle \"{0}\"", endpointUniqueId) << fatal;

            std::int64_t lsn = Int64_Parse(replicaDetails[1]);
            session->UpdateAckProgress(lsn, lsn, L"empty", nullptr);
            for (int count = 1; count < 100; count++)
            {
                if (session->Test_IsReplicationAckProcessingInProgress())
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                }
                else
                {
                    break;
                }
            }
        }
    }

    void ReplicaManagerWrapper::GenerateActiveReplicas(
        std::wstring const & replicasDescription,
        /* [out] */ std::size_t & replicaCount,
        /* [out] */ std::vector<ReplicaInformation> & replicaInfos)
    {
        std::vector<std::wstring> replicas;
        StringUtility::Split<std::wstring>(replicasDescription, replicas, L";");
        replicaCount = replicas.size();
        for(std::size_t i = 0; i < replicaCount; ++i)
        {
            std::vector<std::wstring> replicaDetails;
            AddIncarnationIdIfNecessary(replicas[i]);
            StringUtility::Split<std::wstring>(replicas[i], replicaDetails, L":");

            ReplicationEndpointId endpointUniqueId = ReplicationEndpointId::FromString(replicaDetails[0]);
            std::int64_t lsn = Int64_Parse(replicaDetails[1]);
            std::wstring endpoint;
            transport_->GeneratePublishEndpoint(endpointUniqueId, endpoint);
            ReplicaInformation replica(
                endpointUniqueId.ReplicaId,
                ::FABRIC_REPLICA_ROLE_ACTIVE_SECONDARY,
                endpoint,
                false,
                lsn,
                lsn);

            replicaInfos.push_back(std::move(replica));
        }
    }

    REConfigSPtr ReplicaManagerWrapper::CreateGenericConfig()
    {
        REConfigSPtr config = std::make_shared<REConfig>();
        config->BatchAcknowledgementInterval = TimeSpan::FromMilliseconds(300);
        config->SecondaryClearAcknowledgedOperations = (Random().NextDouble() > 0.5)? true : false;
        config->QueueHealthMonitoringInterval = TimeSpan::Zero;
        return config;
    }

    ReplicationTransportSPtr ReplicaManagerWrapper::CreateTransport(REConfigSPtr const & config)
    {
        auto transport = ReplicationTransport::Create(config->ReplicatorListenAddress);

        auto errorCode = transport->Start(L"localhost:0");
        ASSERT_IFNOT(errorCode.IsSuccess(), "Failed to start: {0}", errorCode);

        return transport;
    }

    Common::ComponentRoot const & ReplicaManagerWrapper::GetRoot()
    {
        static std::shared_ptr<DummyRoot> root = std::make_shared<DummyRoot>();
        return *root;
    }
}
