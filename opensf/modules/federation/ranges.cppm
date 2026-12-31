// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <vector>

namespace Common { class TextWriter; class FormatOptions; }
namespace Federation { struct NodeId; struct NodeIdRange; }

export module opensf.federation.ranges;
import std;

export namespace Federation
{
    class NodeIdRangeTable
    {
    public:
        NodeIdRangeTable();

        ~NodeIdRangeTable();

        void AddRange(NodeIdRange const & range);

        __declspec (property(get=get_AreAllRangesReceived)) bool AreAllRangesReceived;

        bool get_AreAllRangesReceived() const;

        std::vector<NodeIdRange>::const_iterator begin() const;
        std::vector<NodeIdRange>::const_iterator end() const;

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;

    private:
        std::vector<NodeIdRange> rangesNotReceived_;

        void InternalAddRange(NodeId const & rangeStart, NodeId const & rangeEnd);
    };
}

