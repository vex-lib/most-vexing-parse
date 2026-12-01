#include "vex.h"
#include "sequence/sequence.h"
#include "nio/parse_memory.h"
#include "re/primitive/vex-string.h"

#include <string.h>

;;DEFINITION
/**
 * ============================================================================
 * DEFINITION: VarSequence
 * ============================================================================
 * Pillar 2 of most-vexing-parse: per-file variable sequencing and lifetime
 * analyzer backed by Parse_arena(). Tracks local, static, and global variable
 * initialization, reads, re-references/mutations (int x = 4; x = 6;), pointer
 * aliases, heap allocations, frees, dereferences, branch/early-return state,
 * and scope exits to catch double-free, use-after-free, uninitialized reads,
 * null dereferences, and leaks without needing a third-party compiler.
 * ============================================================================
 */

;;OVERVIEW
/**
 * ============================================================================
 * CLASS: VarSequence (sequence/sequence.c)
 * ============================================================================
 * Chronological variable-sequence store and branch-aware lifetime analyzer.
 *
 * --FIELDS-------------------------------
 * private  SeqVarNode *vars       owns variable table, 1:N
 * private  u32 varCount           active variable count
 * private  u32 varCap             allocated variable capacity
 * private  SeqEvent *events       owns chronological event stream, 1:N
 * private  u32 eventCount         active event count
 * private  u32 eventCap           allocated event capacity
 * private  SeqDiagnostic *diags   owns diagnostic list, 1:N
 * private  u32 diagCount          active diagnostic count
 * private  u32 diagCap            allocated diagnostic capacity
 *
 * --CONSTRUCTORS-------------------------
 * public   VarSequence_0()        allocates empty variable sequence tracker
 *
 * --FUNCTIONS----------------------------
 * public   VarSequence_destroy    frees tables and struct
 * public   VarSequence_clear      resets variable, event, and diag counts
 * public   VarSequence_declareVar registers a variable in a scope
 * public   VarSequence_findVar    resolves variable id by scope and name
 * public   VarSequence_recordEvent appends a chronological variable event
 * public   VarSequence_emitDiag   appends a diagnostic directly
 * public   VarSequence_analyze    runs alias- and branch-aware safety pass
 * public   VarSequence_countDiagsOfKind counts diagnostics matching kind
 * public   SeqDiagKind_name       enum to display string
 *
 * --GETTERS------------------------------
 * public   VarSequence_varCount   returns tracked variable count
 * public   VarSequence_eventCount returns recorded event count
 * public   VarSequence_diagCount  returns emitted diagnostic count
 * public   VarSequence_varAt      returns variable node at index
 * public   VarSequence_eventAt    returns event at index
 * public   VarSequence_diagAt     returns diagnostic at index
 * ============================================================================
 */

;;GETTER
static SeqVarNode *VarSequence_varsField(const VarSequence *s)
{
    if (!s)
        return nullptr;

    return (*s).vars;
}

;;GETTER
u32 VarSequence_varCount(const VarSequence *s)
{
    if (!s)
        return 0u;

    return (*s).varCount;
}

;;GETTER
static u32 VarSequence_varCapField(const VarSequence *s)
{
    if (!s)
        return 0u;

    return (*s).varCap;
}

;;SETTER
static fn VarSequence_setVars(VarSequence *s, SeqVarNode *vars, u32 count, u32 cap)
{
    if (!s)
        return;

    (*s).vars = vars;
    (*s).varCount = count;
    (*s).varCap = cap;
}

;;GETTER
static SeqEvent *VarSequence_eventsField(const VarSequence *s)
{
    if (!s)
        return nullptr;

    return (*s).events;
}

;;GETTER
u32 VarSequence_eventCount(const VarSequence *s)
{
    if (!s)
        return 0u;

    return (*s).eventCount;
}

;;GETTER
static u32 VarSequence_eventCapField(const VarSequence *s)
{
    if (!s)
        return 0u;

    return (*s).eventCap;
}

