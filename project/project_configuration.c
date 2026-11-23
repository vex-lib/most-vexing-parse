#include "vex.h"
#include "project/project_configuration.h"
#include "nio/language_memory.h"
#include <string.h>

;;DEFINITION
/** ProjectConfiguration retains detected and user-selected language identities
 * separately. The effective dialect is the explicit user choice when present,
 * otherwise the detected value; detected defaults never erase user intent. */

;;OVERVIEW
/** CLASS: ProjectConfiguration (project/project_configuration.c)
 * STRUCT FIELDS: owned detectedLanguageId and userLanguageId strings.
 * FUNCTION REGISTRY: constructor/free, setters, clear-user, effective id/origin getters.
 * CONTRACT: ids are explicit registry ids such as c23 or c99; no path suffix is
 * interpreted here; failed replacement preserves the previous selection. */

struct ProjectConfiguration {
    utf8 *detectedLanguageId;
    utf8 *userLanguageId;
};

static utf8 *copyId(string languageId) {
    if (languageId == nullptr)
        return nullptr;
    bytes length = strlen(languageId);
    if (length == 0u)
        return nullptr;
    utf8 *copy = MemoryArena_alloc(Language_arena(), 0, length + 1u);
    if (copy != nullptr)
        memcpy(copy, languageId, length + 1u);
    return copy;
}

static bool replaceId(utf8 **destination, string languageId) {
    if (languageId == nullptr || languageId[0] == '\0') {
        THROW("ProjectConfiguration: rejected empty language id");
        return false;
    }
    utf8 *copy = copyId(languageId);
    if (copy == nullptr) {
        THROW("ProjectConfiguration: allocation failed copying language id");
        return false;
    }
    MemoryArena_free(Language_arena(), *destination);
    *destination = copy;
    return true;
}

;;GETTER
static inline utf8 *ProjectConfiguration_detectedLanguageId(const ProjectConfiguration *self)
{
    return (*self).detectedLanguageId;
}
;;SETTER
static inline fn ProjectConfiguration_setDetectedLanguageId(ProjectConfiguration *self, utf8 *v)
{
    (*self).detectedLanguageId = v;
}
;;GETTER
static inline utf8 *ProjectConfiguration_userLanguageId(const ProjectConfiguration *self)
{
    return (*self).userLanguageId;
}
;;SETTER
static inline fn ProjectConfiguration_setUserLanguageId(ProjectConfiguration *self, utf8 *v)
{
    (*self).userLanguageId = v;
}

ProjectConfiguration *ProjectConfiguration_0() {
    ProjectConfiguration *self = MemoryArena_alloc(Language_arena(), 0, sizeof *self);
    if (self == nullptr) {
        THROW("ProjectConfiguration: allocation failed");
        return nullptr;
    }
    memset(self, 0, sizeof *self);
    return self;
}
fn ProjectConfiguration_free(ProjectConfiguration *self) {
    if (self != nullptr) {
        MemoryArena_free(Language_arena(), ProjectConfiguration_detectedLanguageId(self));
        ProjectConfiguration_setDetectedLanguageId(self, nullptr);
        MemoryArena_free(Language_arena(), ProjectConfiguration_userLanguageId(self));
        ProjectConfiguration_setUserLanguageId(self, nullptr);
        MemoryArena_free(Language_arena(), self);
    }
}
bool ProjectConfiguration_setDetectedLanguage(ProjectConfiguration *self,
                                              string languageId) {
    if (self == nullptr) {
        THROW("ProjectConfiguration: rejected null detected-language owner");
        return false;
    }
    utf8 *value = ProjectConfiguration_detectedLanguageId(self);
    if (!replaceId(&value, languageId))
        return false;
    ProjectConfiguration_setDetectedLanguageId(self, value);
    return true;
}
bool ProjectConfiguration_setUserLanguage(ProjectConfiguration *self,
                                          string languageId) {
    if (self == nullptr) {
        THROW("ProjectConfiguration: rejected null user-language owner");
        return false;
    }
    utf8 *value = ProjectConfiguration_userLanguageId(self);
    if (!replaceId(&value, languageId))
        return false;
    ProjectConfiguration_setUserLanguageId(self, value);
    return true;
}
fn ProjectConfiguration_clearUserLanguage(ProjectConfiguration *self) {
    if (self != nullptr) {
        MemoryArena_free(Language_arena(), ProjectConfiguration_userLanguageId(self));
        ProjectConfiguration_setUserLanguageId(self, nullptr);
    }
}
string ProjectConfiguration_getLanguageId(const ProjectConfiguration *self) {
    if (self == nullptr)
        return nullptr;
    return ProjectConfiguration_userLanguageId(self) != nullptr
        ? ProjectConfiguration_userLanguageId(self)
        : ProjectConfiguration_detectedLanguageId(self);
}
ConfigurationOrigin ProjectConfiguration_getLanguageOrigin(const ProjectConfiguration *self) {
    if (self == nullptr)
        return CONFIGURATION_ORIGIN_NONE;
    if (ProjectConfiguration_userLanguageId(self) != nullptr)
        return CONFIGURATION_ORIGIN_USER;
    return ProjectConfiguration_detectedLanguageId(self) != nullptr
        ? CONFIGURATION_ORIGIN_DETECTED : CONFIGURATION_ORIGIN_NONE;
}
