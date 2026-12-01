#ifndef PARSE_SEQUENCE_SEQUENCE_H
#define PARSE_SEQUENCE_SEQUENCE_H

#include "vex.h"
#include "metadata/metadata.h"

#define SEQ_MSG_CAP 160u

;;CLASSNAME("SeqEventKind")

/**
 * Chronological lifecycle events recorded along a variable's sequence timeline.
 */
typedef enum SeqEventKind {
    SEQ_EV_NONE         = 0,
    SEQ_EV_INIT         = 1,
    SEQ_EV_READ         = 2,
    SEQ_EV_REASSIGN     = 3,
    SEQ_EV_ALIAS        = 4,
    SEQ_EV_ALLOC        = 5,
    SEQ_EV_FREE         = 6,
    SEQ_EV_DEREF        = 7,
    SEQ_EV_FIELD_READ   = 8,
    SEQ_EV_FIELD_WRITE  = 9,
    SEQ_EV_ESCAPE       = 10,
    SEQ_EV_SCOPE_EXIT   = 11,
    SEQ_EV_BRANCH_PUSH  = 12,
    SEQ_EV_BRANCH_ELSE  = 13,
    SEQ_EV_BRANCH_POP   = 14,
    SEQ_EV_EARLY_RETURN = 15
} SeqEventKind;

;;CLASSNAME("SeqVarState")

/**
 * Abstract ownership and liveness state of a sequenced variable or alias group.
 */
typedef enum SeqVarState {
    SEQ_STATE_UNINIT     = 0,
    SEQ_STATE_LIVE       = 1,
    SEQ_STATE_REASSIGNED = 2,
    SEQ_STATE_ALLOCATED  = 3,
    SEQ_STATE_FREED      = 4,
    SEQ_STATE_NULL       = 5,
    SEQ_STATE_ESCAPED    = 6
} SeqVarState;

;;CLASSNAME("SeqDiagKind")

/**
 * Zero-compiler variable sequencing and memory lifetime diagnostics.
 */
typedef enum SeqDiagKind {
    SEQ_DIAG_NONE           = 0,
    SEQ_DIAG_DOUBLE_FREE    = 1,
    SEQ_DIAG_USE_AFTER_FREE = 2,
    SEQ_DIAG_UNINIT_READ    = 3,
    SEQ_DIAG_POTENTIAL_LEAK = 4,
    SEQ_DIAG_NULL_DEREF     = 5,
    SEQ_DIAG_REASSIGNED_VAR = 6
} SeqDiagKind;

;;CLASSNAME("SeqVarNode")

/**
 * One sequenced local, static, or global variable tracked inside VarSequence.
 *
 * u32 varId             - 1-based variable id inside VarSequence
 * u32 scopeId           - enclosing function/block id (0 for file/global)
 * u32 aliasGroup        - alias equivalence class id (defaults to varId)
 * SeqVarState state     - current abstract state during sequencing analysis
 * u32 reassignCount     - number of re-references/mutations after init
 * u32 readCount         - number of read/usage sites
 * ParseLocation declLoc - declaration location
 * ParseLocation freeLoc - most recent release site (if freed)
 * bool isPointer        - true for pointer/reference/heap-owning variables
 * bool isStatic         - true for static storage duration variables
 * bool isGlobal         - true for file/global scope variables
 * utf8 name[]           - variable identifier
 * utf8 typeName[]       - declared type spelling
 */
typedef struct SeqVarNode {
    u32 varId;
    u32 scopeId;
    u32 aliasGroup;
    SeqVarState state;
    u32 reassignCount;
    u32 readCount;
    ParseLocation declLoc;
    ParseLocation freeLoc;
    bool isPointer;
    bool isStatic;
    bool isGlobal;
    utf8 name[PARSE_NAME_CAP];
    utf8 typeName[PARSE_NAME_CAP];
} SeqVarNode;

;;CLASSNAME("SeqEvent")

