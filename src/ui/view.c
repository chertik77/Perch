#include "ui/view.h"

#include <stdio.h>

#include "format.h"
#include "ui/draw.h"
#include "ui/theme.h"

#define MIN_WIDTH   80
#define MIN_HEIGHT  16
#define CARDS_Y     3
#define CARD_HEIGHT 5
#define TABLE_Y     (CARDS_Y + CARD_HEIGHT + 1)
#define CPU_BAR     10

typedef struct Columns
{
  int pid;
  int name;
  int status;
  int cpu;
  int memory;
  int right;
} Columns;

static double latest_cpu(const ViewState *state)
{
  return state->history_count > 0 ? state->cpu_history[state->history_count - 1]
                                  : 0.0;
}

static uint32_t level_color(double percent)
{
  if (percent >= 75.0)
  {
    return THEME_RED;
  }

  if (percent >= 40.0)
  {
    return THEME_YELLOW;
  }

  return THEME_ACCENT;
}

static int count_state(const ProcessList *list, char state)
{
  int count = 0;

  for (int i = 0; i < list->count; i++)
  {
    if (list->items[i].state == state)
    {
      count++;
    }
  }

  return count;
}

static void draw_header(const ViewState *state, int width)
{
  draw_text(2, 1, 1, THEME_ACCENT, THEME_BACKGROUND, "\u25C6");
  draw_text(4, 1, 16, THEME_FOREGROUND | DRAW_BOLD, THEME_BACKGROUND,
            "processik");

  char cores[32];

  snprintf(cores, sizeof(cores), "%d cores", state->system.cpu_count);
  draw_text(15, 1, 16, THEME_DIM, THEME_BACKGROUND, cores);

  const char *status = state->loading ? "sampling" : "live";
  int status_x = width - 3 - draw_text_width(status);

  draw_spinner(status_x - 2, 1, state->frame, THEME_ACCENT, THEME_BACKGROUND);
  draw_text(status_x, 1, 16, THEME_SUBTLE, THEME_BACKGROUND, status);

  if (state->notice[0] == '\0')
  {
    return;
  }

  int left = 15 + draw_text_width(cores) + 5;
  int right = status_x - 5;
  int notice_width = draw_text_width(state->notice);

  if (notice_width > right - left)
  {
    notice_width = right - left;
  }

  if (notice_width <= 0)
  {
    return;
  }

  uint32_t color = state->notice_is_error ? THEME_RED : THEME_GREEN;
  int notice_x = right - notice_width;

  draw_dot(notice_x - 2, 1, color, THEME_BACKGROUND);
  draw_text(notice_x, 1, notice_width, THEME_MUTED, THEME_BACKGROUND,
            state->notice);
}

static void draw_cpu_card(const ViewState *state, int x, int width)
{
  int inner = width - 4;
  int y = CARDS_Y;

  draw_card(x, y, width, CARD_HEIGHT, "CPU");

  if (state->loading)
  {
    draw_skeleton(x + 2, y + 1, 8, state->frame, THEME_BACKGROUND);
    draw_skeleton(x + 2, y + 3, inner, state->frame, THEME_BACKGROUND);
    return;
  }

  double cpu = latest_cpu(state);
  char value[16];

  snprintf(value, sizeof(value), "%.1f%%", cpu);
  draw_text(x + 2, y + 1, inner, THEME_FOREGROUND | DRAW_BOLD, THEME_BACKGROUND,
            value);
  draw_text(x + 2, y + 2, inner, THEME_SUBTLE, THEME_BACKGROUND, "all cores");

  int spark = inner - 10;

  if (spark > state->history_count)
  {
    spark = state->history_count;
  }

  if (spark > 0)
  {
    double values[VIEW_HISTORY_SIZE];
    int first = state->history_count - spark;

    for (int i = 0; i < spark; i++)
    {
      values[i] = state->cpu_history[first + i] / 100.0;
    }

    draw_sparkline(x + width - 2 - spark, y + 1, values, spark, THEME_ACCENT,
                   THEME_BACKGROUND);
  }

  draw_progress(x + 2, y + 3, inner, cpu / 100.0, level_color(cpu),
                THEME_BACKGROUND);
}

