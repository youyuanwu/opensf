#include "Common/TraceCorrelatedEvent.h"
#include "Common/TraceEventWriter.h"
#include "Transport/MessageIdTypes.h"
#include "FailoverUnitTypes.h"
#include "ServiceModel/naming/NamingTypes.h"
#include "Reliability/Failover/common/ReplicaListMessageBody.h"
#include "Reliability/Failover/common/ServiceTypeNotificationReplyMessageBody.h"
#include "Reliability/Failover/common/ServiceTypeNotificationRequestMessageBody.h"
#include "ServiceTableUpdateMessageBody.h"
#include "TraceEnums.h"
#include "PlbApiCallName.h"

import opensf.failover.fm.diagnostics;
import opensf.failover.fm.events;

using namespace Reliability::FailoverManagerComponent;

FTEventSource::FTEventSource(Common::TraceTaskCodes::Enum id) :
    FTProcessing(id, 110, "FT", Common::LogLevel::Noise, "Processing {0} with {1} dynamic tasks", "id", "taskCount"),
    FTLockFailure(id, 111, "FTLockFailure", Common::LogLevel::Noise, "Failed to acquire lock for {0}", "id"),

    BuildReplicaSuccess(id, 112, "BuildReplicaSuccess", Common::LogLevel::Info, "Replica {1} on node {2} for FT {0} built successfully", "id", "replicaId", "nodeId"),
    BuildReplicaFailure(id, 113, "BuildReplicaFailure", Common::LogLevel::Warning, "Replica {1} on node {2} for FT {0} failed with error {3}", "id", "replicaId", "nodeId", "error"),

    FTUpdateBackground(id, 114, "Background_FTUpdate", Common::LogLevel::Info, "Updated: {1}\r\nActions: {2}\r\nReplicaDifference: {3}, Commit Duration: {4} ms, PLB Duration: {5} ms", "id", "failoverUnit", "actions", "replicaDifference", "commitTime", "plbDuration"),
    FTUpdateBackgroundNoise(id, 115, "Noise_Background_FTUpdate", Common::LogLevel::Noise, "Updated: {1}\r\nActions: {2}\r\nReplicaDifference: {3}, Commit Duration: {4} ms, PLB Duration: {5} ms", "id", "failoverUnit", "actions", "replicaDifference", "commitTime", "plbDuration"),
    FTUpdateInBuildQuorumLossRebuild(id, 116, "InBuildQuorumLossRebuild", Common::LogLevel::Warning, "InBuildFailoverUnit {0} in quorum loss updated to trigger full rebuild.", "id"),
    FTUpdateBackgroundWithOld(id, 117, "Background_Old_FTUpdate", Common::LogLevel::Info, "New: {1}Old: {2}\r\nActions: {3}\r\nReplicaDifference: {4}, Commit Duration: {4} ms, PLB Duration: {5} ms", "id", "failoverUnit", "failoverUnitOld", "actions", "replicaDifference", "commitTime", "plbDuration"),
    FTUpdateDataLossRebuild(id, 118, "DataLossRebuild_FTUpdate", Common::LogLevel::Warning, "Data loss detected. Triggering full rebuild: {1}", "id", "failoverUnit"),
    FTUpdateNodeStateRemoved(id, 119, "NodeStateRemoved_FTUpdate", Common::LogLevel::Info, "NodeStateRemoved: {1}", "id", "failoverUnit"),
    FTUpdateNodeStateRemovedWithOld(id, 120, "NodeStateRemoved_Old_FTUpdate", Common::LogLevel::Info, "NodeStateRemoved New: {1}Old: {2}", "id", "failoverUnit", "failoverUnitOld"),
    FTUpdateRecoverWithOld(id, 121, "Recover_Old_FTUpdate", Common::LogLevel::Info, "RecoverPartitions New: {1}Old: {2}", "id", "failoverUnit", "failoverUnitOld"),
    FTUpdateRecover(id, 122, "Recover_FTUpdate", Common::LogLevel::Info, "RecoverPartition: {1}", "id", "failoverUnit"),
    FTReplicaUpdateReceive(id, 123, "Receive_ReplicaUpdate", Common::LogLevel::Info, "Receiving {1}, isDropped {2}", "id", "fuInfo", "dropped"),
    FTReplicaUpdateProcess(id, 124, "Process_ReplicaUpdate", Common::LogLevel::Noise, "Processing replica from {1}", "id", "from"),
    FTUpdateGFUMTransfer(id, 125, "GFUMTransfer_FTUpdate", Common::LogLevel::Info, "GFUMTransfer: {1}", "id", "failoverUnit"),
    FTUpdateReplicaDown(id, 126, "ReplicaDown_FTUpdate", Common::LogLevel::Info, "ReplicaDown: {1}", "id", "failoverUnit"),
    FTUpdateReplicaDownWithOld(id, 127, "ReplicaDown_Old_FTUpdate", Common::LogLevel::Info, "ReplicaDown New: {1}Old: {2}", "id", "failoverUnit", "failoverUnitOld"),
    FTUpdateRebuildComplete(id, 128, "RebuildComplete_FTUpdate", Common::LogLevel::Info, "RebuildComplete: {1}", "id", "failoverUnit"),
    FTState(id, 129, "FTState", Common::LogLevel::Info, "{1}", "id", "failoverUnit"),
    FTStateAdmin(id, 130, "Admin_FTState", Common::LogLevel::Info, Common::TraceChannelType::Admin, "{1}", "id", "failoverUnit"),
    FTAction(id, 131, "FTAction", Common::LogLevel::Info, "FT: {1}\r\nActions: {2}\r\nDiff: {3}", "id", "failoverUnit", "actions", "replicaDifference"),
    FTActionDca(id, 132, "FTActionRetry", Common::LogLevel::Info, "FT: {1}\r\nActions: {2}\r\nDiff: {3}", "id", "failoverUnit", "actions", "replicaDifference"),
    FTMessageProcessing(id, 133, "FTMessage", Common::LogLevel::Info, "FM processing message {1}: {2}", "id", "action", "body"),
    FTMessageSend(id, 134, "FTSend", Common::LogLevel::Info, "Sending message {1} to {2}:{3}: {4}", "id", "action", "nodeId", "instanceId", "body"),
    FTQuorumLoss(id, 135, "FTQuorumLoss", Common::LogLevel::Warning, Common::TraceChannelType::Debug, "FT is in quorum loss state: {1}", "id", "failoverUnit"),
    FTQuorumLossAdmin(id, 136, "Admin_FTQuorumLoss", Common::LogLevel::Warning, Common::TraceChannelType::Admin, "FT is in quorum loss state: {1}", "id", "failoverUnit"),
    FTQuorumLossDuringDelete(id, 137, "DuringDelete_FTQuorumLoss", Common::LogLevel::Warning, Common::TraceChannelType::Debug, "FT is in quorum loss state during delete: {1}", "id", "failoverUnit"),
    FTQuorumLossDuringDeleteAdmin(id, 138, "AdminDuringDelete_FTQuorumLoss", Common::LogLevel::Warning, Common::TraceChannelType::Admin, "FT is in quorum loss state during delete: {1}", "id", "failoverUnit"),
    FTQuorumRestored(id, 139, "FTQuorumRestored", Common::LogLevel::Warning, "Quorum restored: {1}", "id", "failoverUnit"),
    FTInBuildQuorumLoss(id, 140, "FTInBuildQuorumLoss", Common::LogLevel::Warning, "InBuildFT {0} is in quorum loss state", "id"),
    FTDataLoss(id, 141, "FTDataLoss", Common::LogLevel::Warning, "Data loss reported for FT {0}: DatalossEpoch={1}", "id", "epoch"),
    FTMessageIgnore(id, 142, "FTMessageIgnore", Common::LogLevel::Info, "Ignoring message {1} from {2}:{3}: {4}", "id", "action", "nodeId", "nodeInstance", "body"),

    ReconfigurationStarted(id, 143, "_Partitions_ReconfigurationStarted", Common::LogLevel::Info, Common::TraceChannelType::Debug, TRACE_KEYWORDS2(Default, ForQuery), "Reconfiguration started for {0}/{1}. Primary: {2}, Secondaries: {3}", "id", "dca_instance", "primary", "secondaries"),
    ReconfigurationCompleted(id, 144, "_Partitions_ReconfigurationCompleted", Common::LogLevel::Info, Common::TraceChannelType::Debug, TRACE_KEYWORDS2(Default, ForQuery), "Reconfiguration completed for {0}/{1}. Primary: {2}, Secondaries: {3}", "id", "dca_instance", "primary", "secondaries"),
    ServiceLocationUpdated(id, 145, "_Partitions_ServiceLocationUpdated", Common::LogLevel::Info, Common::TraceChannelType::Debug, TRACE_KEYWORDS2(Default, ForQuery), "Service location updated for {0}: {2}", "id", "dca_instance", "instances"),
    PartitionDeleted(id, 146, "_Partitions_DEL_PartitionDeleted", Common::LogLevel::Info, Common::TraceChannelType::Debug, TRACE_KEYWORDS2(Default, ForQuery), "Partition {0} is deleted", "id", "dca_instance"),
    FTUpdateFailureError(id, 147, "Error_FTUpdateFailure", Common::LogLevel::Warning, "Update of FailoverUnit failed with error {2}: {1}", "id", "failoverUnit", "error"),
    FTUpdateFailureBecauseAlreadyDeleted(id, 148, "AlreadyDeleted_FTUpdateFailure", Common::LogLevel::Warning, "FailoverUnit {0} has already been deleted", "id")

    // Event id limit: 159
{
}

