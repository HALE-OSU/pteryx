#pragma once

/**
 * Two responsibilities:
 *
 * 1. Read in the configuration file as a text string from long-term
 * (non-volatile) memory
 *
 * 2. Write a configuration file to long-term (non-volatile) memory
 */

#ifdef ENV_FAKE
#include "fake_config_loader.h"
#else
#include "real_config_loader.h"
#endif
