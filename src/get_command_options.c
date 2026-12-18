#include "get_command_options.h"

#include <stdlib.h>

#include "command.h"

static struct command_options_data
command_options_data_get_slash(const struct discord_interaction* event) {
  return (struct command_options_data){};
}

// returns pointer to the first space in str. might point to \0
// skips leading spaces
// accounts for strings ("foo" or 'bar')
static char*
cli_opts_end_of_token(const char* str) {
  const char* ptr = str;
  while (str[0] == ' ') ptr++;

  // set to \0, ", or '
  char seeking_for = ' ';
  if (ptr[0] == '"' || ptr[0] == '\'') {
    seeking_for = ptr[0];
    ptr++;
  }

  while (*ptr != seeking_for && *ptr != '\0') ptr++;

  return (char*)ptr;
}

static struct command_options_data
command_options_data_get_cli(char* cmd) {
  struct command_options_data ret = {};
  char* ptr;

  // get command name
  const char* name = cmd;
  ptr = cli_opts_end_of_token(name);
  if (ptr == NULL) return (struct command_options_data){};
  *ptr = '\0';

  // get command id and command definition
  const enum command_id cmd_id = command_id_get(name);
  if (cmd_id == COMMAND_UNKNOWN_) return (struct command_options_data){};
  const struct command* cmd_def = &commands[cmd_id];

  // this string contains subcommands, flags, and args
  const char* opts = ptr + 1;

  const struct command_options* opts_def = &cmd_def->options;
  const char* args;

  // make subcommand tree
  for (int i = 0; i < 2; i++) {
    while (*opts == ' ') opts++;
    char* next = cli_opts_end_of_token(opts);
    next = '\0';
    const char* sub = opts;
    opts = next + 1;

    for (int opt_i = 0; opt_i < opts_def->len; opt_i++) {
      if (strcmp(sub, opts_def->arr[opt_i].name) == 0) {
        ret.subtree[i] = opts_def->arr[opt_i].name;
        opts_def = &opts_def->arr[opt_i].options;
        break;
      }
    }
  }

  for (int i = 0; i < 2; i++) log_debug("%s", ret.subtree[i]);
}

static struct command_options_data
command_options_data_get_message(const struct discord_message* msg) {
  char* content = msg->content;

  char* cli_cmd = content;
  while (cli_cmd[0] == '!' || cli_cmd[0] == ' ') cli_cmd++;
  if (cli_cmd[0] == '\0') return (struct command_options_data){};

  return command_options_data_get_cli(cli_cmd);
}

struct command_options_data
command_options_data_get(const struct command_event* event) {
  switch (event->type) {
  case COMMAND_EVENT_DISCORD_SLASH:
    return command_options_data_get_slash(event->data);

  case COMMAND_EVENT_DISCORD_MESSAGE:
    return command_options_data_get_message(event->data);

  default:
    return (struct command_options_data){};
  }
}

struct command_options_data
command_options_data_cleanup(struct command_options_data* data) {}