MessageEventSource::MessageEventSource(Common::TraceTaskCodes::Enum id) :
    MessageReceived(id, 50, "Receive", Common::LogLevel::Noise, "{0} message received by FM {1} from node {2}:{3}", "id", "fmId", "fromNodeId", "fromInstanceId"),

    DeactivateNodeRequest(id, 51, "Request_DeactivateNode", Common::LogLevel::Info, "[{1}:{2}] Processing DeactivateNode for node {0} with intent {3}.", "id", "activityId", "sequenceNumber", "deactivationIntent"),
    DeactivateNodeReply(id, 52, "Reply_DeactivateNode", Common::LogLevel::Info, "[{1}] DeactivateNode for node {0} completed with error {2}.", "id", "activityId", "error"),
    NodeStateRemovedRequest(id, 53, "Request_NodeStateRemoved", Common::LogLevel::Info, "[{0}] Processing NodeStateRemoved for node {1}.", "activityId", "nodeId"),
    NodeStateRemovedReply(id, 54, "Reply_NodeStateRemoved", Common::LogLevel::Info, "[{0}] NodeStateRemoved completed with error {1}.", "activityId", "error"),

    ActivateNodeRequest(id, 55, "Request_ActivateNode", Common::LogLevel::Info, "[{1}:{2}] Processing ActivateNode for node {0}.", "id", "activityId", "sequenceNumber"),
    ActivateNodeReply(id, 56, "Reply_ActivateNode", Common::LogLevel::Info, "[{1}] ActivateNode for node {0} completed with error {2}.", "id", "activityId", "error"),

    RecoverPartitionsRequest(id, 57, "Request_RecoverPartitions", Common::LogLevel::Info, "[{0}] Processing RecoverPartitions.", "activityId"),
    RecoverPartitionsReply(id, 58, "Reply_RecoverPartitions", Common::LogLevel::Info, "[{0}] RecoverPartitions completed with error {1}.", "activityId", "error"),
    RecoverPartitionRequest(id, 59, "Request_RecoverPartition", Common::LogLevel::Info, "[{0}] Processing RecoverPartition for {1}.", "activityId", "partitionId"),
    RecoverPartitionReply(id, 60, "Reply_RecoverPartition", Common::LogLevel::Info, "[{0}] RecoverPartition completed with error {1}.", "activityId", "error"),
    RecoverServicePartitionsRequest(id, 61, "Request_RecoverServicePartitions", Common::LogLevel::Info, "[{0}] Processing RecoverServicePartitions for {1}.", "activityId", "serviceName"),
    RecoverServicePartitionsReply(id, 62, "Reply_RecoverServicePartitions", Common::LogLevel::Info, "[{0}] RecoverServicePartitions completed with error {1}.", "activityId", "error"),
    RecoverSystemPartitionsRequest(id, 63, "Request_RecoverSystemPartitions", Common::LogLevel::Info, "[{0}] Processing RecoverSystemPartitions.", "activityId"),
    RecoverSystemPartitionsReply(id, 64, "Reply_RecoverSystemPartitions", Common::LogLevel::Info, "[{0}] RecoverSystemPartitions completed with error {1}.", "activityId", "error"),

    CreateServiceRequest(id, 65, "Request_CreateService", Common::LogLevel::Info, "[{0}] Processing CreateService: Name={1}, Instance={2}", "activityId", "serviceName", "serviceInstance"),
    CreateServiceReply(id, 66, "Reply_CreateService", Common::LogLevel::Info, "[{0}] CreateService completed with error {1}", "activityId", "error"),
    UpdateServiceRequest(id, 67, "Request_UpdateService", Common::LogLevel::Info, "[{0}] Processing UpdateService: Name={1}, Instance={2}, UpdateVersion={3}", "activityId", "serviceName", "serviceInstance", "updateVersion"),
    UpdateSystemServiceRequest(id, 68, "Request_System_UpdateService", Common::LogLevel::Info, "[{0}] Processing UpdateService: Name={1}", "activityId", "serviceName"),
    UpdateServiceReply(id, 69, "Reply_UpdateService", Common::LogLevel::Info, "[{0}] UpdateService completed with error {1}", "activityId", "error"),
    DeleteServiceRequest(id, 70, "Request_DeleteService", Common::LogLevel::Info, "[{0}] Processing DeleteService: Name={1}, Instance={2}, IsForce={3}", "activityId", "serviceName", "serviceInstance", "isForce"),
    DeleteServiceReply(id, 71, "Reply_DeleteService", Common::LogLevel::Info, "[{0}] DeleteService completed with error {1}", "activityId", "error"),
    ServiceDescriptionRequest(id, 72, "Request_GetServiceDescription", Common::LogLevel::Info, "[{0}] Processing GetServiceDescription for {1}", "activityId", "serviceName"),
    ServiceDescriptionReply(id, 73, "Reply_GetServiceDescription", Common::LogLevel::Info, "[{0}] GetServiceDescription completed with {1}", "activityId", "error"),
    CreateApplicationRequest(id, 74, "Request_CreateApplication", Common::LogLevel::Info, "[{0}] Processing CreateApplication: Id={1}, Instance={2}", "activityId", "applicationId", "applicationInstance"),
    CreateApplicationReply(id, 75, "Reply_CreateApplication", Common::LogLevel::Info, "[{0}] CreateApplication completed with error {1}", "activityId", "error"),
    DeleteApplicationRequest(id, 76, "Request_DeleteApplication", Common::LogLevel::Info, "[{0}] Processing DeleteApplication: Id={1}, Instance={2}", "activityId", "applicationId", "applicationInstance"),
    DeleteApplicationReply(id, 77, "Reply_DeleteApplication", Common::LogLevel::Info, "[{0}] DeleteApplication completed with {1}", "activityId", "error"),
    ServiceTypeEnabledRequest(id, 78, "Request_ServiceTypeEnabled", Common::LogLevel::Info, "[{0}] Processing ServiceTypeEnabled: NodeInstance={1}, SequenceNumber={2}", "messageId", "nodeInstance", "sequenceNumber"),
    ServiceTypeEnabledReply(id, 79, "Reply_ServiceTypeEnabled", Common::LogLevel::Info, "[{0}] ServiceTypeEnabled completed with {1}", "activityId", "error"),
    ServiceTypeDisabledRequest(id, 80, "RequestServiceTypeDisabled", Common::LogLevel::Info, "[{0}] Processing ServiceTypeDisabled: NodeInstance={1}, SequenceNumber={2}", "messageId", "nodeInstance", "sequenceNumber"),
    ServiceTypeDisabledReply(id, 81, "Reply_ServiceTypeDisabled", Common::LogLevel::Info, "[{0}] ServiceTypeDisabled completed with {1}", "activityId", "error"),

    InvalidMessageDropped(id, 82, "MessageDrop", Common::LogLevel::Warning, "Dropping message with id = {1} and action = {2} because it is invalid. Error = {3:x}", "id", "msgid", "action", "error"),

    ResolutionRequest(id, 83, "Request_Resolution", Common::LogLevel::Info, "[{0}] Processing ServiceTableRequest: {1}", "activityId", "request"),
    ResolutionReply(id, 84, "Reply_Resolution", Common::LogLevel::Info, "[{0}] Sending versions  ({2} entries) [{1}]", "activityId", "count", "entries"),

    QueryRequest(id, 85, "Request_Query", Common::LogLevel::Info, "[{0}] Processing Query", "activityId"),
    QueryReply(id, 86, "Reply_Query", Common::LogLevel::Info, "[{0}] Query completed with error {1}.", "activityId", "error"),

    ServiceTypeNotificationRequest(id, 87, "Request_ServiceTypeNotification", Common::LogLevel::Info, "[{0}] Processing ServiceTypeNotification message from {1}:\r\n{2}", "messageId", "from", "body"),
    ServiceTypeNotificationReply(id, 88, "Reply_ServiceTypeNotification", Common::LogLevel::Info, "[{0}] Sending ServiceTypeNotificationReply message to {1}:\r\n{2}", "messageId", "from", "replyBody"),
    ServiceTypeNotificationFailure(id, 89, "Failure_ServiceTypeNotification", Common::LogLevel::Warning, "ServiceTypeNotification processing for {0} failed with {1}", "serviceType", "error"),
    UpdateApplicationRequest(id, 90, "Request_UpdateApplication", Common::LogLevel::Info, "[{0}] Processing UpdateApplication: Id={1}, Instance={2}, UpdateId={3}", "activityId", "applicationId", "applicationInstance", "updateId"),
    UpdateApplicationReply(id, 91, "Reply_UpdateApplication", Common::LogLevel::Info, "[{0}] UpdateApplication completed with {1}", "activityId", "error"),

    ReplicaDown(id, 92, "Request_ReplicaDown", Common::LogLevel::Info, "Processing ReplicaDown message from {1}:\r\n{2}", "id", "from", "body"),
    ReplicaDownReply(id, 93, "Reply_ReplicaDown", Common::LogLevel::Info, "Sending ReplicaDownReply message to {1}:\r\n{2}", "id", "to", "body"),
    ReplicaDownTimeout(id, 94, "Timeout_ReplicaDown", Common::LogLevel::Warning, "{2} replica(s) pending from {1}: {3}", "id", "from", "pendingCount", "failoverUnitId"),

    FTReplicaDownReceive(id, 95, "Receive_ReplicaDown", Common::LogLevel::Info, "Receiving {1}", "id", "replicaDescription"),
    FTReplicaDownProcess(id, 96, "Process_ReplicaDown", Common::LogLevel::Noise, "Processing ReplicaDown from node {1}", "id", "from"),
    SlowMessageProcess(id, 97, "SlowMessageProcess", Common::LogLevel::Info, "Processing of {0} message took {1} ms", "id", "duration"),

    PartitionNotification(id, 98, "Request_PartitionNotification", Common::LogLevel::Info, "[{0}] Processing PartitionNotification: NodeInstance={1}, SequenceNumber={2}", "messageId", "nodeInstance", "sequenceNumber"),
    PartitionNotificationReply(id, 99, "Reply_PartitionNotification", Common::LogLevel::Info, "[{0}] PartitionNotification completed with {1}", "activityId", "error")

    // Event id limit: 109
{
}

