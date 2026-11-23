#ifndef LANGUAGE_DOCUMENT_LINE_INDEX_H
#define LANGUAGE_DOCUMENT_LINE_INDEX_H

#include "vex.h"
#include "document/source_position.h"
#include "document/text_snapshot.h"

typedef struct LineIndex LineIndex;

/**
 * Decoded UTF-8 scalar step returned while mapping byte offsets to columns.
 *
 * bool valid       - true when the bytes at the cursor form a valid UTF-8 scalar
 * bytes byteCount  - byte length of the scalar (1..4 when valid)
 * bytes utf16Units - UTF-16 code unit count (1 for BMP, 2 for supplementary)
 */
typedef struct ScalarStep {
    bool valid;
    bytes byteCount;
    bytes utf16Units;
} ScalarStep;

typedef enum PositionEncoding {
    POSITION_ENCODING_UTF8 = 0,
    POSITION_ENCODING_UTF16,
    POSITION_ENCODING_UTF32
} PositionEncoding;

LineIndex *LineIndex_1(TextSnapshot *snapshot);
LineIndex *LineIndex_zero();
fn LineIndex_free(LineIndex *self);
SourcePosition LineIndex_positionAtByte(const LineIndex *self, bytes byteOffset,
                                        PositionEncoding encoding);
bytes LineIndex_getLineCount(const LineIndex *self);
u32 LineIndex_getDocumentId(const LineIndex *self);
u64 LineIndex_getRevision(const LineIndex *self);

#endif
