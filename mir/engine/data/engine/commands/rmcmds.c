// https://docs.discord.com/developers/interactions/application-commands

#mir_tag_start PREPROC
#include <string.h>
#include <stdlib.h>

#include <concord/discord.h>
#include <concord/discord-internal.h>
#include <log.h>
#mir_tag_end

#mir_tag_start command
#mir_tag_data rmcmds
(struct command){
  .type = DISCORD_APPLICATION_CHAT_INPUT,
  .name = "rmcmds",
  .description = "Remove all global and guild commands",

  .options = (struct command_options){
    .len = 2,
    .arr = (struct command_option[]){
      (struct command_option){
        .type = DISCORD_APPLICATION_OPTION_BOOLEAN,
        .name = "global",
        .description = "Delete global commands?",
        .required = false,
      },
      (struct command_option){
        .type = DISCORD_APPLICATION_OPTION_BOOLEAN,
        .name = "guild",
        .description = "Delete guild commands?",
        .required = false,
      },
      (struct command_option){
        .type = DISCORD_APPLICATION_OPTION_STRING,
        .name = "command",
        .description = "Delete this one guild command",
        .required = false,
      },
    },
  },

  .default_member_permissions = 8,
  .owner_only = true,
}
#mir_tag_end

// void (struct discord* client, const struct command_event* event)
#mir_tag_start command_cb
#mir_tag_data rmcmds
{
  bool delete_global = false;
  bool delete_guild = false;
  enum command_id command = COMMAND_UNKNOWN_;

  GET_COMMAND_OPTIONS(event) {
    GET_COMMAND_OPTION("global") {
      if (value[0] == 't') delete_global = true;
    }
    else GET_COMMAND_OPTION("guild") {
      if (value[0] == 't') delete_guild = true;
    }
    else GET_COMMAND_OPTION("command") {
      command = command_id_get(value);
    }
  }

  // delete one guild
  if (command != COMMAND_UNKNOWN_) {
    discord_delete_guild_application_command(client, event->application_id, event->guild_id, command, NULL);
    return;
  }

  struct discord_application_commands cmds = {};
  struct discord_ret_application_commands ret = {.sync = &cmds};

  // globals - remove all except mkcmds
  if (delete_global) {
    discord_get_global_application_commands(client, event->application_id, &ret);
    for (int i = 0; i < cmds.size; i++) {
      if (command_id_get(cmds.array[i].name) == COMMAND_MKCMD) continue;
      log_info("Removing global command %s", cmds.array[i].name);
      discord_delete_global_application_command(client, event->application_id, cmds.array[i].id, NULL);
    }
  }

  // guild
  if (delete_guild) {
    discord_get_guild_application_commands(client, event->application_id, event->guild_id, &ret);
    for (int i = 0; i < cmds.size; i++) {
      log_info("Removing guild command %s from guild %llu", cmds.array[i].name, event->guild_id);
      discord_delete_guild_application_command(client, event->application_id, event->guild_id, cmds.array[i].id, NULL);
    }
  }

  const char* msg;
  if (delete_global && delete_guild) {
    msg = "Deleted global and guild commands (global commands may take up to an hour to be deleted)";
  } else if (delete_global) {
    msg = "Deleted global commands (global commands may take up to an hour to be deleted)";
  } else if (delete_guild) {
    msg = "Deleted guild commands";
  } else {
    msg = "Did nothing";
  }

  command_basic_response(client, event, true, msg);
}
#mir_tag_end