NodeEventSource::NodeEventSource(Common::TraceTaskCodes::Enum id) :
    NodeAddedToGFUM(id, 160, "NodeAddedToGFUM", Common::LogLevel::Info, "Node {0}:{1} is added to GFUM.", "nodeId", "instanceId"),
    NodeRemovedFromGFUM(id, 161, "NodeRemovedFromGFUM", Common::LogLevel::Info, "Node {0}:{1} is removed from GFUM.", "nodeId", "instanceId"),

    NodeUp(id, 162, "_Nodes_NodeUp", Common::LogLevel::Info, Common::TraceChannelType::Debug, Common::TraceKeywords::ForQuery, "{0}:{1} is up", "id", "dca_instance"),
    NodeDown(id, 163, "_Nodes_NodeDown", Common::LogLevel::Info, Common::TraceChannelType::Debug, Common::TraceKeywords::ForQuery, "{0}:{1} is down", "id", "dca_instance"),
    NodeStateRemoved(id, 164, "_Nodes_DEL_NodeStateRemoved", Common::LogLevel::Info, Common::TraceChannelType::Debug, Common::TraceKeywords::ForQuery, "{0}:{1} state is removed", "id", "dca_instance"),

    DeactivateNodeStatus(id, 165, "Status_DeactivateNode", Common::LogLevel::Info, "DeactivateNode {0}: Up={1}, Unprocessed={2}, FailoverUnitId={3}, IsContextCompleted={4}", "id", "upReplicaCount", "unprocessedFailoverUnitCount", "failoverUnitId", "isContextCompleted"),
    DeactivateNodeFailure(id, 166, "Failure_DeactivateNode", Common::LogLevel::Warning, "Deactivation of node {0} failed with {1}.", "id", "error"),
    UpdateNodeSequenceNumberStale(id, 167, "Stale_UpdateNodeSequenceNumber", Common::LogLevel::Info, "Discarding stale UpdateNodeSequenceNumber request for node {0}", "nodeInstance"),
    PartitionNotificationSequenceNumberStale(id, 168, "Stale_PartitionNotificationSequenceNumber", Common::LogLevel::Info, "Discarding stale PartitionNotification request for node {0}", "nodeInstance"),

    NodeCounts(id, 169, "NodeCounts", Common::LogLevel::Info, "{0}", "nodeCounts"),

    DeactivateNodeCompletedOperational(Common::ExtendedEventMetadata::Create(L"NodeDeactivateCompleted", OperationalStateTransitionCategory), id, 170, "_NodesOps_DeactivateNodeCompletedOperational", Common::LogLevel::Info, id == Common::TraceTaskCodes::FM ? Common::TraceChannelType::Operational : Common::TraceChannelType::Debug, Common::TraceKeywords::Default, "Node Deactivation complete. NodeName : {1}, NodeInstance: {2}, EffectiveDeactivateIntent: {3}, AllBatchIdWithDeactivateIntent: {4}, StartTime: {5}", "eventInstanceId", "nodeName", "nodeInstance", "effectiveDeactivateIntent", "batchIdsWithDeactivateIntent", "startTime"),
    NodeUpOperational(Common::ExtendedEventMetadata::Create(L"NodeUp", OperationalStateTransitionCategory), id, 171, "_NodesOps_NodeUpOperational", Common::LogLevel::Info, id == Common::TraceTaskCodes::FM ? Common::TraceChannelType::Operational : Common::TraceChannelType::Debug, Common::TraceKeywords::Default, "Node is Up. NodeName : {1}, NodeInstance: {2}, LastNodeDownAt: {3}", "eventInstanceId", "nodeName", "nodeInstance", "lastNodeDownAt"),
    NodeDownOperational(Common::ExtendedEventMetadata::Create(L"NodeDown", OperationalStateTransitionCategory), id, 172, "_NodesOps_NodeDownOperational", Common::LogLevel::Error, id == Common::TraceTaskCodes::FM ? Common::TraceChannelType::Operational : Common::TraceChannelType::Debug, Common::TraceKeywords::Default, "Node is Down. NodeName : {1}, NodeInstance: {2}, LastNodeUpAt: {3}", "eventInstanceId", "nodeName", "nodeInstance", "lastNodeUpAt"),

    // These traces are very low volume and only written when a new Node shows up for the first time, or when it is removed. We capture as much details about the node in these traces and other traces can reference these.
    NodeAddedOperational(Common::ExtendedEventMetadata::Create(L"NodeAddedToCluster", OperationalStateTransitionCategory), id, 173, "_NodesOps_NodeAddedOperational", Common::LogLevel::Info, id == Common::TraceTaskCodes::FM ? Common::TraceChannelType::Operational : Common::TraceChannelType::Debug, Common::TraceKeywords::Default, "New Node Added. NodeName : {1}, NodeId: {2}, NodeInstance: {3}, NodeType: {4}, FabricVersion: {5}, IpAddressOrFQDN: {6}, NodeCapacities: {7}", "eventInstanceId", "nodeName", "nodeId", "nodeInstance", "nodeType", "fabricVersion", "ipAddressOrFQDN", "nodeCapacities"),
    NodeRemovedOperational(Common::ExtendedEventMetadata::Create(L"NodeRemovedFromCluster", OperationalStateTransitionCategory), id, 174, "_NodesOps_NodeRemovedOperational", Common::LogLevel::Info, id == Common::TraceTaskCodes::FM ? Common::TraceChannelType::Operational : Common::TraceChannelType::Debug, Common::TraceKeywords::Default, "Node Removed. NodeName : {1}, NodeId: {2}, NodeInstance: {3}, NodeType : {4}, FabricVersion: {5}, IpAddressOrFQDN: {6}, NodeCapacities: {7}", "eventInstanceId", "nodeName", "nodeId", "nodeInstance", "nodeType", "fabricVersion", "ipAddressOrFQDN", "nodeCapacities"),
    DeactivateNodeStartOperational(Common::ExtendedEventMetadata::Create(L"NodeDeactivateStarted", OperationalStateTransitionCategory), id, 175, "_NodesOps_DeactivateNodeStartOperational", Common::LogLevel::Info, id == Common::TraceTaskCodes::FM ? Common::TraceChannelType::Operational : Common::TraceChannelType::Debug, Common::TraceKeywords::Default, "Node Deactivation Started. NodeName : {1}, NodeInstance: {2}, BatchId: {3}, DeactivationIntent: {4}", "eventInstanceId", "nodeName", "nodeInstance", "batchId", "deactivateIntent")
    // Event id limit: 220
{
}

