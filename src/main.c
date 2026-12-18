#include <concord/discord.h>
#include <pthread.h>
#include <signal.h>
#include <unistd.h>
#include <stdio.h>
#include <assert.h>

#include "function.h"
#include "bot.h"
#include "exit.h"
#include "regman.h"

static_assert(sizeof(char) == 1, "bad int size");
static_assert(sizeof(short int) == 2, "bad int size");
static_assert(sizeof(unsigned short int) == 2, "bad int size");
static_assert(sizeof(int) == 4, "bad int size");
static_assert(sizeof(unsigned int) == 4, "bad int size");
static_assert(sizeof(long int) == 8, "bad int size");
static_assert(sizeof(unsigned long int) == 8, "bad int size");
static_assert(sizeof(char*) == 8, "bad ptr size");

int
main() {
  struct sigaction sa = {0};
  sa.sa_handler = handle_sigint;
  sigaction(SIGINT, &sa, NULL);

  regman_init();

  bot_init();

  bot_start();

  regman_cleanup();
  function_call_cleanup();
  bot_cleanup();

  printf("Done\n");

  return 0;
}
