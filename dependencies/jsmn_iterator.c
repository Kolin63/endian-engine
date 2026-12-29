/*
   jsmn_iterator.c - from the jsmn-iterator library by Colin Melican (Kolin63)

   https://github.com/kolin63/jsmn-iterator

   Under the MIT License

   Copyright (c) 2026 Colin Melican

   Permission is hereby granted, free of charge, to any person obtaining a copy
   of this software and associated documentation files (the "Software"), to deal
   in the Software without restriction, including without limitation the rights
   to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
   copies of the Software, and to permit persons to whom the Software is
   furnished to do so, subject to the following conditions:

   The above copyright notice and this permission notice shall be included in
   all copies or substantial portions of the Software.

   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
   IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
   FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
   AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
   LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
   OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
   SOFTWARE.
 */

#include "jsmn_iterator.h"

#include <stdlib.h>
#include <string.h>

#define JSMN_HEADER
#include <jsmn.h>

#define JSMN_ITERATOR_ENCODE_UNICODE_SWITCH(var, c) \
  switch (c) {                                      \
  case '\0': return ptr;                            \
  case '0':  break;                                 \
  case '1':  var = 0x1; break;                      \
  case '2':  var = 0x2; break;                      \
  case '3':  var = 0x3; break;                      \
  case '4':  var = 0x4; break;                      \
  case '5':  var = 0x5; break;                      \
  case '6':  var = 0x6; break;                      \
  case '7':  var = 0x7; break;                      \
  case '8':  var = 0x8; break;                      \
  case '9':  var = 0x9; break;                      \
  case 'A':  var = 0xA; break;                      \
  case 'a':  var = 0xA; break;                      \
  case 'B':  var = 0xB; break;                      \
  case 'b':  var = 0xB; break;                      \
  case 'C':  var = 0xC; break;                      \
  case 'c':  var = 0xC; break;                      \
  case 'D':  var = 0xD; break;                      \
  case 'd':  var = 0xD; break;                      \
  case 'E':  var = 0xE; break;                      \
  case 'e':  var = 0xE; break;                      \
  case 'F':  var = 0xF; break;                      \
  case 'f':  var = 0xF; break;                      \
  default:   return ptr;                            \
  }

static char*
jsmn_iterator_encode_unicode(char* ptr, char chars[4]) {
  int w = 0;
  int x = 0;
  int y = 0;
  int z = 0;

  JSMN_ITERATOR_ENCODE_UNICODE_SWITCH(w, chars[0]);
  JSMN_ITERATOR_ENCODE_UNICODE_SWITCH(x, chars[1]);
  JSMN_ITERATOR_ENCODE_UNICODE_SWITCH(y, chars[2]);
  JSMN_ITERATOR_ENCODE_UNICODE_SWITCH(z, chars[3]);

  // 0yyyzzzz
  int ua_1 = 0 | (y & 0b0111) << 4 | z;

  //          110xxxyy
  int ub_1 = 0b11000000 | (x & 0b0111) << 2 | y >> 2;

  //          10yyzzzz
  int ub_2 = 0b10000000 | (y & 0b0011) << 4 | z;

  //          1110wwww
  int uc_1 = 0b11100000 | w;

  //          10xxxxyy
  int uc_2 = 0b10000000 | x << 2 | y >> 2;

  //          10yyzzzz
  int uc_3 = 0b10000000 | (y & 0b0011) << 4 | z;

  // wwwwxxxxyyyyzzzz
  int c = 0 | w << 12 | x << 8 | y << 4 | z;

  int byte1 = (c >= 0x0800 && c <= 0xFFFF) * uc_1 +
              (c >= 0x00a0 && c <= 0x07FF) * ub_1 +
              ((c >= 0x0008 && c <= 0x000a) ||
               (c >= 0x000c && c <= 0x000d) ||
               (c >= 0x0020 && c <= 0x007E)) *
                  ua_1;

  int byte2 = (c >= 0x0800 && c <= 0xFFFF) * uc_2 +
              (c >= 0x00a0 && c <= 0x07FF) * ub_2;

  int byte3 = (c >= 0x0800 && c <= 0xFFFF) * uc_3;

  switch (byte1) {
  case 0:
    return ptr;
  default:
    *ptr = byte1;
    ptr++;
    break;
  }

  switch (byte2) {
  case 0:
    return ptr;
  default:
    *ptr = byte2;
    ptr++;
    break;
  }

  switch (byte3) {
  case 0:
    return ptr;
  default:
    *ptr = byte3;
    ptr++;
    break;
  }

  return ptr;
}

