#pragma once

namespace Federation
{
    struct NodeInstance;
    class RoutingTable;

    // A local observation, not a substitute for a NodeDown notification.
    bool IsMissingFromNeighborhood(RoutingTable const & table, NodeInstance const & instance);
}
