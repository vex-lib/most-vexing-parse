#include "vex.h"
#include "nio/parse_memory.h"

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: ParseMemory
 * ============================================================================
 * Repository-scoped MemoryArena owner for most-vexing-parse (worktree/vex/parse).
 * Lazily draws an unbounded MemoryArena from re's MemoryPool on first use and
 * releases all owned pages cleanly on Parse_arenaShutdown().
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: ParseMemory (nio/parse_memory.c)
 * ============================================================================
 * --FIELDS-------------------------------
 * private  MemoryArena *s_parseArena  owns repo-wide MemoryArena, 1:1
 *
 * --FUNCTIONS----------------------------
 * public   Parse_arena                returns lazily initialized repo arena
 * public   Parse_arenaShutdown        destroys repo arena and resets handle
 * ============================================================================
 */

static MemoryArena *s_parseArena = nullptr;

/**
 * Returns the repository-owned MemoryArena for parse/, initializing it lazily.
 * @return non-null MemoryArena pointer, or nullptr if pool allocation fails
 */
MemoryArena *Parse_arena()
{
    if (!s_parseArena)
        s_parseArena = MemoryArena();

    return s_parseArena;
}

/**
 * Destroys the repository-owned MemoryArena and resets the static handle.
 */
fn Parse_arenaShutdown()
{
    if (!s_parseArena)
        return;

    MemoryArena_destroy(s_parseArena);
    s_parseArena = nullptr;
}