;;SETTER
static fn VarSequence_setEvents(VarSequence *s, SeqEvent *events, u32 count, u32 cap)
{
    if (!s)
        return;

    (*s).events = events;
    (*s).eventCount = count;
    (*s).eventCap = cap;
}

;;GETTER
static SeqDiagnostic *VarSequence_diagsField(const VarSequence *s)
{
    if (!s)
        return nullptr;

    return (*s).diags;
}

;;GETTER
u32 VarSequence_diagCount(const VarSequence *s)
{
    if (!s)
        return 0u;

    return (*s).diagCount;
}

;;GETTER
static u32 VarSequence_diagCapField(const VarSequence *s)
{
    if (!s)
        return 0u;

    return (*s).diagCap;
}

;;SETTER
static fn VarSequence_setDiags(VarSequence *s, SeqDiagnostic *diags, u32 count, u32 cap)
{
    if (!s)
        return;

    (*s).diags = diags;
    (*s).diagCount = count;
    (*s).diagCap = cap;
}

static fn VarSequence_copyText(utf8 *dst, bytes cap, string src)
{
    if (!dst || cap == 0u)
        return;

    memset(dst, 0, cap);
    if (!src)
        return;

    bytes len = strlen(src);
    if (len >= cap)
        len = cap - 1u;

    if (len > 0u)
        memcpy(dst, src, len);

    dst[len] = 0u;
}

static fn VarSequence_propagateGroupState(SeqVarNode *vars, u32 varCount, u32 aliasGroup,
                                 SeqVarState nextState, ParseLocation freeLoc)
{
    for (u32 i = 0u; i < varCount; i++) {
        if (vars[i].aliasGroup == aliasGroup) {
            vars[i].state = nextState;
            if (nextState == SEQ_STATE_FREED)
                vars[i].freeLoc = freeLoc;
        }
    }
}

;;CONSTRUCTOR
VarSequence *VarSequence_0()
{
    VarSequence *s = (VarSequence*) MemoryArena_alloc(
        Parse_arena(), 0, sizeof(VarSequence));
    if (!s)
        return nullptr;

    memset(s, 0, sizeof(VarSequence));
    return s;
}

;;DECONSTRUCT
fn VarSequence_destroy(VarSequence *seq)
{
    if (!seq)
        return;

    SeqVarNode *vars = VarSequence_varsField(seq);
    SeqEvent *events = VarSequence_eventsField(seq);
    SeqDiagnostic *diags = VarSequence_diagsField(seq);
    if (vars)
        (discard) MemoryArena_free(Parse_arena(), vars);

    if (events)
        (discard) MemoryArena_free(Parse_arena(), events);

    if (diags)
        (discard) MemoryArena_free(Parse_arena(), diags);

    (discard) MemoryArena_free(Parse_arena(), seq);
}

/**
 * Resets all tracked variables, events, and diagnostics to zero.
 * @param seq target VarSequence
 */
fn VarSequence_clear(VarSequence *seq)
{
    if (!seq)
        return;

    VarSequence_setVars(seq, VarSequence_varsField(seq), 0u, VarSequence_varCapField(seq));
    VarSequence_setEvents(seq, VarSequence_eventsField(seq), 0u, VarSequence_eventCapField(seq));
    VarSequence_setDiags(seq, VarSequence_diagsField(seq), 0u, VarSequence_diagCapField(seq));
}

/**
 * Declares a new variable inside scopeId or returns its existing varId.
 * @param seq       target VarSequence
 * @param scopeId   enclosing scope id (0 for file/global)
 * @param name      variable identifier
 * @param typeName  declared type spelling
 * @param loc       declaration location
 * @param isPointer true if pointer or heap reference
 * @param isStatic  true if static storage duration
 * @param isGlobal  true if file/global scope
 * @return 1-based varId, or 0 on allocation failure
 */
