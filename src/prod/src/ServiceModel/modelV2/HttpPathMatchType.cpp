//------------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation. All rights reserved.
//------------------------------------------------------------------------------

#include "ServiceModel/modelV2/HttpPathMatchType.h"
#include "Common/TextWriter.h"
#include "Common/VariableArgument.h"

namespace ServiceModel
{
    namespace ModelV2
    {
        namespace PathMatchType
        {
            void WriteToTextWriter(Common::TextWriter & w, Enum const & e)
            {
                switch (e)
                {
                    case Enum::Invalid: w << "Invalid"; return;
                    case Enum::Prefix: w << "Prefix"; return;
                }
                w << "PathMatchType({0}" << static_cast<int>(e) << ')';
            }
        }
    }
}