ServiceEventSource::ServiceEventSource(Common::TraceTaskCodes::Enum id) :
    ServiceCreated(id, 221, "_Services_ServiceCreated", Common::LogLevel::Info, Common::TraceChannelType::Debug, TRACE_KEYWORDS2(Default, ForQuery), "Service {0} inst {1} created with partition {2}", "id", "dca_instance", "partitionId"),
    ServiceAdded(id, 222, "Added_ServiceUpdate", Common::LogLevel::Info, "Service added: {1}\r\nCommit Duration = {2} ms, PLB Duration {3} ms", "id", "serviceInfo", "commitDuration", "plbDuration"),
    ServiceToBeDeleted(id, 223, "ServiceToBeDeleted", Common::LogLevel::Info, "Service marked as ToBeDeleted: {0}", "id"),
    ServiceDeleted(id, 224, "_Services_DEL_ServiceDeleted", Common::LogLevel::Info, Common::TraceChannelType::Debug, TRACE_KEYWORDS2(Default, ForQuery), "Service {0} instance {1} deleted", "id", "dca_instance"),

    // Only FM emits these as Operational traces
    ServiceCreatedOperational(Common::ExtendedEventMetadata::Create(L"ServiceCreated", OperationalLifeCycleCategory), id, 225, "_ServicesOps_ServiceCreatedOperational", Common::LogLevel::Info, id == Common::TraceTaskCodes::FM ? Common::TraceChannelType::Operational : Common::TraceChannelType::Debug, "Service Created: Service {1} partition {11} of ServiceType {2} created in Application {3} ApplicationType {4}.", "eventInstanceId", "serviceName", "serviceTypeName", "applicationName", "applicationTypeName", "serviceInstance", "isStateful", "partitionCount", "targetReplicaSetSize", "minReplicaSetSize", "servicePackageVersion", "partitionId"),
    ServiceDeletedOperational(Common::ExtendedEventMetadata::Create(L"ServiceDeleted", OperationalLifeCycleCategory), id, 226, "_ServicesOps_ServiceDeletedOperational", Common::LogLevel::Info, id == Common::TraceTaskCodes::FM ? Common::TraceChannelType::Operational : Common::TraceChannelType::Debug, "Service Deleted: Service {1} of ServiceType {2} deleted in Application {3} ApplicationType {4}.", "eventInstanceId", "serviceName", "serviceTypeName", "applicationName", "applicationTypeName", "serviceInstance", "isStateful", "partitionCount", "targetReplicaSetSize", "minReplicaSetSize", "servicePackageVersion"),

    ServiceRemoved(id, 227, "Removed_ServiceUpdate", Common::LogLevel::Info, "Service removed: {1}\r\nCommit Duration = {2} ms", "id", "serviceInfo", "commitDuration"),
    ServiceUpdate(id, 228, "ServiceUpdate", Common::LogLevel::Info, "Service updated: {1}\r\nCommit Duration = {2} ms, PLB Duration = {3} ms", "id", "serviceInfo", "commitDuration", "plbDuration"),
    CreateService_(id, 229, "CreateService_Service", Common::LogLevel::Noise, "CreateService for {1}", "id", "serviceDescription"),
    CreateServiceDuringRebuild(id, 230, "CreateServiceDuringRebuild_Service", Common::LogLevel::Info, "CreateServiceDuringRebuild for {1}", "id", "serviceDescription"),
    UpdateService(id, 231, "UpdateService_Service", Common::LogLevel::Info, "UpdateService for {1}, Added={2}, Removed={3}", "id", "serviceDescription", "added", "removed"),
    UpdateSystemService(id, 232, "UpdateSystemService_Service", Common::LogLevel::Info, "UpdateService for {1}", "id", "serviceUpdateDescription"),
    ServiceState(id, 233, "ServiceState", Common::LogLevel::Info, "{1}", "id", "serviceInfo"),
    ServiceUpdateFailure(id, 234, "ServiceUpdateFailure_Service", Common::LogLevel::Warning, "Update of service {0} failed with {1}. Commit Duration = {2} ms, PLB Duration = {3} ms", "id", "error", "commitDuration", "plbDuration"),

    UpdatedHealthSequence(id, 235, "UpdatedHealthSequence_Service", Common::LogLevel::Info, "Updated health sequence for {1}\r\nCommit Duration = {2} ms", "id", "serviceInfo", "commitDuration"),
    UpdateHealthSequenceFailed(id, 236, "UpdateHealthSequenceFailed_Service", Common::LogLevel::Warning, "Update health sequence failed with {2}: {1}\r\nCommit Duration = {3} ms", "id", "serviceInfo", "error", "commitDuration"),
    AppUpdateFailure(id, 237, "AppUpdateFailure", Common::LogLevel::Warning, "Update of application {1} failed with {2}\r\nCommit Duration = {3} ms, PLB Duration = {4} ms", "id", "applicationId", "error", "commitDuration", "plbDuration"),

    ServiceCounts(id, 238, "ServiceCounts", Common::LogLevel::Info, "{0}", "serviceCounts"),

    LookupTableBroadcast(id, 239, "Broadcast_LookupTable", Common::LogLevel::Info, "Broadcasting ServiceTableUpdate: {0}", "broadcastBody"),
    LookupTableBroadcastRanges(id, 240, "Ranges_LookupTable", Common::LogLevel::Info, "Current VersionRangeCollection: {0}, broadcast excluding ranges: {1}", "versionRangeCollection", "excludingRanges")

    // Event id limit: 255
{
}