// since jsmn doesnt remove escape backslashes we have to do it ourselves
// - a single backslash is removed
// - a double backslash is turned into one backslash
// does not allocate a new block; passed in string is modified
// len is length without \0; same as strlen()
static void
jsmn_iterator_remove_backslashes(char* str, size_t len) {
  char* ptr = str;
  bool escape = false;
  int uamt = -1;
  char uchars[4] = {};
  for (size_t i = 0; i < len; i++) {
    // unicode. do i really need to implement this?
    if (uamt != -1) {
      uchars[uamt] = str[i];
      uamt++;
      if (uamt == 4) {
        ptr = jsmn_iterator_encode_unicode(ptr, uchars);
        uamt = -1;
      }
      continue;
    }

    if (str[i] == '\\' && escape == false) {
      escape = true;
      continue;
    }

    switch ((escape == true) * str[i]) {
    // escape == false
    case 0:    *ptr = str[i]; break;

    case '"':  *ptr = '"'; break;
    case '\\': *ptr = '\\'; break;
    case '/':  *ptr = '/'; break;
    case 'b':  *ptr = '\b'; break;
    case 'f':  *ptr = '\f'; break;
    case 'n':  *ptr = '\n'; break;
    case 'r':  *ptr = '\r'; break;
    case 't':  *ptr = '\t'; break;

    case 'u':
      uamt = 0;
      uchars[0] = '\0';
      uchars[1] = '\0';
      uchars[2] = '\0';
      uchars[3] = '\0';

      // handle this here so that we don't advance ptr
      escape = false;
      continue;

    // unknown escape code - ignore character
    // ex: 'he\allo' -> 'hello' (NOT 'heallo')
    default: break;
    }

    escape = false;
    ptr++;
  }

  *ptr = '\0';
}

void
jsmn_iterator_get_string(char* buf, unsigned long size, const char* json, const jsmntok_t* tok) {
  unsigned long len = tok->end - tok->start + 1;
  if (len > size) len = size;
  for (unsigned long i = 0; i < len - 1; i++) {
    buf[i] = json[tok->start + i];
  }
  buf[len - 1] = '\0';
  jsmn_iterator_remove_backslashes(buf, len - 1);
}

char*
jsmn_iterator_get_string_heap(const char* json, const jsmntok_t* tok) {
  const unsigned long len = tok->end - tok->start + 1;
  char* str = malloc(len);
  jsmn_iterator_get_string(str, len, json, tok);
  return str;
}

const char*
jsmn_iterator_type_to_str(jsmntype_t type) {
  switch (type) {
  case (JSMN_UNDEFINED): return "JSMN_UNDEFINED";
  case (JSMN_OBJECT):    return "JSMN_OBJECT";
  case (JSMN_ARRAY):     return "JSMN_ARRAY";
  case (JSMN_STRING):    return "JSMN_STRING";
  case (JSMN_PRIMITIVE): return "JSMN_PRIMITIVE";
  }
  return "ERROR - NOT A TYPE";
}

int
jsmn_iterator_get_size_recursive(const jsmntok_t* root) {
  int size = 0;
  const jsmntok_t* tok = root + 1;

  for (int i = 0; i < root->size; i++) {
    int diff = jsmn_iterator_get_size_recursive(tok);
    tok += 1 + diff;
    size += 1 + diff;
  }
  return size;
}

void
jsmn_iterator_init(struct jsmn_iterator* iter, const jsmntok_t* root, const char* json) {
  iter->i = 0;
  iter->key = NULL;
  iter->val = root;

  iter->root = root;
  iter->json = json;
}

int
jsmn_iterator_next(struct jsmn_iterator* iter) {
  if (iter->key != NULL) {
    free(iter->key);
    iter->key = NULL;
  }

  if (iter->i >= iter->root->size) return 0;

  // if it's an object (not an array) the values have keys
  if (iter->root->type == JSMN_OBJECT) {
    const jsmntok_t* key;
    if (iter->i == 0) {
      key = iter->root + 1;
    } else {
      key = iter->val + 1 + jsmn_iterator_get_size_recursive(iter->val);
    }
    iter->key = jsmn_iterator_get_string_heap(iter->json, key);
    iter->val = key + 1;
  } else if (iter->root->type == JSMN_ARRAY) {
    // otherwise, root is an array, so no key
    iter->key = NULL;
    if (iter->i == 0) {
      iter->val = iter->root + 1;
    } else {
      iter->val += 1 + jsmn_iterator_get_size_recursive(iter->val);
    }
  }

  iter->i++;

  return 1;
}
