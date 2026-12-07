// https://docs.discord.com/developers/interactions/application-commands

#mir_tag_start PREPROC
#include <concord/discord.h>
#include <concord/discord-internal.h>
#mir_tag_end

#mir_tag_start command
#mir_tag_data mkcmd
(struct command){
  .type = DISCORD_APPLICATION_CHAT_INPUT,
  .name = "mkcmd",
  .description = "Make guild commands",

  .options = (struct command_options){
    .len = 2,
    .arr = (struct command_option[]){
      (struct command_option){
        .type = DISCORD_APPLICATION_OPTION_BOOLEAN,
        .name = "all",
        .description = "Make all",
        .required = false,
      },
      (struct command_option){
        .type = DISCORD_APPLICATION_OPTION_STRING,
        .name = "command",
        .description = "The name of the command you are trying to make",
        .required = false,
      },
    },
  },

  .default_member_permissions = 8,
  .owner_only = true,
}
#mir_tag_end

// void (struct discord* client, const struct discord_interaction* event)
#mir_tag_start command_cb
#mir_tag_data mkcmd
{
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
      if (i == COMMAND_MKCMD) continue;
      command_create(&commands[i], event);
    }
    command_basic_response(client, event, true, "Made commands");
    return;
  }

  if (id == COMMAND_UNKNOWN_) {
    command_basic_response(client, event, true, "Unknown command id");
  }

  if (id == COMMAND_MKCMD) {
    command_basic_response(client, event, true, "That command stays global!");
  }

  command_create(&commands[id], event);
  command_basic_response(client, event, true, "Made command");
}
#mir_tag_end
