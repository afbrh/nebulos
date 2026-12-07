#pragma once
// PC shim: TWW SDK header layout -> Aurora.
#include <dolphin/dvd.h>

// TWW SDK type names.
typedef DVDDir DVDDirectory;
typedef DVDDirEntry DVDDirectoryEntry;

#ifndef DVDGetLength
#define DVDGetLength(fi) (fi)->length
#endif
