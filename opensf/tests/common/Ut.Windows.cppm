module;
// bext-ut reads the CRT's __argc and __argv, which import std does not expose.
#include <stdlib.h>

export module boost.ut;
export import std;

#define BOOST_UT_CXX_MODULES 1
#include "boost/ut.hpp"
