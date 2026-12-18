#ifndef ENDIAN_GET_COMMAND_OPTIONS_H_
#define ENDIAN_GET_COMMAND_OPTIONS_H_

#include <stddef.h>
#include <string.h>

#include <concord/discord.h>
#include <concord/discord_codecs.h>

#include "endvec.h"
#include "command.h"

struct command_option_data {
  const char* name;
  const char* value;
};

struct command_options_data {
  size_t len;
  struct command_option_data arr[64];

  // discord supports at most 2 levels of nesting:
  //   root command -> subcommand group -> subcommand
  // unused elements are set to NULL
  const char* subtree[2];
};

struct command_options_data command_options_data_get(const struct command_event* event);

#define GET_COMMAND_OPTIONS(_discord_interaction)                                         \
  for (struct command_options_data data = command_options_data_get(_discord_interaction), \
                                   *i = 0;                                                \
       (size_t)i < data.len;                                                              \
       i++)

#define GET_COMMAND_OPTION(option_name)                   \
  if (strcmp(data.arr[(size_t)i].name, option_name) == 0) \
    for (const char* value = data.arr[(size_t)i].value; value != NULL; value = NULL)

#endif
