#pragma once
// Force-included into every REL actor TU on PC (see CMakeLists.txt).
//
// On the GameCube each actor lives in a REL whose static constructors run when the REL is linked
// (cDyl_Link), i.e. when the game first needs that actor. Linked statically, they would all run
// at process start, before the game is set up (some read stage or save data). CMake gives every
// module's TUs WWREL_SECTION=".wwrel$<module>~1", which moves their initializers into a section
// that pc_rel_link_module() (pc/src/rel_init.cpp) runs when the module is linked.
#if defined(_MSC_VER) && defined(__cplusplus) && defined(WWREL_SECTION)
#pragma warning(disable : 4075)
#pragma init_seg(WWREL_SECTION)
#endif
