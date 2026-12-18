// https://docs.discord.com/developers/interactions/application-commands

#mir_tag_start PREPROC
#include <engine/function.h>
#mir_tag_end

#mir_tag_start command
#mir_tag_data save
(struct command){
  .type = DISCORD_APPLICATION_CHAT_INPUT,
  .name = "save",
  .description = "Save all data",
  .default_member_permissions = 8,
  .owner_only = true,
}
#mir_tag_end

// void (struct discord* client, const struct command_event* event)
#mir_tag_start command_cb
#mir_tag_data save
{
  function_call_save();

  command_basic_response(client, event, true, "Done Saving!");
}
#mir_tag_end
