// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FormatHandler.h"
#include "Common/ScopedHeap.h"

import std;
import opensf.common.error;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.fabrictypes.internal;
import opensf.servicemodel.upgrades;

using namespace Common;

using namespace Management::ClusterManager;

InfrastructureTaskDescription::InfrastructureTaskDescription()
    : srcPartitionId_()
    , taskInstance_()
    , nodeTasks_()
    , asyncAck_(false)
{
}

InfrastructureTaskDescription::InfrastructureTaskDescription(InfrastructureTaskDescription && other)
    : srcPartitionId_(std::forward<Guid>(other.srcPartitionId_))
    , taskInstance_(std::forward<TaskInstance>(other.taskInstance_))
    , nodeTasks_(std::forward<std::vector<NodeTaskDescription>>(other.nodeTasks_))
    , asyncAck_(std::forward<bool>(other.asyncAck_))
{
}

InfrastructureTaskDescription::InfrastructureTaskDescription(
    std::wstring const & taskId,
    std::uint64_t instanceId)
    : srcPartitionId_()
    , taskInstance_(taskId, instanceId)
    , nodeTasks_()
    , asyncAck_(false)
{
}

InfrastructureTaskDescription::InfrastructureTaskDescription(
    std::wstring const & taskId,
    std::uint64_t instanceId,
    std::vector<NodeTaskDescription> && nodeTasks)
    : srcPartitionId_()
    , taskInstance_(taskId, instanceId)
    , nodeTasks_(std::move(nodeTasks))
    , asyncAck_(false)
{
}

bool InfrastructureTaskDescription::operator == (InfrastructureTaskDescription const & other) const
{
    bool matched = (srcPartitionId_ == other.srcPartitionId_);
    if (!matched) { return matched; }

    matched = (taskInstance_ == other.taskInstance_);
    if (!matched) { return matched; }

    matched = this->AreNodeTasksEqual(other);

    // do not match notify, which is just a behavioral flag

    return matched;
}

bool InfrastructureTaskDescription::operator != (InfrastructureTaskDescription const & other) const
{
    return !(*this == other);
}

bool InfrastructureTaskDescription::AreNodeTasksEqual(InfrastructureTaskDescription const & other) const
{
    bool matched = (nodeTasks_.size() == other.nodeTasks_.size());

    if (matched)
    {
        for (std::size_t ix = 0; ix < nodeTasks_.size(); ++ix)
        {
            if (nodeTasks_[ix] != other.nodeTasks_[ix])
            {
                matched = false;
                break;
            }
        }
    }

    return matched;
}

ErrorCode InfrastructureTaskDescription::FromPublicApi(FABRIC_INFRASTRUCTURE_TASK_DESCRIPTION const & publicDescription)
{
    srcPartitionId_ = Guid(publicDescription.SourcePartitionId);

    std::wstring id;
    auto hr = StringUtility::LpcwstrToWstring(publicDescription.TaskId, false, id);
    if (hr < 0) { return ErrorCode::FromHResult(hr); }

    std::uint64_t instance = publicDescription.InstanceId;

    taskInstance_ = TaskInstance(id, instance);

    std::vector<NodeTaskDescription> nodeTasks;
    FABRIC_NODE_TASK_DESCRIPTION_LIST * taskList = publicDescription.NodeTasks;

    if (taskList != nullptr)
    {
        int taskCount = taskList->Count;
        FABRIC_NODE_TASK_DESCRIPTION const * taskDescription = taskList->Items;

        for (auto ix=0; ix<taskCount; ++ix, ++taskDescription)
        {
            std::wstring nodeName;
            hr = StringUtility::LpcwstrToWstring(taskDescription->NodeName, false, nodeName);
            if (hr < 0) { return ErrorCode::FromHResult(hr); }

            nodeTasks.push_back(NodeTaskDescription(std::move(nodeName), NodeTask::FromPublicApi(taskDescription->TaskType)));
        }
    }

    nodeTasks_.swap(nodeTasks);

    // Sort for efficient == implementation
    std::sort(nodeTasks_.begin(), nodeTasks_.end(),
        [] (NodeTaskDescription const & left, NodeTaskDescription const & right) { return (left < right); });

    // Trim duplicate tasks by NodeName
    nodeTasks_.erase(
        std::unique(nodeTasks_.begin(), nodeTasks_.end(),
            [] (NodeTaskDescription const & left, NodeTaskDescription const & right) { return (left.NodeName == right.NodeName); }),
        nodeTasks_.end());

    return ErrorCodeValue::Success;
}

void InfrastructureTaskDescription::ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_INFRASTRUCTURE_TASK_DESCRIPTION & result) const
{
    result.SourcePartitionId = srcPartitionId_.AsGUID();

    result.TaskId = heap.AddString(taskInstance_.Id);
    result.InstanceId = taskInstance_.Instance;

    result.NodeTasks = heap.AddItem<FABRIC_NODE_TASK_DESCRIPTION_LIST>().GetRawPointer();
    result.NodeTasks->Count = static_cast<std::uint32_t>(nodeTasks_.size());
    result.NodeTasks->Items = heap.AddArray<FABRIC_NODE_TASK_DESCRIPTION>(result.NodeTasks->Count).GetRawArray();

    for (std::uint32_t ix=0; ix<result.NodeTasks->Count; ++ix)
    {
        FABRIC_NODE_TASK_DESCRIPTION & taskDescription = const_cast<FABRIC_NODE_TASK_DESCRIPTION &>(result.NodeTasks->Items[ix]);

        taskDescription.NodeName = heap.AddString(nodeTasks_[ix].NodeName);
        taskDescription.TaskType = NodeTask::ToPublicApi(nodeTasks_[ix].TaskType);
    }
}

void InfrastructureTaskDescription::WriteTo(Common::TextWriter& w, Common::FormatOptions const &) const
{
    w.Write("Task[{0} {1} ack = {2} src = {3}]", taskInstance_, nodeTasks_, asyncAck_, srcPartitionId_);
}

std::string InfrastructureTaskDescription::AddField(Common::TraceEvent & traceEvent, std::string const & name)
{
    std::string format = "Task[{0} {1} ack = {2} src = {3}]";
    std::size_t index = 0;

    traceEvent.AddEventField<TaskInstance>(format, name + ".taskInstance", index);
    traceEvent.AddEventField<std::vector<NodeTaskDescription>>(format, name + ".tasks", index);
    traceEvent.AddEventField<bool>(format, name + ".ack", index);
    traceEvent.AddEventField<Guid>(format, name + ".src", index);

    return format;
}

void InfrastructureTaskDescription::FillEventData(Common::TraceEventContext & context) const
{
    context.Write<TaskInstance>(taskInstance_);
    context.Write<std::vector<NodeTaskDescription>>(nodeTasks_);
    context.Write<bool>(asyncAck_);
    context.Write<Guid>(srcPartitionId_);
}

void InfrastructureTaskDescription::UpdateTaskInstance(std::uint64_t instance)
{
    taskInstance_ = TaskInstance(taskInstance_.Id, instance);
}

void InfrastructureTaskDescription::UpdateDoAsyncAck(bool value)
{
    asyncAck_ = value;
}
