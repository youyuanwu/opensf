module;

#include "Common/TextWriter.h"
#include "Common/VariableArgument.h"
#include "Common/Bique.h"
#include "Common/IoBuffers.h"
#include "Transport/ByteBique.h"
#include "Transport/BiqueChunkIterator.h"
#include "Transport/BiqueRangeStream.h"
#include "Transport/BiqueWriteStream.h"

export module opensf.transport.buffers;

export namespace Common
{
    using ::Common::const_buffer;
}

export namespace Transport
{
    using ::Transport::ByteBique;
    using ::Transport::ByteBiqueIterator;
    using ::Transport::ByteBiqueConstIterator;
    using ::Transport::ByteBiqueRange;
    using ::Transport::EmptyByteBique;
    using ::Transport::EmptyByteBiqueRange;
    using ::Transport::BiqueChunkIterator;
    using ::Transport::BiqueRangeStream;
    using ::Transport::BiqueWriteStream;
    using ::Transport::TransportObject;
}