static void draw_memory_card(const ViewState *state, int x, int width)
{
  int inner = width - 4;
  int y = CARDS_Y;

  draw_card(x, y, width, CARD_HEIGHT, "Memory");

  if (state->loading)
  {
    draw_skeleton(x + 2, y + 1, 12, state->frame, THEME_BACKGROUND);
    draw_skeleton(x + 2, y + 3, inner, state->frame, THEME_BACKGROUND);
    return;
  }

  unsigned long long used = state->system.memory_used_bytes;
  unsigned long long total = state->system.memory_total_bytes;
  double percent = total > 0 ? 100.0 * (double)used / (double)total : 0.0;
  char used_text[16];
  char total_text[16];
  char detail[48];

  format_bytes(used, used_text, sizeof(used_text));
  format_bytes(total, total_text, sizeof(total_text));
  snprintf(detail, sizeof(detail), "of %s \u00B7 %.0f%% used", total_text,
           percent);

  draw_text(x + 2, y + 1, inner, THEME_FOREGROUND | DRAW_BOLD, THEME_BACKGROUND,
            used_text);
  draw_text(x + 2, y + 2, inner, THEME_SUBTLE, THEME_BACKGROUND, detail);
  draw_progress(x + 2, y + 3, inner, percent / 100.0, level_color(percent),
                THEME_BACKGROUND);
}

static void draw_tasks_card(const ViewState *state, int x, int width)
{
  int inner = width - 4;
  int y = CARDS_Y;

  draw_card(x, y, width, CARD_HEIGHT, "Processes");

  if (state->loading)
  {
    draw_skeleton(x + 2, y + 1, 6, state->frame, THEME_BACKGROUND);
    draw_skeleton(x + 2, y + 3, inner / 2, state->frame, THEME_BACKGROUND);
    return;
  }

  const ProcessList *list = state->processes;
  char value[16];
  char sorted[32];

  snprintf(value, sizeof(value), "%d", list->count);
  snprintf(sorted, sizeof(sorted), "sorted by %s",
           sort_key_label(state->sort_key));
  draw_text(x + 2, y + 1, inner, THEME_FOREGROUND | DRAW_BOLD, THEME_BACKGROUND,
            value);
  draw_text(x + 2, y + 2, inner, THEME_SUBTLE, THEME_BACKGROUND, sorted);

  char running[32];
  char stopped[32];

  snprintf(running, sizeof(running), "%d running", count_state(list, 'R'));
  snprintf(stopped, sizeof(stopped), "%d stopped", count_state(list, 'T'));

  int badge_x = x + 2;

  badge_x += draw_badge(badge_x, y + 3, running, THEME_GREEN, THEME_SURFACE);
  draw_badge(badge_x + 1, y + 3, stopped, THEME_YELLOW, THEME_SURFACE);
}

static Columns table_columns(int width)
{
  Columns columns;

  columns.right = width - 4;
  columns.pid = 4;
  columns.name = 13;
  columns.memory = columns.right - 8;
  columns.cpu = columns.memory - 4 - (CPU_BAR + 7);
  columns.status = columns.cpu - 13;
  return columns;
}

static void draw_column_title(int x, int y, const char *title, bool active)
{
  uint32_t color = active ? THEME_FOREGROUND : THEME_SUBTLE;
  int written = draw_text(x, y, 16, color, THEME_BACKGROUND, title);

  if (active)
  {
    draw_text(x + written + 1, y, 1, THEME_ACCENT, THEME_BACKGROUND, "\u2193");
  }
}

static void draw_number_title(int right, int y, const char *title, bool active)
{
  uint32_t color = active ? THEME_FOREGROUND : THEME_SUBTLE;
  int x = right - draw_text_width(title);

  draw_text(x, y, 16, color, THEME_BACKGROUND, title);

  if (active)
  {
    draw_text(x - 2, y, 1, THEME_ACCENT, THEME_BACKGROUND, "\u2193");
  }
}

