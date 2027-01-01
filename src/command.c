#include "command.h"

#include <concord/application_command.h>
#include <concord/discord.h>
#include <concord/discord_codecs.h>
#include <stdlib.h>
#include <string.h>

#include "bot.h"
#include "command.h"
#include "log.h"

static struct discord_application_command_option_choices*
command_options_end_to_conc_fix_choices(
  const struct discord_application_command_option_choices* choices,
  enum discord_application_command_option_types type) {
  if (type != DISCORD_APPLICATION_OPTION_STRING) return (void*)choices;

  struct discord_application_command_option_choices* ret = malloc(sizeof(struct discord_application_command_option_choices));
  ret->size = choices->size;
  ret->array = malloc(sizeof(struct discord_application_command_option_choices) * choices->size);

  for (int i = 0; i < ret->size; i++) {
    ret->array[i].name = choices->array[i].name;
    char* val = malloc(strlen(choices->array[i].value) + 3);
    ret->array[i].value = val;
    strcpy(val, "\"");
    strcat(val, choices->array[i].value);
    strcat(val, "\"");
  }

  return ret;
}

static void
command_options_end_to_conc_free_choices(
  struct discord_application_command_option_choices* choices,
  enum discord_application_command_option_types type) {
  if (type != DISCORD_APPLICATION_OPTION_STRING) return;

  for (int i = 0; i < choices->size; i++) {
    free(choices->array[i].value);
  }

  free(choices->array);
  free(choices);
}

void
discord_application_command_options_cleanup(struct discord_application_command_options* opts) {
  if (opts == NULL) return;
  for (int i = 0; i < opts->size; i++) {
    command_options_end_to_conc_free_choices(opts->array[i].choices, opts->array[i].type);
    discord_application_command_options_cleanup(opts->array[i].options);
  }
  free(opts->array);
  free(opts);
}

// converts endian command options to concord command options
struct discord_application_command_options*
command_options_end_to_conc(const struct command_options* end) {
  struct discord_application_command_options* conc = malloc(sizeof(struct discord_application_command_options));

  conc->size = end->len;
  if (end->len > 0) {
    conc->array = malloc(sizeof(struct discord_application_command_option) * conc->size);
  } else {
    conc->array = NULL;
  }

  for (int i = 0; i < end->len; i++) {
    const struct command_option* eopt = &(end->arr[i]);
    struct discord_application_command_option* copt = &(conc->array[i]);
    copt->required = eopt->required;
    copt->autocomplete = eopt->autocomplete;
    copt->type = eopt->type;
    copt->name = (char*)eopt->name;
    copt->description = (char*)eopt->description;
    copt->choices = command_options_end_to_conc_fix_choices(&eopt->choices, eopt->type);
    copt->channel_types = (struct integers*)&eopt->channel_types;
    copt->min_value = (char*)eopt->min_value;
    copt->max_value = (char*)eopt->max_value;

    copt->options = command_options_end_to_conc(&eopt->options);
  }
  return conc;
}

void
command_create(const struct command* cmd, const struct command_event* event) {
  unsigned long app_id, guild_id;

  if (event->type == COMMAND_EVENT_DISCORD_SLASH) {
    const struct discord_interaction* data = event->data;
    app_id = data->application_id;
    guild_id = data->guild_id;
  } else if (event->type == COMMAND_EVENT_DISCORD_MESSAGE) {
    const struct discord_message* data = event->data;
    app_id = data->application_id;
    guild_id = data->guild_id;
  }

  struct discord_application_command_options* discord_opts = command_options_end_to_conc(&cmd->options);

  struct discord_create_guild_application_command discord_params = {
    .type = cmd->type,
    .name = (char*)cmd->name,
    .description = (char*)cmd->description,
    .options = discord_opts,
    .default_member_permissions = cmd->default_member_permissions,
  };

  discord_create_guild_application_command(
    bot_get_global()->discord_bot,
    app_id,
    guild_id,
    &discord_params,
    NULL);

  discord_application_command_options_cleanup(discord_opts);

  log_info("Loading command %s in guild %llu", cmd->name, event->guild_id);
}

void
command_create_global(const struct command* cmd, const struct discord_ready* event) {
  struct discord_application_command_options* discord_opts = command_options_end_to_conc(&cmd->options);

  struct discord_create_global_application_command discord_params = {
    .type = cmd->type,
    .name = (char*)cmd->name,
    .description = (char*)cmd->description,
    .options = discord_opts,
    .default_member_permissions = cmd->default_member_permissions,
  };

  discord_create_global_application_command(
    bot_get_global()->discord_bot,
    event->application->id,
    &discord_params,
    NULL);

  discord_application_command_options_cleanup(discord_opts);

  log_info("Loading global command %s", cmd->name);
}

