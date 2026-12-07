#pragma once

// Runs the deferred static constructors of a REL module (by name, e.g. "d_a_npc_tc") the first
// time it is "linked". Unknown names are ignored.
void pc_rel_link_module(const char* moduleName);
