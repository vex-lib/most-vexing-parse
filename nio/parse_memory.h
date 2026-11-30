#ifndef PARSE_NIO_PARSE_MEMORY_H
#define PARSE_NIO_PARSE_MEMORY_H

#include "vex.h"
#include "re/nio/mem.h"

MemoryArena *Parse_arena();
fn Parse_arenaShutdown();

#endif
