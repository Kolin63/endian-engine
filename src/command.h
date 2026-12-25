#ifndef ENDIAN_COMMAND_H_
#define ENDIAN_COMMAND_H_

#include <concord/discord.h>
#include <concord/discord_codecs.h>

struct command_option_aliases {
  const char* const* arr;
  const size_t len;
};

struct command_options {
  const struct command_option* arr;
  const int len;
};

struct command_option {
  const bool required;
  const bool autocomplete;
  const enum discord_application_command_option_types type;
  const char* name;
  const char* description;
  const struct command_option_aliases aliases;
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

enum command_event_type {
  COMMAND_EVENT_DISCORD_SLASH,
  COMMAND_EVENT_DISCORD_MESSAGE,
};

struct command_event {
  const enum command_event_type type;
  const void* data;

  unsigned long application_id;
  unsigned long guild_id;
  unsigned long channel_id;
  struct discord_guild_member* member;
  struct discord_user* user;
};

struct command_response {
  const char* content;
  const struct discord_embeds* embeds;
  struct discord_message_reference* message_reference;
  struct discord_components* components;
  struct discord_attachments* attachments;
  u64bitmask flags;
};

// enum command_id;

// static const struct command commands[];

#include "engine/ref/commands.h"

void command_cb(enum command_id id, struct discord* client, const struct command_event* event);
void command_create(const struct command* cmd, const struct command_event* event);
void command_create_global(const struct command* cmd, const struct discord_ready* event);
enum command_id command_id_get(const char* str);
void command_basic_response(struct discord* client, const struct command_event* event, bool ephemeral, const char* msg);
void command_response(struct discord* client, const struct command_event* event, const struct command_response* response);
enum command_id command_event_get_id(const struct command_event* event);
unsigned long command_event_get_uuid(const struct command_event* event);

#endif
