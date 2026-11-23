#ifndef LANGUAGE_LANG_LANGUAGE_ENGINE_H
#define LANGUAGE_LANG_LANGUAGE_ENGINE_H

#include "vex.h"
#include "lang/language_registry.h"
#include "document/text_snapshot.h"

typedef struct LanguageEngine LanguageEngine;

LanguageEngine *LanguageEngine_1(const LanguageRegistry *registry);
LanguageEngine *LanguageEngine_zero();
fn LanguageEngine_free(LanguageEngine *self);
bool LanguageEngine_open(LanguageEngine *self, string languageId,
                         u64 compilationContextId, TextSnapshot *snapshot);
LanguageLexResult LanguageEngine_next(LanguageEngine *self);
fn LanguageEngine_close(LanguageEngine *self);
string LanguageEngine_getLanguageId(const LanguageEngine *self);
u32 LanguageEngine_getDocumentId(const LanguageEngine *self);
u64 LanguageEngine_getDocumentRevision(const LanguageEngine *self);
u64 LanguageEngine_getCompilationContextId(const LanguageEngine *self);

#endif
