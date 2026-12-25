// https://docs.discord.com/developers/interactions/application-commands

#mir_tag_start PREPROC
#include <concord/discord.h>
#include <concord/discord-internal.h>
#mir_tag_end

#mir_tag_start command
#mir_tag_data cmd
(struct command){
  .type = DISCORD_APPLICATION_CHAT_INPUT,
  .name = "cmd",
  .description = "Make or remove guild commands",

  .options = (struct command_options){
    .len = 2,
    .arr = (struct command_option[]){
      (struct command_option){
        .type = DISCORD_APPLICATION_OPTION_SUB_COMMAND,
        .name = "make",
        .aliases = (struct command_aliases){.len = 2, .arr = (const char*[]){"mk", "m"}},
        .options = (struct command_options){
          .len = 2,
          .arr = (struct command_option[]){
            (struct command_option){
              .type = DISCORD_APPLICATION_OPTION_BOOLEAN,
              .name = "all",
              .aliases = (struct command_aliases){.len = 1, .arr = (const char*[]){"a"}},
              .required = false,
            },
            (struct command_option){
              .type = DISCORD_APPLICATION_OPTION_STRING,
              .name = "command",
              .description = "The name of the command you are trying to make",
              .required = false,
              .optionally_required = true,
            },
          },
        },
      },
      (struct command_option){
        .type = DISCORD_APPLICATION_OPTION_SUB_COMMAND,
        .name = "remove",
        .aliases = (struct command_aliases){.len = 2, .arr = (const char*[]){"rm", "r"}},
        .options = (struct command_options){
          .len = 3,
          .arr = (struct command_option[]){
            (struct command_option){
              .type = DISCORD_APPLICATION_OPTION_BOOLEAN,
              .name = "global",
              .description = "Delete global commands?",
              .aliases = (struct command_aliases){.len = 1, .arr = (const char*[]){"G"}},
              .required = false,
            },
            (struct command_option){
              .type = DISCORD_APPLICATION_OPTION_BOOLEAN,
              .name = "guild",
              .description = "Delete guild commands?",
              .aliases = (struct command_aliases){.len = 1, .arr = (const char*[]){"g"}},
              .required = false,
            },
            (struct command_option){
              .type = DISCORD_APPLICATION_OPTION_STRING,
              .name = "command",
              .description = "Delete this one guild command",
              .aliases = (struct command_aliases){.len = 2, .arr = (const char*[]){"cmd", "c"}},
              .required = false,
              .optionally_required = true,
            },
          },
        },
      },
    },
  },

  .default_member_permissions = 8,
  .owner_only = true,
}
#mir_tag_end
;

#mir_tag_start PREPROC_SRC
static void
cmd_mk_cb(struct discord* client, const struct command_event* event) {
  enum command_id id = COMMAND_UNKNOWN_;
  bool make_all = false;

  GET_COMMAND_OPTIONS(event) {
    GET_COMMAND_OPTION("all") {
      if (value[0] == 't') make_all = true;
    }
    else GET_COMMAND_OPTION("command") {
      id = command_id_get(value);
    }
  }

  if (make_all) {
    for (enum command_id i = COMMAND_UNKNOWN_ + 1; i < COMMAND_MAX_; i++) {
      if (i == COMMAND_CMD) continue;
      command_create(&commands[i], event);
    }
    command_basic_response(client, event, true, "Made commands");
    return;
  }

  if (id == COMMAND_UNKNOWN_) {
    command_basic_response(client, event, true, "Unknown command id");
  }

  if (id == COMMAND_CMD) {
    command_basic_response(client, event, true, "That command stays global!");
  }

  command_create(&commands[id], event);
  command_basic_response(client, event, true, "Made command");
}

static void
cmd_rm_cb(struct discord* client, const struct command_event* event) {
  bool delete_global = false;
  bool delete_guild = false;
  enum command_id command = COMMAND_UNKNOWN_;

  GET_COMMAND_OPTIONS(event) {
    GET_COMMAND_OPTION("global") {
      delete_global = true;
    }
    else GET_COMMAND_OPTION("guild") {
      delete_guild = true;
    }
    else GET_COMMAND_OPTION("command") {
      command = command_id_get(value);
    }
  }

  // delete one guild
  if (command != COMMAND_UNKNOWN_) {
    discord_delete_guild_application_command(client, event->application_id, event->guild_id, command, NULL);
    command_basic_response(client, event, true, "Deleted guild command");
    return;
  }

  struct discord_application_commands cmds = {};
  struct discord_ret_application_commands ret = {.sync = &cmds};

  // globals - remove all except cmd
  if (delete_global) {
    discord_get_global_application_commands(client, event->application_id, &ret);
    for (int i = 0; i < cmds.size; i++) {
      if (command_id_get(cmds.array[i].name) == COMMAND_CMD) continue;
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

// void (struct discord* client, const struct command_event* event)
#mir_tag_start command_cb
#mir_tag_data cmd
{
  GET_COMMAND_OPTIONS(event) {
    GET_COMMAND_SUB("make", NULL) {
      cmd_mk_cb(client, event);
    }
    else GET_COMMAND_SUB("remove", NULL) {
      cmd_rm_cb(client, event);
    }
  }
}
#mir_tag_end
