#pragma once
// PC-only gameplay conveniences ("mods"). Each can be turned off with an environment variable.

// Opening skip: the legend scroll that plays when a new game starts can be skipped with A.
// Call once per frame from the opening scene with whether skipping is allowed yet; it shows the
// "A Skip" prompt and returns true on the frame A is pressed. WWPC_SKIP_OPENING=0 turns it off.
bool pc_mod_openingSkip(bool ready);
// Call from the opening scene's draw, after its own 2D, to show the prompt on top.
void pc_mod_openingSkipDraw();