static void draw_table_header(const ViewState *state, const Columns *columns,
                              int y)
{
  SortKey key = state->sort_key;

  draw_number_title(columns->pid + 7, y, "PID", key == SORT_PID);
  draw_column_title(columns->name, y, "Name", key == SORT_NAME);
  draw_column_title(columns->status, y, "Status", false);
  draw_column_title(columns->cpu, y, "CPU", key == SORT_CPU);
  draw_number_title(columns->memory + 8, y, "Memory", key == SORT_MEMORY);
}

static void draw_status(int x, int y, char state, uint32_t background)
{
  const char *label = "sleeping";
  uint32_t color = THEME_DIM;

  if (state == 'R')
  {
    label = "running";
    color = THEME_GREEN;
  }
  else if (state == 'T' || state == 't')
  {
    label = "stopped";
    color = THEME_YELLOW;
  }
  else if (state == 'Z')
  {
    label = "zombie";
    color = THEME_RED;
  }
  else if (state == 'D')
  {
    label = "waiting";
    color = THEME_BLUE;
  }
  else if (state == 'I')
  {
    label = "idle";
  }
  else if (state == '?')
  {
    label = "unknown";
  }

  draw_dot(x, y, color, background);
  draw_text(x + 2, y, 10, THEME_MUTED, background, label);
}

static void draw_row(const Process *process, const Columns *columns, int y,
                     bool selected)
{
  uint32_t background = selected ? THEME_SELECTED : THEME_BACKGROUND;
  char text[32];

  draw_fill(3, y, columns->right - 2, 1, background);

  if (selected)
  {
    draw_text(3, y, 1, THEME_ACCENT, background, "\u258E");
  }

  snprintf(text, sizeof(text), "%7d", process->pid);
  draw_text(columns->pid, y, 7, THEME_SUBTLE, background, text);
  draw_text(columns->name, y, columns->status - columns->name - 2,
            THEME_FOREGROUND, background, process->name);
  draw_status(columns->status, y, process->state, background);

  if (process->has_cpu_percent)
  {
    double cpu = process->cpu_percent;

    draw_progress(columns->cpu, y, CPU_BAR, cpu / 100.0, level_color(cpu),
                  background);
    snprintf(text, sizeof(text), "%5.1f%%", cpu);
    draw_text(columns->cpu + CPU_BAR + 1, y, 6, THEME_FOREGROUND, background,
              text);
  }
  else
  {
    draw_text(columns->cpu + CPU_BAR + 5, y, 1, THEME_DIM, background,
              "\u2014");
  }

  if (process->has_usage)
  {
    char memory[16];

    format_bytes(process->memory_bytes, memory, sizeof(memory));
    snprintf(text, sizeof(text), "%8s", memory);
    draw_text(columns->memory, y, 8, THEME_MUTED, background, text);
  }
  else
  {
    draw_text(columns->memory + 7, y, 1, THEME_DIM, background, "\u2014");
  }
}

static int table_rows(int height)
{
  return height - TABLE_Y - 5;
}

static void draw_table(ViewState *state, int width, int height)
{
  int table_height = height - TABLE_Y - 1;
  int rows = table_rows(height);
  Columns columns = table_columns(width);

  draw_card(2, TABLE_Y, width - 4, table_height, NULL);
  draw_table_header(state, &columns, TABLE_Y + 1);
  draw_hline(3, TABLE_Y + 2, width - 6, THEME_BORDER, THEME_BACKGROUND);

  if (state->loading)
  {
    for (int row = 0; row < rows; row++)
    {
      int y = TABLE_Y + 3 + row;

      draw_skeleton(columns.pid + 2, y, 5, state->frame - row,
                    THEME_BACKGROUND);
      draw_skeleton(columns.name, y, 10 + ((row * 7) % 14), state->frame - row,
                    THEME_BACKGROUND);
      draw_skeleton(columns.cpu, y, CPU_BAR + 7, state->frame - row,
                    THEME_BACKGROUND);
    }

    return;
  }

  const ProcessList *list = state->processes;

  if (state->selected < state->scroll)
  {
    state->scroll = state->selected;
  }

  if (state->selected >= state->scroll + rows)
  {
    state->scroll = state->selected - rows + 1;
  }

  for (int row = 0; row < rows; row++)
  {
    int index = state->scroll + row;

    if (index >= list->count)
    {
      break;
    }

    draw_row(&list->items[index], &columns, TABLE_Y + 3 + row,
             index == state->selected);
  }
}

