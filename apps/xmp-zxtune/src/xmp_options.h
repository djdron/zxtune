#pragma once

#include <xmpfunc.h>

// Should be called before the first use of ZXTune, because the list of enabled formats is created once
void LoadOptions(XMPFUNC_REGISTRY* registry);

// Changed every time when the options are applied, can be called from any thread
unsigned OptionsVersion();
