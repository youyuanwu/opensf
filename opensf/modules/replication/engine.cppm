module;

#include "Reliability/Replication/ReplicatorTypes.h"

export module opensf.replication.engine;
import std;

// Parse the callback constructor before COM operations pass lambdas to Begin*.
using Completion = void (*)(Common::AsyncOperationSPtr const &);
template std::function<void(Common::AsyncOperationSPtr const &)>::function(Completion);

export namespace Reliability::ReplicationComponent
{
    using ::Reliability::ReplicationComponent::Replicator;
}
