module;

#include <opensf/fabric_client.h>

export module opensf.client;
export import opensf.async;

export namespace opensf
{
    using ::opensf::fabric_client;
    using ::opensf::node_list;
}