EventSource::EventSource(Common::TraceTaskCodes::Enum id) :
    Activated(id, 4, "Activated", Common::LogLevel::Info, "FM {0} is Activated on node {1}:{2}.", "id", "nodeId", "instanceId"),
    Deactivated(id, 5, "Deactivated", Common::LogLevel::Info, "FM {0} is Deactivated on node {1}:{2}.", "id", "nodeId", "instanceId"),
    Ready(id, 6, "Ready", Common::LogLevel::Info, "FM {0} is Ready on node {1}:{2}. Load time: {3}.", "id", "nodeId", "instanceId", "loadTime"),

    Nodes(id, 7, "Nodes", Common::LogLevel::Info, "Up Nodes: {0} {1}-{2} of {3}", "nodes", "first", "last", "total"),
    Movement(id, 8, "Movement", Common::LogLevel::Info, "Prepare to move FT {0} service {1} [{2}-{3}] partition name {4} role {5} from node {6} to {7}", "id", "service", "low", "high", "partition", "role", "from", "to"),
    SwapPrimary(id, 9, "SwapPrimary", Common::LogLevel::Info, "Prepare to swap primary FT {0} service {1} [{2}-{3}] partition name {4} from node {5} to {6}", "id", "service", "low", "high", "partition", "from", "to"),
    Drop(id, 10, "Drop", Common::LogLevel::Info, "Prepare to drop FT {0} service {1} [{2}-{3}] partition name {4} on node {5} role {6}", "id", "service", "low", "high", "partition", "nodeId", "role"),

    FMReplica(id, 11, "FMReplica", Common::LogLevel::Info, "{1} {2} {3}:{4} {5} {6} {7}/{8}\r\n", "contextSequenceId", "state", "node", "replicaId", "replicaInstance", "serviceUpdateVersion", "version", "lastUpDownTime", "lastUpdated"),
    FMFailoverUnit(id, 12, "FMFailoverUnit", Common::LogLevel::Info, "{1} {2} {3} {4} {5} {6} {7} {8} {9} {10} {11}\r\n{12}", "contextSequenceId", "serviceName", "targetReplicaSetSize", "minReplicaSetSize", "description", "flag", "version", "lookupVersion", "healthSequence", "lsn", "isPersistencePending", "lastUpdated", "replicas"),
    StateMachineAction(id, 13, "StateMachineAction", Common::LogLevel::Info, "{1}\r\n", "contextSequenceId", "action"),
    QueueCounts(id, 14, "QueueCounts", Common::LogLevel::Info, "{0}", "queueCounts"),

    ClusterInPauseState(id, 15, "ClusterInPauseState", Common::LogLevel::Warning, "Cluster is in pause state. UpNodeCount = {0}", "count"),
    ClusterEndPauseState(id, 16, "ClusterEndPauseState", Common::LogLevel::Warning, "Cluster has recovered from pause state. UpNodeCount = {0}", "count"),
    EndpointsUpdated(id, 20, "EndpointUpdate_Endpoint", Common::LogLevel::Info, "Replica on node {1} updated endpoints for {2}:{3} at {4}\r\ns: {5}\r\nr: {6}", "id", "nodeInstance", "replicaId", "instanceId", "tag", "servicelocation", "replicatorEndpoint"),

    PeriodicTaskBegin(id, 21, "TaskBegin_BG", Common::LogLevel::Info, "{0}: {1} periodic task started", "fmId", "task"),
    PeriodicTaskBeginNoise(id, 22, "TaskBeginNoise_BG", Common::LogLevel::Noise, "{0}: {1} periodic task started", "fmId", "task"),
    FTPeriodicTaskEnd(id, 23, "BGTaskEnd_BG", Common::LogLevel::Info, "{0}: FT BackgroundManager periodic task ended: IsEnumerationAborted={1}, Unprocessed={2}, Actions={3}, Duration={4} ms", "fmId", "isEnumertionAborted", "failed", "actions", "duration"),

    BackgroundEnumerationAborted(id, 24, "BGEnumAbort_BG", Common::LogLevel::Info, "Background enumeration aborted: IsActive={0}, IsRescheduled={1}, Actions={2}", "isActive", "isRescheduled", "actions"),
    BackgroundThreadStart(id, 25, "BGThreadStart_BG", Common::LogLevel::Info, "Background thread started"),
    BackgroundThreadEndStatistics(id, 26, "BGThreadEndStat_BG", Common::LogLevel::Info, "Background thread ended: Enumerated={0}, Unprocessed={1}, AsyncCommits={2}, AsyncCompleted={3}, IsEnumerationCompleted={4}, IsThrottledThread={5}", "enumerated", "unprocessedFailoverUnits", "asyncCommits", "asyncCompleted", "IsEnumerationCompleted", "isThrottledThread"),
    BackgroundThreadIterationEnd(id, 27, "BGThreadIterationEnd_BG", Common::LogLevel::Info, "Background iteration completed: Enumerated={0}, Unprocessed={1}, AsyncCommits={2}, IsEnumerationAborted={3}", "enumerated", "unprocessedFailoverUnits", "asyncCommits", "IsEnumerationAborted"),
    BackgroundThreadContextCompleted(id, 28, "BGThreadContextCompleted_BG", Common::LogLevel::Info, "Context {0}: IsCompleted={1}", "contextId", "isCompleted"),

    FailoverUnitCounts(id, 29, "FailoverUnitCounts", Common::LogLevel::Info, "{0}\r\nIsContextComplete={1}", "failoverUnitCounts", "isContextComplete"),
    PromoteSecondary(id, 30, "PromoteSecondary", Common::LogLevel::Info, "Prepare to promote FT {0} service {1} [{2}-{3}] partition name {4} on node {5}", "id", "service", "low", "high", "partition", "nodeId"),
    VoidMovement(id, 31, "VoidMovement", Common::LogLevel::Info, "Prepare to cancel upgrade flags for FT {0} service {1} [{2}-{3}] partition name {4} on node {5}", "id", "service", "low", "high", "partition", "nodeId"),
    PlbFunctionCallSlow(id, 32, "PlbFunctionCall", Common::LogLevel::Warning, "PLB function {0} took {1} ms", "id", "duration"),
    CreateApplicationSuccess(id, 33, "CreateApplication_Success", Common::LogLevel::Info, "Application added: {1}\r\nCommit Duration = {2} ms", "id", "applicationInfo", "commitDuration"),
    AppRemoved(id, 34, "Removed_AppUpdate", Common::LogLevel::Info, "Application removed: {1}\r\nCommit Duration = {2} ms, PLB Duration = {3} ms", "id", "applicationInfo", "commitDuration", "plbDuration"),

    AppUpgradeInProgress(id, 35, "InProgress_AppUpgrade", Common::LogLevel::Info, "Upgrade for {0} on domain {1} still in progress: IsContextCompleted={2}, Unprocessed={3}, Ready={4}, Pending={5}, Waiting={6}, Cancel={7}, NotReady={8}, PLBSafetyCheckStatus={9}", "id", "upgradeDomain", "isContextCompleted", "unprocessedFailoverUnitCount", "readyCount", "pendingCount", "waitingCount", "cancelCount", "notReadyCount", "isPLBSafetyCheckDone"),
    FabricUpgradeInProgress(id, 36, "InProgress_FabricUpgrade", Common::LogLevel::Info, "FabricUpgrade on domain {0} still in progress: IsContextCompleted={1}, Unprocessed={2}, Ready={3}, Pending={4}, Waiting={5}, Cancel={6}, NotReady={7}, IsSafeToUpgrade={8}", "upgradeDomain", "isContextCompleted", "unprocessedFailoverUnitCount", "readyCount", "pendingCount", "waitingCount", "cancelCount", "notReadyCount", "isSafeToUpgrade"),

    OnQueueFull(id, 37, "QueueFull_Failure", Common::LogLevel::Warning, "Ignoring message because {0} is full. QueueSize: {1}", "queueName", "queueSize"),
    OnQueueTimeout(id, 38, "Timeout_Failure", Common::LogLevel::Warning, "[{0}] Request timed out. Action: {1}", "messageId", "action"),

    PLBSafetyCheckForApplicationReceived(id, 39, "PLBSafetyCheckForApplicationReceived", Common::LogLevel::Info, "Received PLB safety check for app {0}", "appId"),
    PLBSafetyCheckForApplicationProcessed(id, 40, "PLBSafetyCheckForApplicationProcessed", Common::LogLevel::Info, "Processed PLB safety check for app {0} with error {1}", "appId", "error"),

    NodePeriodicTaskEnd(id, 41, "BGTaskEnd_BGEndNode", Common::LogLevel::Info, "{0}: Node periodic task ended in {1}:\r\n{2}", "fmId", "duration", "nodePeriodicTaskCounts"),
    ServicePeriodicTaskEnd(id, 42, "BGTaskEnd_BGEndService", Common::LogLevel::Info, "{0}: Service periodic task ended in {1}:\r\n{2}", "fmId", "duration", "servicePeriodicTaskCounts"),
    CreateContextsPeriodicTaskEnd(id, 43, "BGTaskEnd_BGEndCreateContexts", Common::LogLevel::Info, "{0}: Periodic task create contexts ended in {1}: Contexts={2}, ApplicationUpgradeContexts={3}", "fmId", "duration", "contexts", "applicationUpgradeContexts"),
    ServiceContextsPeriodicTaskEnd(id, 44, "BGTaskEnd_BGEndServiceContexts", Common::LogLevel::Info, "{0}: Periodic task create service contexts ended in {1}: {2}", "fmId", "duration", "serviceContextCounts"),
    FailoverUnitContextsPeriodicTaskEnd(id, 45, "BGTaskEnd_BGEndFTContexts", Common::LogLevel::Info, "{0}: Periodic task create failover unit contexts ended in {1}.", "fmId", "duration", "addedHealthReportContext"),

    Movements(id, 46, "Movements", Common::LogLevel::Info, "{0}: Processing {1} movements", "id", "count")

    // Event id limit: 49
{
}
