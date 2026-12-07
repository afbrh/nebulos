// The game's entry point lives in src/m_Do/m_Do_main.cpp (aurora_main, see aurora/main.h).
// This file only exists because CMake needs at least one source for the executable target;
// referencing the symbol pulls m_Do_main.obj out of the machine library.
extern "C" int aurora_main(int argc, char* argv[]);
extern "C" int (*const ww_force_link_main)(int, char*[]) = &aurora_main;
