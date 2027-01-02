module;

#include "Management/RepairManager/RepairTaskTypes.h"

export module opensf.repair.records;

export namespace Management::RepairManager
{
    using ::Management::RepairManager::NodeImpact;
    using ::Management::RepairManager::RepairTaskHistory;

    namespace NodeImpactLevel
    {
        using ::Management::RepairManager::NodeImpactLevel::Enum;
        using enum ::Management::RepairManager::NodeImpactLevel::Enum;
        using ::Management::RepairManager::NodeImpactLevel::EnumFromString;
        using ::Management::RepairManager::NodeImpactLevel::EnumToString;
        using ::Management::RepairManager::NodeImpactLevel::FromPublicApi;
        using ::Management::RepairManager::NodeImpactLevel::ToPublicApi;
        using ::Management::RepairManager::NodeImpactLevel::WriteToTextWriter;
    }

    namespace RepairTaskState
    {
        using ::Management::RepairManager::RepairTaskState::Enum;
        using enum ::Management::RepairManager::RepairTaskState::Enum;
        using ::Management::RepairManager::RepairTaskState::operator|=;
        using ::Management::RepairManager::RepairTaskState::operator&;
    }
}