static void draw_footer(const ViewState *state, int width, int height)
{
  int y = height - 1;
  int x = 2;

  x += draw_key_hint(x, y, "\u2191\u2193", "move");
  x += draw_key_hint(x, y, "s", "sort");
  x += draw_key_hint(x, y, "p", "pause");
  x += draw_key_hint(x, y, "x", "terminate");
  x += draw_key_hint(x, y, "X", "kill");
  x += draw_key_hint(x, y, "q", "quit");

  if (state->loading || state->processes->count == 0)
  {
    return;
  }

  char position[32];

  snprintf(position, sizeof(position), "%d / %d", state->selected + 1,
           state->processes->count);

  int position_x = width - 3 - draw_text_width(position);

  if (position_x >= x)
  {
    draw_text(position_x, y, 32, THEME_DIM, THEME_BACKGROUND, position);
  }
}

static void draw_dialog(const ViewDialog *dialog, int width, int height)
{
  int dialog_width = 58;
  int dialog_height = 9;
  int x = (width - dialog_width) / 2;
  int y = (height - dialog_height) / 2;
  int inner = dialog_width - 6;

  draw_box(x, y, dialog_width, dialog_height, THEME_DIM);
  draw_text(x + 3, y + 2, inner, THEME_FOREGROUND | DRAW_BOLD, THEME_BACKGROUND,
            dialog->title);
  draw_text(x + 3, y + 4, inner, THEME_MUTED, THEME_BACKGROUND,
            dialog->message);
  draw_text(x + 3, y + 5, inner, THEME_SUBTLE, THEME_BACKGROUND,
            dialog->detail);

  char confirm[32];

  snprintf(confirm, sizeof(confirm), "y %s", dialog->confirm);

  const char *cancel = "n Cancel";
  int confirm_x = x + dialog_width - 3 - (draw_text_width(confirm) + 2);
  int cancel_x = confirm_x - 2 - (draw_text_width(cancel) + 2);

  draw_badge(cancel_x, y + 7, cancel, THEME_FOREGROUND, THEME_SURFACE);
  draw_badge(confirm_x, y + 7, confirm, THEME_BACKGROUND | DRAW_BOLD,
             THEME_RED);
}

static void draw_too_small(int width, int height)
{
  char message[64];

  snprintf(message, sizeof(message), "Enlarge the terminal to %d\u00D7%d",
           MIN_WIDTH, MIN_HEIGHT);

  int x = (width - draw_text_width(message)) / 2;

  draw_text(x > 0 ? x : 0, height / 2, width, THEME_MUTED, THEME_BACKGROUND,
            message);
}

void view_draw(ViewState *state)
{
  int width = draw_width();
  int height = draw_height();

  draw_clear(THEME_BACKGROUND);

  if (width < MIN_WIDTH || height < MIN_HEIGHT)
  {
    draw_too_small(width, height);
    draw_present();
    return;
  }

  int card_width = (width - 6) / 3;
  int memory_x = 3 + card_width;
  int tasks_x = 4 + (2 * card_width);

  draw_header(state, width);
  draw_cpu_card(state, 2, card_width);
  draw_memory_card(state, memory_x, card_width);
  draw_tasks_card(state, tasks_x, width - 2 - tasks_x);
  draw_table(state, width, height);
  draw_footer(state, width, height);

  if (state->dialog.open)
  {
    draw_dim(THEME_OVERLAY);
    draw_dialog(&state->dialog, width, height);
  }

  draw_present();
}

int view_page_size(void)
{
  int rows = table_rows(draw_height());

  return rows > 1 ? rows : 1;
}
