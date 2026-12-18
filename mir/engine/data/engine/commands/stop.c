// https://docs.discord.com/developers/interactions/application-commands

#mir_tag_start PREPROC
#include <log.h>

#include <engine/exit.h>
#mir_tag_end

#mir_tag_start command
#mir_tag_data stop
(struct command){
  .type = DISCORD_APPLICATION_CHAT_INPUT,
  .name = "stop",
  .description = "Stop the bot",
  .default_member_permissions = 8,
  .owner_only = true,
}
#mir_tag_end

// void (struct discord* client, const struct command_event* event)
#mir_tag_start command_cb
#mir_tag_data stop
{
  command_basic_response(client, event, false, "Stopping bot!");
  log_info("Stopping bot!");

  handle_exit();
}
#mir_tag_end
