#include "ui/app.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termbox2.h>

#include "clock.h"
#include "control.h"
#include "platform/platform.h"
#include "process.h"
#include "system.h"
#include "ui/draw.h"
#include "ui/view.h"

#define FIRST_SAMPLE_NS 1000000000ULL
#define REFRESH_NS      1500000000ULL
#define FRAME_MS        80
#define NOTICE_NS       3000000000ULL

typedef struct App
{
  ProcessList processes;
  ViewState view;
  unsigned long long sampled_at;
  unsigned long long next_sample_at;
  unsigned long long notice_until;
  bool running;
} App;

static pid_t selected_pid(const App *app)
{
  const ProcessList *list = &app->processes;

  if (app->view.selected < 0 || app->view.selected >= list->count)
  {
    return -1;
  }

  return list->items[app->view.selected].pid;
}

static void select_pid(App *app, pid_t pid)
{
  const ProcessList *list = &app->processes;

  for (int i = 0; i < list->count; i++)
  {
    if (list->items[i].pid == pid)
    {
      app->view.selected = i;
      return;
    }
  }

  if (app->view.selected >= list->count)
  {
    app->view.selected = list->count > 0 ? list->count - 1 : 0;
  }
}

static void push_history(ViewState *view, double value)
{
  if (view->history_count == VIEW_HISTORY_SIZE)
  {
    memmove(view->cpu_history, view->cpu_history + 1,
            sizeof(double) * (VIEW_HISTORY_SIZE - 1));
    view->history_count--;
  }

  view->cpu_history[view->history_count] = value;
  view->history_count++;
}

static void sample(App *app)
{
  ProcessList next = {NULL, 0};
  SystemStats system;
  unsigned long long now = clock_now_ns();

  if (platform_list_processes(&next) != 0 || platform_read_system(&system) != 0)
  {
    process_list_free(&next);
    return;
  }

  pid_t pid = selected_pid(app);
  bool first = app->sampled_at == 0;
  bool was_loading = app->view.loading;

  if (!first)
  {
    process_list_measure_cpu(&next, &app->processes, now - app->sampled_at);
    push_history(&app->view, system_cpu_percent(&app->view.system, &system));
  }

  process_list_free(&app->processes);
  app->processes = next;
  app->view.system = system;
  app->view.loading = first;
  app->sampled_at = now;
  process_list_sort(&app->processes, app->view.sort_key);

  if (was_loading)
  {
    app->view.selected = 0;
    return;
  }

  select_pid(app, pid);
}

static void move_selection(App *app, int delta)
{
  int last = app->processes.count - 1;
  int selected = app->view.selected + delta;

  if (selected > last)
  {
    selected = last;
  }

  if (selected < 0)
  {
    selected = 0;
  }

  app->view.selected = selected;
}

static void cycle_sort(App *app)
{
  app->view.sort_key = sort_key_next(app->view.sort_key);
  process_list_sort(&app->processes, app->view.sort_key);
  app->view.selected = 0;
  app->view.scroll = 0;
}

static void toggle_pause(App *app)
{
  if (app->view.loading || app->view.selected >= app->processes.count)
  {
    return;
  }

  Process *process = &app->processes.items[app->view.selected];
  bool paused = process->state == 'T';
  const char *verb = paused ? "resume" : "pause";
  int error =
      control_send(process->pid, paused ? CONTROL_RESUME : CONTROL_PAUSE);

  if (error == 0)
  {
    process->state = paused ? 'S' : 'T';
    snprintf(app->view.notice, sizeof(app->view.notice), "%s %s (PID %d)",
             paused ? "Resumed" : "Paused", process->name, process->pid);
  }
  else
  {
    const char *reason =
        error == CONTROL_PROTECTED ? "protected process" : strerror(error);

    snprintf(app->view.notice, sizeof(app->view.notice), "Can't %s %s: %s",
             verb, process->name, reason);
  }

  app->view.notice_is_error = error != 0;
  app->notice_until = clock_now_ns() + NOTICE_NS;
}

static void handle_key(App *app, const struct tb_event *event)
{
  uint32_t ch = event->ch;
  uint16_t key = event->key;
  int page = view_page_size();

  if (ch == 'q' || key == TB_KEY_ESC || key == TB_KEY_CTRL_C)
  {
    app->running = false;
  }
  else if (ch == 'j' || key == TB_KEY_ARROW_DOWN)
  {
    move_selection(app, 1);
  }
  else if (ch == 'k' || key == TB_KEY_ARROW_UP)
  {
    move_selection(app, -1);
  }
  else if (key == TB_KEY_PGDN)
  {
    move_selection(app, page);
  }
  else if (key == TB_KEY_PGUP)
  {
    move_selection(app, -page);
  }
  else if (ch == 'g' || key == TB_KEY_HOME)
  {
    move_selection(app, -app->processes.count);
  }
  else if (ch == 'G' || key == TB_KEY_END)
  {
    move_selection(app, app->processes.count);
  }
  else if (ch == 's')
  {
    cycle_sort(app);
  }
  else if (ch == 'p')
  {
    toggle_pause(app);
  }
}

static bool supports_truecolor(void)
{
  const char *colorterm = getenv("COLORTERM");

  if (colorterm == NULL)
  {
    return false;
  }

  if (strcmp(colorterm, "truecolor") == 0 || strcmp(colorterm, "24bit") == 0)
  {
    return true;
  }

  return false;
}

int app_run(SortKey sort_key)
{
  if (tb_init() != TB_OK)
  {
    return -1;
  }

  bool truecolor = supports_truecolor();

  tb_set_output_mode(truecolor ? TB_OUTPUT_TRUECOLOR : TB_OUTPUT_256);
  draw_set_truecolor(truecolor);

  App app;

  memset(&app, 0, sizeof(app));
  app.processes.items = NULL;
  app.view.processes = &app.processes;
  app.view.sort_key = sort_key;
  app.view.loading = true;
  app.running = true;

  while (app.running)
  {
    unsigned long long now = clock_now_ns();

    if (now >= app.next_sample_at)
    {
      bool first = app.sampled_at == 0;

      sample(&app);
      app.next_sample_at = now + (first ? FIRST_SAMPLE_NS : REFRESH_NS);
    }

    if (app.notice_until != 0 && now >= app.notice_until)
    {
      app.view.notice[0] = '\0';
      app.notice_until = 0;
    }

    view_draw(&app.view);
    app.view.frame++;

    struct tb_event event;

    if (tb_peek_event(&event, FRAME_MS) == TB_OK && event.type == TB_EVENT_KEY)
    {
      handle_key(&app, &event);
    }
  }

  tb_shutdown();
  process_list_free(&app.processes);
  return 0;
}
