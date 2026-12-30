module;

#include <opensf/fabric_runtime.h>
#include <opensf/key_value_store.h>

export module opensf.runtime;
export import opensf.async;

export namespace opensf::detail
{
    using ::opensf::detail::construct_service;
    using ::opensf::detail::stateless_factory;
}

export namespace opensf
{
    using ::opensf::key_value_item;
    using ::opensf::key_value_store;
    using ::opensf::open_mode;
    using ::opensf::replica_role;
    using ::opensf::replicator;
    using ::opensf::runtime;
    using ::opensf::service_context;
    using ::opensf::service_scheduler;
    using ::opensf::stateful_partition;
    using ::opensf::stateful_service;
    using ::opensf::stateless_partition;
    using ::opensf::stateless_service;
    using ::opensf::transaction;
}
