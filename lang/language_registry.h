#ifndef LANGUAGE_LANG_LANGUAGE_REGISTRY_H
#define LANGUAGE_LANG_LANGUAGE_REGISTRY_H

#include "vex.h"
#include "lang/language_adapter.h"

typedef struct LanguageRegistry LanguageRegistry;

LanguageRegistry *LanguageRegistry_0();
LanguageRegistry *LanguageRegistry_zero();
fn LanguageRegistry_free(LanguageRegistry *self);
bool LanguageRegistry_register(LanguageRegistry *self, const LanguageAdapter *adapter);
const LanguageAdapter *LanguageRegistry_find(const LanguageRegistry *self,
                                              string languageId);
bytes LanguageRegistry_getCount(const LanguageRegistry *self);
u64 LanguageRegistry_getExhaustionCount(const LanguageRegistry *self);

#endif
