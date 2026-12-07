#pragma once
// PC developer tools (testing aids, off unless their environment variable is set).

struct scene_class;

// WWPC_WARP=stage[,room[,point[,layer]]]: once the boot data is loaded, skip the title and start a
// fresh game directly in that stage. Called by the logo scene; returns true when it took over.
bool pc_dev_warp(scene_class* scene);

// WWPC_WARP_CYCLE endurance test (see pc/src/dev/warp.cpp). Called by the play scene each frame.
void pc_dev_warp_cycle(scene_class* scene);
