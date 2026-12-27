#pragma once

#include "Common/StringResource.h"
#include "inc/resourceids.h"

#define GET_STORE_RC(ResourceName) Common::StringResource::Get(IDS_STORE_##ResourceName)
