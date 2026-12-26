#include "fileio.h"

#include <assert.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <stdio.h>

#define JSMN_HEADER
#include <concord/jsmn.h>
#include <log.h>
#include <jsmn_iterator.h>

#include "json_macros.h"

#define LINE_BUF_SIZE 65536

char*
fileio_read_all(FILE* file) {
  char* buf = malloc(1);
  buf[0] = '\0';
  size_t buf_size = 1;
  char* line = malloc(LINE_BUF_SIZE);
  while (fgets(line, LINE_BUF_SIZE, file) != NULL) {
    buf_size += strlen(line);
    buf = realloc(buf, buf_size);
    strcat(buf, line);
  }
  free(line);
  return buf;
}

jsmntok_t*
fileio_read_json(const char* json) {
  size_t json_len = strlen(json);

  jsmn_parser parser;
  size_t len = 128;

  jsmntok_t* tokens = NULL;

  while (true) {
    jsmn_init(&parser);
    tokens = realloc(tokens, len * sizeof(jsmntok_t));
    int err = jsmn_parse(&parser, json, json_len, tokens, len);

    if (err >= 0) {
      return tokens;
    } else if (err == JSMN_ERROR_NOMEM) {
      len += 128;
      continue;
    } else {
      if (err == JSMN_ERROR_INVAL) log_error("JSMN_ERROR_INVAL");
      else if (err == JSMN_ERROR_PART) log_error("JSMN_ERROR_PART");
      free(tokens);
      return NULL;
    }
  }
}

int
fileio_ensure_dir_exists(const char* path) {
  FILE* dir = fopen(path, "r");
  if (dir == NULL) {
    mkdir(path, 0b111111111);
    dir = fopen(path, "r");
    if (dir == NULL) {
      log_error("Could not create directory %s", path);
      return 1;
    } else {
      fclose(dir);
    }
  } else {
    fclose(dir);
  }
  return 0;
}

struct fpj {
  size_t len;
  size_t cap;
  char* buf;
};

static void
fpjcat(struct fpj* fpj, const char* cat) {
  fpj->len += strlen(cat);
  if (fpj->len > fpj->cap) {
    fpj->cap *= 2;
    fpj->buf = realloc(fpj->buf, fpj->cap + 1);
  }

  strcat(fpj->buf, cat);
}

static void
fpj_indent(struct fpj* fpj, int indent) {
  switch (indent) {
  case 0:
    return;
  case 1:
    fpjcat(fpj, "  ");
    return;
  case 2:
    fpjcat(fpj, "    ");
    return;
  case 3:
    fpjcat(fpj, "      ");
    return;
  case 4:
    fpjcat(fpj, "        ");
    return;
  case 5:
    fpjcat(fpj, "          ");
    return;
  default: {
    size_t spaces_n = 2 * indent;
    char* spaces = malloc(spaces_n + 1);
    memset(spaces, ' ', spaces_n);
    fpjcat(fpj, spaces);
    free(spaces);
    return;
  }
  }
}

static void
fpj_key(struct fpj* fpj, const char* iter_key, int indent) {
  if (iter_key == NULL) return;

  // "key": ...
  char* key = malloc(1 + strlen(iter_key) + 3 + 1);
  strcpy(key, "\"");
  strcat(key, iter_key);
  strcat(key, "\": ");

  fpj_indent(fpj, indent);
  fpjcat(fpj, key);

  free(key);

  return;
}

static void
fpj_primitive(struct fpj* fpj, const jsmntok_t* jsmn, const char* json, int indent) {
  char* val = jsmn_iterator_get_string_heap(json, jsmn);
  fpjcat(fpj, val);
  free(val);
}

static void
fpj_string(struct fpj* fpj, const jsmntok_t* jsmn, const char* json, int indent) {
  char* val = jsmn_iterator_get_string_heap(json, jsmn);

  char* str = malloc(1 + strlen(val) + 1 + 1);
  strcpy(str, "\"");
  strcat(str, val);
  strcat(str, "\"");

  fpjcat(fpj, str);

  free(str);
  free(val);
}

// forward decl
static void fpj_object(struct fpj* fpj, const jsmntok_t* jsmn, const char* json, int initial_indent);

static void
fpj_array(struct fpj* fpj, const jsmntok_t* jsmn, const char* json, int initial_indent) {
  int indent = initial_indent;

  fpjcat(fpj, "[");
  indent++;

  struct jsmn_iterator iter;
  jsmn_iterator_init(&iter, jsmn, json);

  bool prefix_comma = false;

  while (jsmn_iterator_next(&iter)) {
    if (prefix_comma) {
      fpjcat(fpj, ",\n");
    } else {
      fpjcat(fpj, "\n");
      prefix_comma = true;
    }

    fpj_indent(fpj, indent);

    if (iter.val->type == JSMN_PRIMITIVE) {
      fpj_primitive(fpj, iter.val, json, indent);
    } else if (iter.val->type == JSMN_STRING) {
      fpj_string(fpj, iter.val, json, indent);
    } else if (iter.val->type == JSMN_ARRAY) {
      fpj_array(fpj, iter.val, json, indent);
    } else if (iter.val->type == JSMN_OBJECT) {
      fpj_object(fpj, iter.val, json, indent);
    }
  }

  indent--;

  fpjcat(fpj, "\n");
  fpj_indent(fpj, indent);
  fpjcat(fpj, "]");
}

static void
fpj_object(struct fpj* fpj, const jsmntok_t* jsmn, const char* json, int initial_indent) {
  int indent = initial_indent;

  fpjcat(fpj, "{");
  indent++;

  struct jsmn_iterator iter;
  jsmn_iterator_init(&iter, jsmn, json);

  bool prefix_comma = false;

  while (jsmn_iterator_next(&iter)) {
    if (prefix_comma) {
      fpjcat(fpj, ",\n");
    } else {
      fpjcat(fpj, "\n");
      prefix_comma = true;
    }

    fpj_key(fpj, iter.key, indent);

    if (iter.val->type == JSMN_PRIMITIVE) {
      fpj_primitive(fpj, iter.val, json, indent);
    } else if (iter.val->type == JSMN_STRING) {
      fpj_string(fpj, iter.val, json, indent);
    } else if (iter.val->type == JSMN_ARRAY) {
      fpj_array(fpj, iter.val, json, indent);
    } else if (iter.val->type == JSMN_OBJECT) {
      fpj_object(fpj, iter.val, json, indent);
    }
  }

  indent--;

  fpjcat(fpj, "\n");
  fpj_indent(fpj, indent);
  fpjcat(fpj, "}");
}

char*
fileio_prettify_json(const char* json) {
  struct fpj fpj;
  fpj.len = 0;
  fpj.cap = 2 * strlen(json);
  fpj.buf = malloc(fpj.cap + 1);
  fpj.buf[0] = '\0';

  jsmntok_t* jsmn = fileio_read_json(json);
  if (jsmn == NULL) return NULL;

  struct jsmn_iterator iter;
  jsmn_iterator_init(&iter, jsmn, json);

  fpj_object(&fpj, jsmn, json, 0);
  fpjcat(&fpj, "\n");

  free(jsmn);
  return fpj.buf;
}
