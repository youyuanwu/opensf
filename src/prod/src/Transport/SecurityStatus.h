#pragma once

#include "Common/Win32Types.h"

namespace Transport
{
    // SECURITY_STATUS includes informational results such as SEC_I_CONTINUE_NEEDED.
    using SecurityStatus = Common::Win32Long;
}
