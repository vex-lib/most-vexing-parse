#ifndef NIO_LANGUAGE_MEMORY_H
#define NIO_LANGUAGE_MEMORY_H

#include "vex.h"
#include "nio/mem.h"

MemoryArena *Language_arena();
fn Language_arenaShutdown();

#endif
