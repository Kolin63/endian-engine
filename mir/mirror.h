#ifndef ENDIAN_MIRROR_H_
#define ENDIAN_MIRROR_H_

#include <stddef.h>

#define JSMN_HEADER
#include <concord/jsmn.h>

#include "mirror_strings.h"
#include "../src/endvec.h"

enum mirror_format_token_type {
  MIR_CONST,
  MIR_FOREACH_BEGIN,       // the tag for the block is stored in buf
  MIR_FOREACH_END,
  MIR_TAG_CONTENT,         // %t
  MIR_DATA,                // %d
  MIR_DATA_CAPS,           // %D
  MIR_MOD,                 // %m
  MIR_MOD_CAPS,            // %M
  MIR_NS,                  // %n
  MIR_NS_CAPS,             // %N
  MIR_ALPHA_SWITCH,        // %A
  MIR_BLAME,               // %B
  MIR_FOREACH_LINE_BEGIN,  // %{
  MIR_FOREACH_LINE_END,    // %}
  MIR_FOREACH_LINE,        // %l
  MIR_FOREACH_LINE_CAPS,   // %L
};

struct mirror_format_token {
  enum mirror_format_token_type type;
  char* buf;
};

ENDVEC_DECLARE(mirror_format_tokens, struct mirror_format_token);

struct mirror_file {
  char* name;
  bool greedy;  // inherited from parent mirror
  struct mirror_format_tokens tokens;
};

ENDVEC_DECLARE(mirror_files, struct mirror_file);

struct mirror {
  char* id;
  bool greedy;
  struct mirror_files files;
};

ENDVEC_DECLARE(mirrors, struct mirror);

void mirror_cleanup(struct mirror* m);
int mirror_from_json(struct mirror* m, const jsmntok_t* jsmn, const char* json);
int mirror_load(struct mirror* mir, const char* file_path);
int mirror_load_from_str(struct mirror* mir, const char* str);

void mirrors_cleanup(struct mirrors* arr);

#endif