static void
command_response_slash(struct discord* client, const struct discord_interaction* event,
                       const struct command_response* response) {
  struct discord_interaction_response params = {
    .type = DISCORD_INTERACTION_CHANNEL_MESSAGE_WITH_SOURCE,
    .data = &(struct discord_interaction_callback_data){
      .content = (char*)response->content,
      .embeds = (struct discord_embeds*)&response->embeds,
      .components = response->components,
      .attachments = response->attachments,
      .flags = response->flags,
    },
  };

  discord_create_interaction_response(client, event->id, event->token, &params, NULL);
}

static void
command_response_message(struct discord* client, const struct discord_message* event,
                         const struct command_response* response) {
  struct discord_message_reference* ref = &(struct discord_message_reference){
    .message_id = event->id,
    .channel_id = event->channel_id,
    .guild_id = event->guild_id,
  };

  if (response->message_reference != NULL) ref = response->message_reference;

  struct discord_create_message params = {
    .content = (char*)response->content,
    .embeds = (struct discord_embeds*)&response->embeds,
    .message_reference = ref,
    .components = response->components,
    .attachments = response->attachments,
    .flags = response->flags,
  };

  discord_create_message(client, event->channel_id, &params, NULL);
}

void
command_basic_response(struct discord* client,
                       const struct command_event* event,
                       bool ephemeral,
                       const char* msg) {
  switch (event->type) {
  case COMMAND_EVENT_DISCORD_SLASH:
    command_response_slash(
      client, event->data,
      &(struct command_response){
        .content = (char*)msg,
        .flags = ephemeral ? DISCORD_MESSAGE_EPHEMERAL : 0,
      });
    return;
  case COMMAND_EVENT_DISCORD_MESSAGE: {
    const struct discord_message* data = event->data;
    command_response_message(
      client, data,
      &(struct command_response){
        .content = (char*)msg,
        .message_reference = &(struct discord_message_reference){
          .message_id = data->id,
          .channel_id = data->channel_id,
          .guild_id = data->guild_id,
        },
      });
    return;
  }
  }
}

void
command_response(struct discord* client, const struct command_event* event,
                 const struct command_response* response) {
  switch (event->type) {
  case COMMAND_EVENT_DISCORD_SLASH:
    command_response_slash(client, event->data, response);
    return;
  case COMMAND_EVENT_DISCORD_MESSAGE:
    command_response_message(client, event->data, response);
    return;
  }
}

unsigned long
command_event_get_uuid(const struct command_event* event) {
  return event->user->id;
}

// name passed in can be the real name or an alias
// returns command option definition, or NULL
static const struct command_option*
get_opt_def(const char* name, const struct command_options* opts_def) {
  // check for actual names first
  for (int i = 0; i < opts_def->len; i++) {
    const struct command_option* opt_def = opts_def->arr + i;
    if (strcmp(opt_def->name, name) == 0) return opt_def;
  }

  // then check for aliases
  for (int i = 0; i < opts_def->len; i++) {
    const struct command_option* opt_def = opts_def->arr + i;
    for (size_t j = 0; j < opt_def->aliases.len; j++) {
      const char* alias = opt_def->aliases.arr[j];
      if (strcmp(alias, name) == 0) return opt_def;
    }
  }

  return NULL;
}

static void
command_options_data_append(struct command_options_data* data, const char* name,
                            const char* value) {
  struct command_option_data* elem = NULL;
  for (size_t i = 0; i < data->len; i++) {
    if (strcmp(data->arr[i].name, name) == 0) {
      elem = data->arr + i;
      break;
    }
  }
  if (elem == NULL) {
    data->len++;
    elem = data->arr + data->len - 1;
  }

  if (data->len > CMD_OPTS_DATA_OPTS_LEN) {
    log_error("Command options data overflow. '%s':'%s'", name, value);
    return;
  }

  elem->name = name;
  elem->value = value;
}

// returns next required cmd opt or NULL,
// after passed in opt, which can be NULL to get the first req opt
static const struct command_option*
get_next_req(const struct command_options* opts, const struct command_option* opt) {
  if (opts == NULL || opts->len == 0 || opts->arr == NULL) {
    return NULL;
  }

  int start;
  if (opt == NULL) {
    start = 0;
  } else {
    int current = opt - opts->arr;
    start = current + 1;
    if (start >= opts->len) return NULL;
  }

  for (int i = start; i < opts->len; i++) {
    if (opts->arr[i].required || opts->arr[i].optionally_required) return opts->arr + i;
  }

  return NULL;
}

