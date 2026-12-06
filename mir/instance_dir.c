#include "instance_dir.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include <log.h>

#include "../src/fileio.h"

int
instance_dir_write(const char* instance_dir) {
  const char* path = END_REF_SRC_DIR "/ref/instance_dir.h";

  const char* prefix =
      "\
#ifndef ENDIAN_REFLECTIONS_INSTANCE_DIR_H_\n\
#define ENDIAN_REFLECTIONS_INSTANCE_DIR_H_\n\
\n\
#define INSTANCE_DIR \"";

  const char* postfix =
      "\
\"\n\
\n\
#endif";

  char* buf = malloc(strlen(prefix) + strlen(instance_dir) + strlen(postfix) + 1);
  strcpy(buf, prefix);
  strcat(buf, instance_dir);
  strcat(buf, postfix);

  FILE* fileread = fopen(path, "r");
  if (fileread != NULL) {
    char* filecurrent = fileio_read_all(fileread);

    if (strcmp(filecurrent, buf) == 0) {
      free(buf);
      free(filecurrent);
      fclose(fileread);
      return 0;
    }

    free(filecurrent);
    fclose(fileread);
  }

  FILE* file = fopen(path, "w");

  if (file == NULL) {
    log_error("Could not open file %s", path);
    return 1;
  }

  if (fputs(buf, file) == EOF) {
    log_error("Could not write to file ref/instance_dir.h");
    free(buf);
    fclose(file);
    return 1;
  }

  free(buf);
  fclose(file);
  return 0;
}

char*
instance_dir_expand() {
  char* instance_dir = strdup(END_REF_INSTANCE);
  bool default_root = !(instance_dir[0] == '/');

  if (default_root == true) {
    char* buf = instance_dir;
#ifdef __linux__
    const char* home = getenv("HOME");
    if (!home) {
      log_error("Could not get value of $HOME");
      free(instance_dir);
      exit(1);
    }
    instance_dir = malloc(strlen(home) + 21 + strlen(buf) + 1);
    strcpy(instance_dir, home);
    strcat(instance_dir, "/.local/share/endian/");
    fileio_ensure_dir_exists(instance_dir);
#else
    static_assert(false, "Default root not supported on this OS");
#endif
    strcat(instance_dir, buf);
    free(buf);
  }

  fileio_ensure_dir_exists(instance_dir);

  return instance_dir;
}