/**
 * One chronological event on a variable (init, read, re-reference, alias, alloc, free).
 *
 * u32 varId         - target 1-based variable id
 * u32 sourceVarId   - source variable id for SEQ_EV_ALIAS (0 otherwise)
 * SeqEventKind kind - lifecycle event kind
 * ParseLocation loc - source location of the event
 * utf8 detail[]     - optional callee/field/rhs literal detail
 */
typedef struct SeqEvent {
    u32 varId;
    u32 sourceVarId;
    SeqEventKind kind;
    ParseLocation loc;
    utf8 detail[PARSE_NAME_CAP];
} SeqEvent;

;;CLASSNAME("SeqDiagnostic")

/**
 * Safety or re-reference diagnostic emitted by VarSequence_analyze.
 *
 * SeqDiagKind kind      - diagnostic category
 * u32 varId             - involved variable id
 * ParseLocation loc     - primary fault location
 * ParseLocation prevLoc - prior related location (first free or declaration)
 * bool isError          - true for safety errors (UAF/double-free), false for warnings/info
 * utf8 message[]        - human-readable diagnostic text
 */
typedef struct SeqDiagnostic {
    SeqDiagKind kind;
    ParseConfidence confidence;
    u32 varId;
    ParseLocation loc;
    ParseLocation prevLoc;
    bool isError;
    utf8 message[SEQ_MSG_CAP];
} SeqDiagnostic;

;;CLASSNAME("VarSequence")

/**
 * Pillar 2: per-file variable sequencing tracker for local/static/global
 * variables, re-references, alias propagation, branch/early-return state,
 * and zero-compiler double-free / UAF / uninit / null-deref / leak checks.
 *
 * SeqVarNode *vars      - owns variable nodes, 1:N
 * u32 varCount          - active variable count
 * u32 varCap            - allocated variable capacity
 * SeqEvent *events      - owns chronological event stream, 1:N
 * u32 eventCount        - active event count
 * u32 eventCap          - allocated event capacity
 * SeqDiagnostic *diags  - owns emitted diagnostics, 1:N
 * u32 diagCount         - active diagnostic count
 * u32 diagCap           - allocated diagnostic capacity
 */
typedef struct VarSequence {
    SeqVarNode *vars;
    u32 varCount;
    u32 varCap;
    SeqEvent *events;
    u32 eventCount;
    u32 eventCap;
    SeqDiagnostic *diags;
    u32 diagCount;
    u32 diagCap;
} VarSequence;

VarSequence *VarSequence_0();
#define VarSequence(...) CONSTRUCTOR_DISPATCH(VarSequence, __VA_ARGS__)
fn VarSequence_destroy(VarSequence *seq);
fn VarSequence_clear(VarSequence *seq);

u32 VarSequence_declareVar(VarSequence *seq, u32 scopeId, string name, string typeName,
                           ParseLocation loc, bool isPointer, bool isStatic, bool isGlobal);
u32 VarSequence_findVar(const VarSequence *seq, u32 scopeId, string name);
bool VarSequence_recordEvent(VarSequence *seq, u32 varId, u32 sourceVarId,
                             SeqEventKind kind, ParseLocation loc, string detail);
bool VarSequence_emitDiag(VarSequence *seq, SeqDiagKind kind, u32 varId,
                          ParseLocation loc, ParseLocation prevLoc, bool isError, string msg);

u32 VarSequence_analyze(VarSequence *seq);

u32 VarSequence_varCount(const VarSequence *seq);
u32 VarSequence_eventCount(const VarSequence *seq);
u32 VarSequence_diagCount(const VarSequence *seq);
const SeqVarNode *VarSequence_varAt(const VarSequence *seq, u32 index);
const SeqEvent *VarSequence_eventAt(const VarSequence *seq, u32 index);
const SeqDiagnostic *VarSequence_diagAt(const VarSequence *seq, u32 index);
u32 VarSequence_countDiagsOfKind(const VarSequence *seq, SeqDiagKind kind);
string SeqDiagKind_name(SeqDiagKind kind);

#endif
