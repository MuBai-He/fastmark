#pragma once
#include <cstddef>
#include <cstdint>

// Rust owns documents, immutable parse trees and returned strings. Qt copies strings before release.
extern "C" {
struct Document;
struct Rendered;
Document *leaf_document_new();
void leaf_document_free(Document *);
char *leaf_open(Document *, const char *path);
char *leaf_save(Document *, const char *path, const char *utf8, size_t size);
Rendered *leaf_render(const char *utf8, size_t size);
void leaf_render_free(Rendered *);
char *leaf_patch(const Rendered *previous, const Rendered *next, uint64_t documentId, bool reset);
size_t leaf_block_at(const Rendered *, double sourceLine, double *fraction);
double leaf_line_at(const Rendered *, size_t index, double fraction);
void leaf_string_free(char *);
}
