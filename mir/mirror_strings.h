#ifndef ENDIAN_MIRROR_STRINGS_H_
#define ENDIAN_MIRROR_STRINGS_H_

#include <stdio.h>

#define JSMN_HEADER
#include <concord/jsmn.h>

#include "../src/endvec.h"

ENDVEC_DECLARE(mirror_strings, char*);
ENDVEC_DECLARE(mirror_strings_arr, struct mirror_strings);

void mirror_strings_append_newline_to_all(struct mirror_strings* arr);
void mirror_strings_cleanup(struct mirror_strings* arr);
int mirror_strings_from_json(struct mirror_strings* arr, const jsmntok_t* jsmn, const char* json);
char* mirror_strings_cat(const struct mirror_strings* arr);
int mirror_strings_write(FILE* file, const struct mirror_strings* arr);

#endif
