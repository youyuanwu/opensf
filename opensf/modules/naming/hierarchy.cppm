module;

#include "Common/NamingUri.h"
#include "ServiceModel/naming/UserServiceState.h"
#include "Naming/HierarchyNameState.h"
#include "Naming/HierarchyNameData.h"
#include "Naming/NameData.h"
#include "Naming/namepropertykey.h"
#include "Naming/PendingNamesHierarchy.h"

export module opensf.naming.hierarchy;

export namespace Common { using ::Common::NamingUri; }

export namespace Naming
{
    using ::Naming::HierarchyNameData;
    using ::Naming::NameData;
    using ::Naming::NamePropertyKey;
    using ::Naming::PendingNamesHierarchy;
}
