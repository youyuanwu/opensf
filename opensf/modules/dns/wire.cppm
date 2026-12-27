module;

#include "Management/DnsService/src/DnsParser/DnsMessageHeader.h"

export module opensf.dns.wire;

export namespace DNS
{
    using ::DNS::BinaryReader;
    using ::DNS::BinaryWriter;

    namespace DnsMessageHeader
    {
        using ::DNS::DnsMessageHeader::Deserialize;
        using ::DNS::DnsMessageHeader::Serialize;
    }
}