static int
slash_command_options_data_get(struct command_options_data* data,
                               enum command_id cmd_id,
                               const struct discord_interaction* slash,
                               struct discord* client,
                               const struct command_event* event) {
  (void)client;
  (void)event;

  const struct command* cmd_def = &commands[cmd_id];

  const struct command_options* opts_def = &cmd_def->options;
  const struct discord_application_command_interaction_data_options* opts = slash->data->options;

  if (opts == NULL || opts->size == 0 || opts->array == NULL) return 0;

  const struct discord_application_command_interaction_data_option* opt = opts->array + 0;

  // subtree
  for (int i = 0; i < CMD_OPTS_DATA_SUBTREE_LEN; i++) {
    if (opt->type != DISCORD_APPLICATION_OPTION_SUB_COMMAND_GROUP &&
        opt->type != DISCORD_APPLICATION_OPTION_SUB_COMMAND) break;

    const struct command_option* opt_def = get_opt_def(opt->name, opts_def);
    data->subtree[i] = opt_def->name;

    opts_def = &opt_def->options;
    opts = opt->options;
    if (opts == NULL || opts->size == 0 || opts->array == NULL) {
      opt = NULL;
    } else {
      opt = opt->options->array + 0;
    }
  }

  // copy over options
  data->len = opts->size;
  for (size_t i = 0; i < data->len; i++) {
    data->arr[i].name = opts->array[i].name;
    data->arr[i].value = opts->array[i].value;
  }

  return 0;
}

static const char*
sanitize_discord_values(char* str, enum discord_application_command_option_types type) {
  if (type == DISCORD_APPLICATION_OPTION_USER) {
    // <@488335709883727882>
    char* start = str + 2;
    char* end = start;
    while (*end != '>' && *end != '\0') end++;
    *end = '\0';
    return start;
  }
  return str;
}

