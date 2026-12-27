#pragma once

#include "Common/StringResource.h"
#include "resources/Resources.h"

#define GET_RC( ResourceName ) \
    Common::StringResource::Get( IDS_CM_##ResourceName )
