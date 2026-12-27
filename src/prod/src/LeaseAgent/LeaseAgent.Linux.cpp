#include "LeaseAgent/LeaseAgent.h"

import std;

// The in-process Linux driver has no disk-probe heartbeat.
void LeaseWrapper::LeaseAgent::TryStartHeartbeat()
{
}

void LeaseWrapper::LeaseAgent::StopHeartbeat()
{
}
