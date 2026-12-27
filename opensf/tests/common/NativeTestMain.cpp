#ifdef SF_TEST_LOAD_CONFIG
#include "Common/Config.h"
#endif

import boost.ut;
#ifdef SF_TEST_LOAD_TRACING
import opensf.common.tracing;
#endif

int main(int argc, char const ** argv)
{
#ifdef SF_TEST_LOAD_CONFIG
    Common::Config config;
#ifdef SF_TEST_LOAD_TRACING
    Common::TraceProvider::LoadConfiguration(config);
#endif
#endif
    return boost::ut::cfg<boost::ut::override>.run({.argc = argc, .argv = argv});
}
