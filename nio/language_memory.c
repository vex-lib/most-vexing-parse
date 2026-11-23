#include "vex.h"
#include "nio/language_memory.h"

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: LanguageMemory (language/nio/language_memory.c)
 * ============================================================================
 * Per-library MemoryArena owner for Language, backed by Relational Engine's
 * MemoryPool. Starts at zero OS pages and grows on demand until OOM.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * MODULE: LanguageMemory (nio/language_memory)
 * ============================================================================
 * Lazily creates and shuts down Language's dedicated MemoryArena.
 * ============================================================================
 */

static MemoryArena *s_languageArena = nullptr;

/** Lazily create and return Language's page-pooled MemoryArena. */
MemoryArena *Language_arena() {
    if (s_languageArena == nullptr)
        s_languageArena = MemoryArena();
    return s_languageArena;
}

/** Destroy Language's MemoryArena and return all pages to MemoryPool. */
fn Language_arenaShutdown() {
    if (s_languageArena != nullptr) {
        MemoryArena_destroy(s_languageArena);
        s_languageArena = nullptr;
    }
}
