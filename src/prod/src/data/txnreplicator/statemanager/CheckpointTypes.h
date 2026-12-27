#pragma once

#include "MetadataTypes.h"

#include "CheckpointFileProperties.h"
#include "CheckpointFileBlocks.h"

namespace Data
{
    namespace StateManager
    {
        // CheckpointFile requires
        class SerializableMetadataEnumerator;
        class CheckpointFileAsyncEnumerator;
    }
}

#include "CheckpointFileAsyncEnumerator.h"
#include "CheckpointFile.h"
#include "SerializableMetadataEnumerator.h"
