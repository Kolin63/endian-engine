#mir_data << SET_ID>>

// https://docs.discord.com/developers/interactions/application-commands

#mir_tag_start PREPROC
#mir_tag_end

#mir_tag_start command
(struct command){
  // DISCORD_APPLICATION_CHAT_INPUT
  // DISCORD_APPLICATION_USER
  // DISCORD_APPLICATION_MESSAGE
  .type = DISCORD_APPLICATION_CHAT_INPUT,

  .name = "<< SET_ID>>",

  .description = "Description for CHAT_INPUT commands, 1-100 characters. Empty string for USER and MESSAGE commands",

  .options = (struct command_options){
    .len = 1,
    .arr = (struct command_option[]){
      (struct command_option){
        // DISCORD_APPLICATION_OPTION_SUB_COMMAND
        // DISCORD_APPLICATION_OPTION_SUB_COMMAND_GROUP
        // DISCORD_APPLICATION_OPTION_STRING
        // DISCORD_APPLICATION_OPTION_INTEGER
        // DISCORD_APPLICATION_OPTION_BOOLEAN
        // DISCORD_APPLICATION_OPTION_USER
        // DISCORD_APPLICATION_OPTION_CHANNEL
        // DISCORD_APPLICATION_OPTION_ROLE
        // DISCORD_APPLICATION_OPTION_MENTIONABLE
        // DISCORD_APPLICATION_OPTION_NUMBER
        // DISCORD_APPLICATION_OPTION_ATTACHMENT
        .type = DISCORD_APPLICATION_OPTION_STRING,

        .name = "1-32 character name",
        .description = "1-100 character description",

        .required = false,
        .optionally_required = false,

        // Choices for the user to pick from, max 25.
        .choices = (struct discord_application_command_option_choices){
          .size = 1,
          .array = (struct discord_application_command_option_choice[]){
            (struct discord_application_command_option_choice){
              .name = "1-100 character choice name",

              // Value for the choice, up to 100 characters if string
              // Can be STRING, INTEGER, or NUMBER, but must be formatted as a string
              .value = "500",
            },
          },
        },

        // array of application command option. max 25
        .options = (struct command_options){},

        // The channels shown will be restricted to these types
        // https://docs.discord.com/developers/resources/channel#channel-object-channel-types
        // DISCORD_CHANNEL_GUILD_TEXT
        // DISCORD_CHANNEL_DM
        // DISCORD_CHANNEL_GUILD_VOICE
        // DISCORD_CHANNEL_GROUP_DM
        // DISCORD_CHANNEL_GUILD_CATEGORY
        // DISCORD_CHANNEL_GUILD_ANNOUNCEMENT
        // DISCORD_CHANNEL_GUILD_NEWS
        // DISCORD_CHANNEL_GUILD_STORE
        // DISCORD_CHANNEL_ANNOUNCEMENT_THREAD
        // DISCORD_CHANNEL_GUILD_NEWS_THREAD
        // DISCORD_CHANNEL_GUILD_PUBLIC_THREAD
        // DISCORD_CHANNEL_GUILD_PRIVATE_THREAD
        // DISCORD_CHANNEL_GUILD_STAGE_VOICE
        // DISCORD_CHANNEL_GUILD_DIRECTORY
        // DISCORD_CHANNEL_GUILD_FORUM
        // DISCORD_CHANNEL_GUILD_MEDIA
        .channel_types = (struct integers){},

        .min_value = "0",
        .max_value = "100",

        // may not be set to true if choices are present.
        .autocomplete = true,
      },
    },
  },

  // Set of permissions represented as a bit set
  // discord.dev -> select app -> Overview -> Bot -> Bot Permissions
  .default_member_permissions = 123,
  .owner_only = false,
}
#mir_tag_end

// void (struct discord* client, const struct command_event* event)
#mir_tag_start command_cb
{
  unsigned long uuid = command_event_get_uuid(event);

  GET_COMMAND_OPTIONS(event) {
    GET_COMMAND_OPTION("player") {
      uuid = string_to_uuid(value);
    }
  }

  command_basic_response(client, event, false, "hello, world!");
}
#mir_tag_end