u32 VarSequence_declareVar(VarSequence *seq, u32 scopeId, string name, string typeName,
                           ParseLocation loc, bool isPointer, bool isStatic, bool isGlobal)
{
    if (!seq || !name || name[0] == 0)
        return 0u;

    u32 count = VarSequence_varCount(seq);
    SeqVarNode *vars = VarSequence_varsField(seq);
    for (u32 i = 0u; i < count; i++) {
        if (vars[i].scopeId == scopeId && string_equals(vars[i].name, name))
            return vars[i].varId;
    }

    u32 cap = VarSequence_varCapField(seq);
    if (count >= cap) {
        u32 nextCap = cap == 0u ? 32u : cap * 2u;
        SeqVarNode *grown = (SeqVarNode*) MemoryArena_realloc(
            Parse_arena(), vars, (bytes) nextCap * sizeof(SeqVarNode));
        if (!grown)
            return 0u;

        vars = grown;
        cap = nextCap;
    }

    u32 varId = count + 1u;
    memset(&vars[count], 0, sizeof(SeqVarNode));
    vars[count].varId = varId;
    vars[count].scopeId = scopeId;
    vars[count].aliasGroup = varId;
    vars[count].state = SEQ_STATE_UNINIT;
    vars[count].declLoc = loc;
    vars[count].isPointer = isPointer;
    vars[count].isStatic = isStatic;
    vars[count].isGlobal = isGlobal;
    VarSequence_copyText(vars[count].name, PARSE_NAME_CAP, name);
    VarSequence_copyText(vars[count].typeName, PARSE_NAME_CAP, typeName ? typeName : "");
    VarSequence_setVars(seq, vars, count + 1u, cap);
    return varId;
}

/**
 * Resolves a variable by name, checking scopeId first then file/global scope (0).
 * @param seq     target VarSequence
 * @param scopeId active scope id
 * @param name    variable identifier
 * @return 1-based varId, or 0 if undeclared
 */
u32 VarSequence_findVar(const VarSequence *seq, u32 scopeId, string name)
{
    if (!seq || !name || name[0] == 0)
        return 0u;

    u32 count = VarSequence_varCount(seq);
    const SeqVarNode *vars = VarSequence_varsField(seq);
    u32 globalFallback = 0u;
    for (u32 i = 0u; i < count; i++) {
        if (!string_equals(vars[i].name, name))
            continue;

        if (vars[i].scopeId == scopeId)
            return vars[i].varId;

        if (vars[i].scopeId == 0u)
            globalFallback = vars[i].varId;
    }
    return globalFallback;
}

/**
 * Appends a chronological variable-sequencing event.
 * @param seq         target VarSequence
 * @param varId       target 1-based variable id
 * @param sourceVarId source variable id for SEQ_EV_ALIAS (0 otherwise)
 * @param kind        lifecycle event kind
 * @param loc         source location of the event
 * @param detail      optional callee/field name
 * @return true on success, false on allocation failure
 */
bool VarSequence_recordEvent(VarSequence *seq, u32 varId, u32 sourceVarId,
                             SeqEventKind kind, ParseLocation loc, string detail)
{
    if (!seq || varId == 0u || kind == SEQ_EV_NONE)
        return false;

    u32 count = VarSequence_eventCount(seq);
    u32 cap = VarSequence_eventCapField(seq);
    SeqEvent *events = VarSequence_eventsField(seq);
    if (count >= cap) {
        u32 nextCap = cap == 0u ? 64u : cap * 2u;
        SeqEvent *grown = (SeqEvent*) MemoryArena_realloc(
            Parse_arena(), events, (bytes) nextCap * sizeof(SeqEvent));
        if (!grown)
            return false;

        events = grown;
        cap = nextCap;
    }

    memset(&events[count], 0, sizeof(SeqEvent));
    events[count].varId = varId;
    events[count].sourceVarId = sourceVarId;
    events[count].kind = kind;
    events[count].loc = loc;
    VarSequence_copyText(events[count].detail, PARSE_NAME_CAP, detail ? detail : "");
    VarSequence_setEvents(seq, events, count + 1u, cap);
    return true;
}

