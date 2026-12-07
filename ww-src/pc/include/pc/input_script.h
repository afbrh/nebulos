#pragma once
#include <dolphin/pad.h>

// Applies the WWPC_INPUT test script to freshly read pad data (see pc/src/input_script.cpp).
void pc_apply_input_script(PADStatus* pads);