// returns pointer to the first space in str. might point to \0
// skips leading spaces
// accounts for strings ("foo" or 'bar')
static char*
end_of_token(const char* str) {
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

static int
cli_command_options_data_get(struct command_options_data* data,
                             enum command_id cmd_id,
                             char* cmd,
                             struct discord* client,
                             const struct command_event* event) {
  const struct command* cmd_def = &commands[cmd_id];

  // skip command name
  char* ptr = end_of_token(cmd);
  if (*ptr == '\0') return 0;
  *ptr = '\0';

  // this string contains subcommands, flags, and args
  const char* opts;
  opts = ptr + 1;

  // no options provided
  while (*opts == ' ') opts++;
  if (*opts == '\0') return 0;

  // options *were* provided, continue
  const struct command_options* opts_def = &cmd_def->options;

  // make subcommand tree
  for (int i = 0; i < CMD_OPTS_DATA_SUBTREE_LEN; i++) {
    if (*opts == '-' || *opts == '\0') break;

    const char* sub = opts;
    char* end = end_of_token(sub);
    bool is_last = (*end == '\0');
    *end = '\0';

    const struct command_option* opt_def = get_opt_def(sub, opts_def);
    if (opt_def == NULL ||
        (opt_def->type != DISCORD_APPLICATION_OPTION_SUB_COMMAND_GROUP &&
         opt_def->type != DISCORD_APPLICATION_OPTION_SUB_COMMAND)) {
      // undo string split
      if (!is_last) *end = ' ';
      break;
    };

    // at this point, we have verified that this *is* a subcommand
    data->subtree[i] = opt_def->name;
    opts_def = &opt_def->options;
    opts = end + 1;
  }

  // now for options/flags/args

  // we keep a pointer to the next required command option
  // if a value is supplied without a --tack, then we assume it is this
  // required option
  // then, we change the pointer to either NULL or the next required option
  const struct command_option* next_req = get_next_req(opts_def, NULL);

  // next_req_detour is the same, except it's set for when we are expecting a
  // value BECAUSE of a --tack
  const struct command_option* next_req_detour = NULL;

  while (*opts != '\0') {
    while (*opts == ' ') opts++;

    // if next_req_detour is set, prioritize that
    if (next_req_detour != NULL) {
      const char* str = opts;

      char* end = end_of_token(opts);
      if (*end == '\0') {
        opts = end;
      } else {
        *end = '\0';
        opts = end + 1;
      }

      if (*str == '\0') {
        command_basic_response(client, event, true, "Invalid command options");
        return 1;
      }

      const struct command_option* opt_def = next_req_detour;
      next_req_detour = NULL;

      str = sanitize_discord_values((char*)str, opt_def->type);
      command_options_data_append(data, opt_def->name, str);
      continue;
    }

    // -abc sets a, b, c to true
    // -x could be a value
    // but also check if it's a negative number and we're expecting a number
    else if (opts[0] == '-' && opts[1] != '-' &&
             !(next_req != NULL &&
               next_req->type == DISCORD_APPLICATION_OPTION_INTEGER &&
               opts[1] >= '0' && opts[1] <= '9')) {
      const char* str = opts + 1;

      char* end = end_of_token(opts);
      if (*end == '\0') {
        opts = end;
      } else {
        *end = '\0';
        opts = end + 1;
      }

      size_t len = end - str;
      for (size_t i = 0; i < len; i++) {
        char flag[2];
        flag[0] = str[i];
        flag[1] = '\0';
        const struct command_option* opt_def = get_opt_def(flag, opts_def);
        if (opt_def == NULL || opt_def->required || opt_def->optionally_required) {
          command_basic_response(client, event, true, "Invalid command options");
          return 1;
        }

        // it's a flag; set to true
        if (opt_def->type == DISCORD_APPLICATION_OPTION_BOOLEAN) {
          command_options_data_append(data, opt_def->name, "true");
          continue;
        }

        // it's not a flag; set next_req_detour
        next_req_detour = opt_def;
      }
      continue;
    }

    // --tack
    // if it's a flag, we set to true
    // otherwise, we set next_req_detour
    else if (opts[0] == '-' && opts[1] == '-') {
      const char* str = opts + 2;

      char* end = end_of_token(opts);
      if (*end == '\0') {
        opts = end;
      } else {
        *end = '\0';
        opts = end + 1;
      }

      const struct command_option* opt_def = get_opt_def(str, opts_def);
      if (opt_def == NULL || opt_def->required || opt_def->optionally_required) {
        command_basic_response(client, event, true, "Invalid command options");
        return 1;
      }

      // it's a flag; set to true
      if (opt_def->type == DISCORD_APPLICATION_OPTION_BOOLEAN) {
        command_options_data_append(data, opt_def->name, "true");
        continue;
      }

      // it's not a flag; set next_req_detour
      next_req_detour = opt_def;

      continue;
    }

    // fallback to next_req
    else if (next_req != NULL) {
      const char* str = opts;

      char* end = end_of_token(opts);
      if (*end == '\0') {
        opts = end;
      } else {
        *end = '\0';
        opts = end + 1;
      }

      if (*str == '\0') {
        command_basic_response(client, event, true, "Invalid command options");
        return 1;
      }

      const struct command_option* opt_def = next_req;
      next_req = get_next_req(opts_def, next_req);

      str = sanitize_discord_values((char*)str, opt_def->type);
      command_options_data_append(data, opt_def->name, str);
      continue;
    }

    // next_req is NULL, but opts are not done: error
    else {
      command_basic_response(client, event, true, "Invalid command options");
      return 1;
    }
  }

  return 0;
}

static int
message_command_options_data_get(struct command_options_data* data,
                                 enum command_id cmd_id,
                                 const struct discord_message* msg,
                                 struct discord* client,
                                 const struct command_event* event) {
  char* content = msg->content;

  char* cli_cmd = content;
  while (cli_cmd[0] == '!' || cli_cmd[0] == ' ') cli_cmd++;
  if (cli_cmd[0] == '\0') return 0;

  return cli_command_options_data_get(data, cmd_id, cli_cmd, client, event);
}

int
command_options_data_get(struct command_options_data* data,
                         enum command_id cmd_id,
                         struct discord* client,
                         const struct command_event* event) {
  memset(data, 0, sizeof(*data));

  switch (event->type) {
  case COMMAND_EVENT_DISCORD_SLASH:
    return slash_command_options_data_get(data, cmd_id, event->data, client, event);

  case COMMAND_EVENT_DISCORD_MESSAGE:
    return message_command_options_data_get(data, cmd_id, event->data, client, event);

  default:
    log_error("command_options_data_get() called, but not as a slash or message");
    return 1;
  }
}

bool
_get_command_sub(const struct command_event* event, const char* sub1, const char* sub2) {
  if (sub1 == NULL && sub2 == NULL) {
    if (event->opts.subtree[0] == NULL && event->opts.subtree[1] == NULL)
      return true;
  } else if (sub1 != NULL && sub2 == NULL) {
    if (event->opts.subtree[0] == NULL) return false;
    if (strcmp(event->opts.subtree[0], sub1) == 0) return true;
  } else if (sub1 == NULL && sub2 != NULL) {
    if (event->opts.subtree[1] == NULL) return false;
    if (strcmp(event->opts.subtree[1], sub2) == 0) return true;
  } else if (sub1 != NULL && sub2 != NULL) {
    if (event->opts.subtree[0] == NULL ||
        event->opts.subtree[1] == NULL) return false;
    if (strcmp(event->opts.subtree[0], sub1) == 0 &&
        strcmp(event->opts.subtree[1], sub2) == 0) return true;
  }
  return false;
}
