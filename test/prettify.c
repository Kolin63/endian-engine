#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define JSMN_HEADER
#include <concord/jsmn.h>
#include <log.h>

#include <engine/fileio.h>

#define Q "\""

// clang-format off

#define JSON \
"{" \
  Q"int"Q":10,"\
  Q"float"Q":3.14,"\
  Q"bool"Q":true,"\
  Q"bool2"Q":false,"\
  Q"null"Q":null,"\
  Q"obj"Q":{"\
    Q"int"Q":10,"\
    Q"float"Q":3.14,"\
    Q"bool"Q":true,"\
    Q"bool2"Q":false,"\
    Q"null"Q":null,"\
    Q"obj"Q":{"\
      Q"int"Q":10,"\
      Q"float"Q":3.14,"\
      Q"bool"Q":true,"\
      Q"bool2"Q":false,"\
      Q"null"Q":null,"\
      Q"arr"Q":["\
        "10,"\
        "3.14,"\
        "true,"\
        "false,"\
        "null,"\
        "{"\
          Q"int"Q":10,"\
          Q"float"Q":3.14,"\
          Q"bool"Q":true,"\
          Q"bool2"Q":false,"\
          Q"null"Q":null,"\
          Q"obj"Q":{"\
            Q"int"Q":10,"\
            Q"float"Q":3.14,"\
            Q"bool"Q":true,"\
            Q"bool2"Q":false,"\
            Q"null"Q":null"\
          "}"\
        "}"\
      "]"\
    "}"\
  "},"\
  Q"arr"Q":["\
    "10,"\
    "3.14,"\
    "true,"\
    "false,"\
    "null,"\
    "{"\
      Q"int"Q":10,"\
      Q"float"Q":3.14,"\
      Q"bool"Q":true,"\
      Q"bool2"Q":false,"\
      Q"null"Q":null,"\
      Q"obj"Q":{"\
        Q"int"Q":10,"\
        Q"float"Q":3.14,"\
        Q"bool"Q":true,"\
        Q"bool2"Q":false,"\
        Q"null"Q":null"\
      "}"\
    "}"\
  "]"\
"}"

#define CORRECT \
"{\n" \
"  \"int\": 10,\n" \
"  \"float\": 3.14,\n" \
"  \"bool\": true,\n" \
"  \"bool2\": false,\n" \
"  \"null\": null,\n" \
"  \"obj\": {\n" \
"    \"int\": 10,\n" \
"    \"float\": 3.14,\n" \
"    \"bool\": true,\n" \
"    \"bool2\": false,\n" \
"    \"null\": null,\n" \
"    \"obj\": {\n" \
"      \"int\": 10,\n" \
"      \"float\": 3.14,\n" \
"      \"bool\": true,\n" \
"      \"bool2\": false,\n" \
"      \"null\": null,\n" \
"      \"arr\": [\n" \
"        10,\n" \
"        3.14,\n" \
"        true,\n" \
"        false,\n" \
"        null,\n" \
"        {\n" \
"          \"int\": 10,\n" \
"          \"float\": 3.14,\n" \
"          \"bool\": true,\n" \
"          \"bool2\": false,\n" \
"          \"null\": null,\n" \
"          \"obj\": {\n" \
"            \"int\": 10,\n" \
"            \"float\": 3.14,\n" \
"            \"bool\": true,\n" \
"            \"bool2\": false,\n" \
"            \"null\": null\n" \
"          }\n" \
"        }\n" \
"      ]\n" \
"    }\n" \
"  },\n" \
"  \"arr\": [\n" \
"    10,\n" \
"    3.14,\n" \
"    true,\n" \
"    false,\n" \
"    null,\n" \
"    {\n" \
"      \"int\": 10,\n" \
"      \"float\": 3.14,\n" \
"      \"bool\": true,\n" \
"      \"bool2\": false,\n" \
"      \"null\": null,\n" \
"      \"obj\": {\n" \
"        \"int\": 10,\n" \
"        \"float\": 3.14,\n" \
"        \"bool\": true,\n" \
"        \"bool2\": false,\n" \
"        \"null\": null\n" \
"      }\n" \
"    }\n" \
"  ]\n" \
"}\n"

// clang-format on

int
main() {
  char* pretty = fileio_prettify_json(JSON);
  printf("%s", pretty);

  int cmp = strcmp(pretty, CORRECT);

  free(pretty);

  printf("\nError: %i\n", cmp);

  return cmp;
}
