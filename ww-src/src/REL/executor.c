#include "REL/executor.h"

#if !TARGET_PC // RELs are linked statically into the PC executable.

void _prolog(void) {
    ModuleConstructorsX(_ctors);
    ModuleProlog();
}

void _epilog(void) {
    ModuleEpilog();
    ModuleDestructorsX(_dtors);
}

void _unresolved(void) {
    ModuleUnresolved();
}
#endif