/**
 * Appends a SeqDiagnostic record directly into seq.
 * @param seq     target VarSequence
 * @param kind    diagnostic category
 * @param varId   involved variable id
 * @param loc     primary fault location
 * @param prevLoc secondary related location
 * @param isError true for safety errors, false for warnings/info
 * @param msg     diagnostic message text
 * @return true on success, false on allocation failure
 */
bool VarSequence_emitDiag(VarSequence *seq, SeqDiagKind kind, u32 varId,
                          ParseLocation loc, ParseLocation prevLoc, bool isError, string msg)
{
    if (!seq || kind == SEQ_DIAG_NONE)
        return false;

    u32 count = VarSequence_diagCount(seq);
    u32 cap = VarSequence_diagCapField(seq);
    SeqDiagnostic *diags = VarSequence_diagsField(seq);
    if (count >= cap) {
        u32 nextCap = cap == 0u ? 32u : cap * 2u;
        SeqDiagnostic *grown = (SeqDiagnostic*) MemoryArena_realloc(
            Parse_arena(), diags, (bytes) nextCap * sizeof(SeqDiagnostic));
        if (!grown)
            return false;

        diags = grown;
        cap = nextCap;
    }

    memset(&diags[count], 0, sizeof(SeqDiagnostic));
    diags[count].kind = kind;
    diags[count].confidence = PARSE_CONF_STRUCTURAL;
    diags[count].varId = varId;
    diags[count].loc = loc;
    diags[count].prevLoc = prevLoc;
    diags[count].isError = isError;
    VarSequence_copyText(diags[count].message, SEQ_MSG_CAP, msg ? msg : SeqDiagKind_name(kind));
    VarSequence_setDiags(seq, diags, count + 1u, cap);
    return true;
}

/**
 * Executes the alias- and branch-aware variable sequencing pass over all
 * recorded events, emitting double-free, use-after-free, uninitialized-read,
 * null-deref, potential-leak, and re-referenced-variable diagnostics.
 * @param seq target VarSequence
 * @return total diagnostics emitted
 */
