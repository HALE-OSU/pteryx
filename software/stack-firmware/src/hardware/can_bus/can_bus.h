#pragma once

#ifdef ENV_FAKE
#include "fake_can_bus.h"
#else
#include "real_can_bus.h"
#endif
