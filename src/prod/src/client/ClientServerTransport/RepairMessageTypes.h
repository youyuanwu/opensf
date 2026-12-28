#pragma once

#include "ServiceMessageTypes.h"
#ifdef OPENSF_IMPORT_COMPONENTS
import opensf.node.services;
#else
#include "Management/RepairManager/RepairTaskTypes.h"
#include "Management/RepairManager/ApproveRepairTaskMessageBody.h"
#include "Management/RepairManager/CancelRepairTaskMessageBody.h"
#include "Management/RepairManager/DeleteRepairTaskMessageBody.h"
#include "Management/RepairManager/UpdateRepairTaskMessageBody.h"
#include "Management/RepairManager/UpdateRepairTaskHealthPolicyMessageBody.h"
#endif
#include "RepairManagerTcpMessage.h"