u32 VarSequence_analyze(VarSequence *seq)
{
    if (!seq)
        return 0u;

    u32 vCount = VarSequence_varCount(seq);
    SeqVarNode *vars = VarSequence_varsField(seq);
    for (u32 i = 0u; i < vCount; i++) {
        vars[i].aliasGroup = vars[i].varId;
        vars[i].state = SEQ_STATE_UNINIT;
        vars[i].reassignCount = 0u;
        vars[i].readCount = 0u;
        memset(&vars[i].freeLoc, 0, sizeof(ParseLocation));
    }

    u32 eCount = VarSequence_eventCount(seq);
    const SeqEvent *events = VarSequence_eventsField(seq);

    SeqVarState *savedStates = nullptr;
    u32 branchDepth = 0u;
    bool branchReturned = false;
    u32 maxBranchDepth = 8u;
    if (vCount > 0u) {
        savedStates = (SeqVarState*) MemoryArena_alloc(
            Parse_arena(), 0, (bytes) maxBranchDepth * (bytes) vCount * sizeof(SeqVarState));
    }

    for (u32 ei = 0u; ei < eCount; ei++) {
        SeqEvent ev = events[ei];

        if (ev.kind == SEQ_EV_BRANCH_PUSH) {
            if (savedStates && branchDepth < maxBranchDepth) {
                for (u32 vi = 0u; vi < vCount; vi++)
                    savedStates[branchDepth * vCount + vi] = vars[vi].state;
            }
            branchDepth = branchDepth + 1u;
            branchReturned = false;
            continue;
        }

        if (ev.kind == SEQ_EV_BRANCH_ELSE) {
            if (savedStates && branchDepth > 0u && branchDepth <= maxBranchDepth) {
                u32 slot = branchDepth - 1u;
                for (u32 vi = 0u; vi < vCount; vi++)
                    vars[vi].state = savedStates[slot * vCount + vi];
            }
            branchReturned = false;
            continue;
        }

        if (ev.kind == SEQ_EV_EARLY_RETURN) {
            if (branchDepth > 0u)
                branchReturned = true;

            continue;
        }

        if (ev.kind == SEQ_EV_BRANCH_POP) {
            if (branchDepth > 0u) {
                branchDepth = branchDepth - 1u;
                if (branchReturned && savedStates && branchDepth < maxBranchDepth) {
                    for (u32 vi = 0u; vi < vCount; vi++)
                        vars[vi].state = savedStates[branchDepth * vCount + vi];
                }
            }
            branchReturned = false;
            continue;
        }

        if (ev.varId == 0u || ev.varId > vCount)
            continue;

        u32 idx = ev.varId - 1u;
        switch (ev.kind) {
            case SEQ_EV_INIT:
                if (string_equals(ev.detail, "nullptr") || string_equals(ev.detail, "null") ||
                    string_equals(ev.detail, "nil") || string_equals(ev.detail, "None")) {
                    vars[idx].state = SEQ_STATE_NULL;
                } else {
                    vars[idx].state = SEQ_STATE_LIVE;
                }
                break;

            case SEQ_EV_ALLOC:
                vars[idx].aliasGroup = vars[idx].varId;
                vars[idx].state = SEQ_STATE_ALLOCATED;
                vars[idx].isPointer = true;
                break;

            case SEQ_EV_ALIAS:
                if (ev.sourceVarId > 0u && ev.sourceVarId <= vCount) {
                    u32 srcIdx = ev.sourceVarId - 1u;
                    vars[idx].aliasGroup = vars[srcIdx].aliasGroup;
                    vars[idx].state = vars[srcIdx].state;
                    vars[idx].freeLoc = vars[srcIdx].freeLoc;
                    vars[idx].isPointer = true;
                }
                break;

            case SEQ_EV_REASSIGN:
                vars[idx].reassignCount = vars[idx].reassignCount + 1u;
                vars[idx].aliasGroup = vars[idx].varId;
                if (string_equals(ev.detail, "nullptr") || string_equals(ev.detail, "null") ||
                    string_equals(ev.detail, "nil") || string_equals(ev.detail, "None")) {
                    vars[idx].state = SEQ_STATE_NULL;
                } else {
                    vars[idx].state = SEQ_STATE_REASSIGNED;
                }
                (discard) VarSequence_emitDiag(
                    seq, SEQ_DIAG_REASSIGNED_VAR, vars[idx].varId,
                    ev.loc, vars[idx].declLoc, false,
                    "re-referenced variable reassigned after initialization");
                break;

            case SEQ_EV_READ:
                vars[idx].readCount = vars[idx].readCount + 1u;
                if (vars[idx].state == SEQ_STATE_FREED) {
                    (discard) VarSequence_emitDiag(
                        seq, SEQ_DIAG_USE_AFTER_FREE, vars[idx].varId,
                        ev.loc, vars[idx].freeLoc, true,
                        "use-after-free: reading variable after release");
                } else if (vars[idx].state == SEQ_STATE_UNINIT && !vars[idx].isStatic && !vars[idx].isGlobal) {
                    (discard) VarSequence_emitDiag(
                        seq, SEQ_DIAG_UNINIT_READ, vars[idx].varId,
                        ev.loc, vars[idx].declLoc, true,
                        "uninitialized read: variable read before initialization");
                }
                break;

            case SEQ_EV_DEREF:
            case SEQ_EV_FIELD_READ:
            case SEQ_EV_FIELD_WRITE:
                vars[idx].readCount = vars[idx].readCount + 1u;
                if (vars[idx].state == SEQ_STATE_FREED) {
                    (discard) VarSequence_emitDiag(
                        seq, SEQ_DIAG_USE_AFTER_FREE, vars[idx].varId,
                        ev.loc, vars[idx].freeLoc, true,
                        "use-after-free: dereferencing or accessing freed pointer");
                } else if (vars[idx].state == SEQ_STATE_NULL) {
                    (discard) VarSequence_emitDiag(
                        seq, SEQ_DIAG_NULL_DEREF, vars[idx].varId,
                        ev.loc, vars[idx].declLoc, true,
                        "null dereference: accessing null pointer");
                }
                break;

            case SEQ_EV_FREE:
                if (vars[idx].state == SEQ_STATE_FREED) {
                    (discard) VarSequence_emitDiag(
                        seq, SEQ_DIAG_DOUBLE_FREE, vars[idx].varId,
                        ev.loc, vars[idx].freeLoc, true,
                        "double-free: releasing memory that was already freed");
                } else {
                    VarSequence_propagateGroupState(vars, vCount, vars[idx].aliasGroup, SEQ_STATE_FREED, ev.loc);
                }
                break;

            case SEQ_EV_ESCAPE:
                VarSequence_propagateGroupState(vars, vCount, vars[idx].aliasGroup, SEQ_STATE_ESCAPED, ev.loc);
                break;

            case SEQ_EV_SCOPE_EXIT:
                if (vars[idx].state == SEQ_STATE_ALLOCATED && !vars[idx].isGlobal && !vars[idx].isStatic) {
                    (discard) VarSequence_emitDiag(
                        seq, SEQ_DIAG_POTENTIAL_LEAK, vars[idx].varId,
                        ev.loc, vars[idx].declLoc, false,
                        "potential memory leak: allocated pointer exits scope without free or escape");
                }
                break;

            default:
                break;
        }
    }

    if (savedStates)
        (discard) MemoryArena_free(Parse_arena(), savedStates);

    return VarSequence_diagCount(seq);
}

