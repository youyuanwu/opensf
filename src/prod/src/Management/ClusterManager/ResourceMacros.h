#pragma once

#include "Common/StringResource.h"
#include "inc/resourceids.h"

#define GET_RC( ResourceName ) \
    Common::StringResource::Get( IDS_CM_##ResourceName )
