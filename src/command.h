#ifndef ENDIAN_COMMAND_H_
#define ENDIAN_COMMAND_H_

#include <concord/discord.h>
#include <concord/discord_codecs.h>

struct command_perm {
  const size_t len;
  const char* const* const arr;
};

struct command_perms {
  const size_t len;
  const struct command_perm* arr;
};

struct command_aliases {
  const size_t len;
  const char* const* const arr;
};

struct command_options {
  const int len;
  const struct command_option* arr;
  const struct command_perms perms;
};

struct command_option {
  const bool required;
  const bool autocomplete;
  const enum discord_application_command_option_types type;
  const char* name;
  const char* description;
  const struct command_aliases aliases;
  const struct discord_application_command_option_choices choices;
  const struct command_options options;
  const struct integers channel_types;
  const char* min_value;
  const char* max_value;
};

struct command {
  const enum discord_application_command_types type;
  const char* name;
  const char* description;
  const struct command_options options;
  const unsigned long default_member_permissions;
  const bool owner_only;
};

#define CMD_OPTS_DATA_OPTS_LEN 64
#define CMD_OPTS_DATA_SUBTREE_LEN 2

struct command_option_data {
  const char* name;
  const char* value;
};

struct command_options_data {
  size_t len;
  struct command_option_data arr[CMD_OPTS_DATA_OPTS_LEN];

  // discord supports at most 2 levels of nesting:
  //   root command -> subcommand group -> subcommand
  // unused elements are set to NULL
  const char* subtree[CMD_OPTS_DATA_SUBTREE_LEN];
};

enum command_event_type {
  COMMAND_EVENT_DISCORD_SLASH,
  COMMAND_EVENT_DISCORD_MESSAGE,
};

struct command_event {
  const enum command_event_type type;
  const void* data;
  struct command_options_data opts;

  unsigned long application_id;
  unsigned long guild_id;
  unsigned long channel_id;
  struct discord_guild_member* member;
  struct discord_user* user;
};

struct command_response {
  const char* content;
  const struct discord_embeds embeds;
  struct discord_message_reference* message_reference;
  struct discord_components* components;
  struct discord_attachments* attachments;
  u64bitmask flags;
};

// enum command_id;

// static const struct command commands[];

#include "engine/ref/commands.h"

void command_cb(enum command_id id, struct discord* client, const struct command_event* event);
void command_create_guild(const struct command* cmd, const struct command_event* event);
void command_create_global(const struct command* cmd, const struct command_event* event);
enum command_id command_id_get(const char* str);
void command_basic_response(struct discord* client, const struct command_event* event, bool ephemeral, const char* msg);
void command_response(struct discord* client, const struct command_event* event, const struct command_response* response);
int command_options_data_get(struct command_options_data* data, enum command_id cmd_id, struct discord* client, const struct command_event* event);
bool _get_command_sub(const struct command_event* event, const char* sub1, const char* sub2);
enum command_id command_event_get_id(const struct command_event* event);
unsigned long command_event_get_uuid(const struct command_event* event);

#define GET_COMMAND_OPTIONS(_command_event)                                                \
  for (const struct command_event* _event = _command_event; _event != NULL; _event = NULL) \
    for (int _i = -1; _i < (int)_event->opts.len; _i++)

#define GET_COMMAND_SUB(_sub1, _sub2) \
  if (_i == -1 && _get_command_sub(_event, _sub1, _sub2) == true)

#define GET_COMMAND_OPTION(_option_name)                               \
  if (_i >= 0 && strcmp(_event->opts.arr[_i].name, _option_name) == 0) \
    for (const char* value = _event->opts.arr[_i].value; value != NULL; value = NULL)

#endif