;;GETTER
const SeqVarNode *VarSequence_varAt(const VarSequence *seq, u32 index)
{
    if (!seq || index >= VarSequence_varCount(seq))
        return nullptr;

    return &VarSequence_varsField(seq)[index];
}

;;GETTER
const SeqEvent *VarSequence_eventAt(const VarSequence *seq, u32 index)
{
    if (!seq || index >= VarSequence_eventCount(seq))
        return nullptr;

    return &VarSequence_eventsField(seq)[index];
}

;;GETTER
const SeqDiagnostic *VarSequence_diagAt(const VarSequence *seq, u32 index)
{
    if (!seq || index >= VarSequence_diagCount(seq))
        return nullptr;

    return &VarSequence_diagsField(seq)[index];
}

/**
 * Counts how many diagnostics in seq match kind.
 * @param seq  target VarSequence
 * @param kind diagnostic category
 * @return count of matching diagnostics
 */
u32 VarSequence_countDiagsOfKind(const VarSequence *seq, SeqDiagKind kind)
{
    if (!seq)
        return 0u;

    u32 count = VarSequence_diagCount(seq);
    const SeqDiagnostic *diags = VarSequence_diagsField(seq);
    u32 hits = 0u;
    for (u32 i = 0u; i < count; i++) {
        if (diags[i].kind == kind)
            hits = hits + 1u;
    }
    return hits;
}

/**
 * Returns the display string name of a SeqDiagKind.
 * @param kind diagnostic enum
 * @return static string name
 */
string SeqDiagKind_name(SeqDiagKind kind)
{
    switch (kind) {
        case SEQ_DIAG_DOUBLE_FREE:    return "double_free";
        case SEQ_DIAG_USE_AFTER_FREE: return "use_after_free";
        case SEQ_DIAG_UNINIT_READ:    return "uninit_read";
        case SEQ_DIAG_POTENTIAL_LEAK: return "potential_leak";
        case SEQ_DIAG_NULL_DEREF:     return "null_deref";
        case SEQ_DIAG_REASSIGNED_VAR: return "reassigned_var";
        default:                      return "none";
    }
}
