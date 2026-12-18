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
      .embeds = (void*)response->embeds,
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
    .embeds = (void*)response->embeds,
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
  case COMMAND_EVENT_DISCORD_SLASH: {
    return command_response_slash(
        client, event->data,
        &(struct command_response){
          .content = (char*)msg,
          .flags = ephemeral ? DISCORD_MESSAGE_EPHEMERAL : 0,
        });
  }
  case COMMAND_EVENT_DISCORD_MESSAGE: {
    const struct discord_message* data = event->data;
    return command_response_message(
        client, event->data,
        &(struct command_response){
          .content = (char*)msg,
          .message_reference = &(struct discord_message_reference){
            .message_id = data->id,
            .channel_id = data->channel_id,
            .guild_id = data->guild_id,
          },
        });
  }
  }
}

void
command_response(struct discord* client, const struct command_event* event,
                 const struct command_response* response) {
  switch (event->type) {
  case COMMAND_EVENT_DISCORD_SLASH:
    command_response_slash(client, event->data, response);
  case COMMAND_EVENT_DISCORD_MESSAGE:
    command_response_message(client, event->data, response);
  }
}

unsigned long
command_event_get_uuid(const struct command_event* event) {
  return event->user->id;
}
