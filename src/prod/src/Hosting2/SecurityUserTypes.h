#pragma once

#ifndef OPENSF_IMPORT_COMPONENTS
#include "Common/AccessToken.h"
#endif
#include "Common/AssertWF.h"
#ifndef OPENSF_IMPORT_COMPONENTS
#include "Common/FabricSerialization.h"
#include "Common/Global.h"
#include "Common/RwLock.h"
#include "Common/ScopedHeap.h"
#include "Common/TextTraceComponent.h"
#include "Common/X509StoreLocation.h"
#include "Common/XmlReader.h"
#include "Common/XmlWriter.h"
#include "ServiceModel/PublicFabricTypes.h"
#include "ServiceModel/NTLMAuthenticationPolicyDescription.h"
#include "ServiceModel/SecurityPrincipalAccountType.h"
#include "ServiceModel/SecurityUserDescription.h"
#endif
#include "Hosting2/ProcessPointers.h"
#include "Hosting2/ISecurityPrincipal.h"
#include "Hosting2/SecurityUser.h"
