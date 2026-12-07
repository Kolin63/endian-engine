#include "command.h"

#include <concord/application_command.h>
#include <concord/discord.h>
#include <concord/discord_codecs.h>
#include <stdlib.h>
#include <string.h>

#include "bot.h"
#include "command.h"
#include "log.h"

void
discord_application_command_options_cleanup(struct discord_application_command_options* opts) {
  if (opts == NULL) return;
  for (int i = 0; i < opts->size; i++) {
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
    copt->choices = (struct discord_application_command_option_choices*)&eopt->choices;
    copt->channel_types = (struct integers*)&eopt->channel_types;
    copt->min_value = (char*)eopt->min_value;
    copt->max_value = (char*)eopt->max_value;

    copt->options = command_options_end_to_conc(&eopt->options);
  }
  return conc;
}

void
command_create(const struct command* cmd, const struct discord_interaction* event) {
  struct discord_application_command_options* discord_opts = command_options_end_to_conc(&cmd->options);

  struct discord_create_guild_application_command discord_params = {
    .type = cmd->type,
    .name = (char*)cmd->name,
    .description = (char*)cmd->description,
    .options = discord_opts,
    .default_member_permissions = cmd->default_member_permissions};

  discord_create_guild_application_command(
      bot_get_global()->discord_bot,
      event->application_id,
      event->guild_id,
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
    .default_member_permissions = cmd->default_member_permissions};

  discord_create_global_application_command(
      bot_get_global()->discord_bot,
      event->application->id,
      &discord_params,
      NULL);

  discord_application_command_options_cleanup(discord_opts);

  log_info("Loading global command %s", cmd->name);
}

void
command_basic_response(struct discord* client,
                       const struct discord_interaction* event,
                       bool ephemeral,
                       const char* msg) {
  struct discord_interaction_response params = {
    .type = DISCORD_INTERACTION_CHANNEL_MESSAGE_WITH_SOURCE,
    .data = &(struct discord_interaction_callback_data){
      .content = (char*)msg,
      .flags = ephemeral ? DISCORD_MESSAGE_EPHEMERAL : 0,
    },
  };

  discord_create_interaction_response(client, event->id, event->token, &params, NULL);
}

unsigned long
command_event_get_uuid(const struct discord_interaction* event) {
  return event->member->user->id;
}
