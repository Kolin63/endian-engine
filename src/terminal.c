#include "terminal.h"

#include <pthread.h>
#include <stdio.h>

#include <log.h>

static pthread_t global_thread;

static void*
terminal_start_thread(void*) {
  log_info("Starting terminal");
}

void
terminal_start() {
  pthread_create(&global_thread, NULL, terminal_start_thread, NULL);
}

void
terminal_cleanup() {
  log_info("Stopping terminal");
  pthread_cancel(global_thread);
}
