#include <KGuid.h>

import opensf.guid;

void KGuid::CreateNew()
{
    Set(opensf::new_guid());
}
