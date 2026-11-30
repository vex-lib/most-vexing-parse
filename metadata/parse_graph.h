#ifndef PARSE_METADATA_PARSE_GRAPH_H
#define PARSE_METADATA_PARSE_GRAPH_H

#include "vex.h"
#include "metadata/metadata.h"

;;CLASSNAME("ParseGraph")

/**
 * Emits a b-compatible incremental build graph (.b/graph.json) directly from
 * a resolved ParseProjectIndex. Groups compiled sources by (directory, lang),
 * detects entry points (main as exe, otherwise lib/jar), attaches resolved
 * local headers for transitive cache invalidation, and derives inter-unit
 * link dependencies from cross-file usages and include directories.
 * @param index      resolved ParseProjectIndex
 * @param outputPath destination JSON path (e.g. ".b/graph.json")
 * @return true on success
 */
bool ParseGraph_emitBGraph(const ParseProjectIndex *index, string outputPath);

/**
 * Emits a clangd / CLion compile_commands.json compilation database directly
 * from a ParseProjectIndex using -iquote include roots so project headers
 * never shadow system or framework headers.
 * @param index      resolved ParseProjectIndex
 * @param projectDir absolute project root directory for compile_commands.json
 * @param outputPath destination JSON path (e.g. "compile_commands.json")
 * @return true on success
 */
bool ParseGraph_emitCompileCommands(const ParseProjectIndex *index,
                                    string projectDir, string outputPath);

#endif
