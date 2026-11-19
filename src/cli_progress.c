#define _POSIX_C_SOURCE 200809L
#include "cli_internal.h"
#include "progress.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#include <sys/ioctl.h>
#endif

/* CLI-only presentation. Codecs report work without knowing about terminals. */
static int display_mode = 1;
static int active, terminal, line_visible;
static double started, stage_started, last_render;
static uint64_t stage_initial, last_completed, last_total;
static char previous_stage[80];

static double monotonic_seconds(void)
{
#ifdef _WIN32
    LARGE_INTEGER counter, frequency;
    QueryPerformanceCounter(&counter);
    QueryPerformanceFrequency(&frequency);
    return (double)counter.QuadPart / (double)frequency.QuadPart;
#else
    struct timespec value;
    clock_gettime(CLOCK_MONOTONIC, &value);
    return (double)value.tv_sec + (double)value.tv_nsec / 1e9;
#endif
}

void uha_cli_progress_set_display_mode(int mode)
{
    display_mode = mode;
}

void uha_cli_progress_break_line(void)
{
    if (line_visible) {
        putchar('\n');
        fflush(stdout);
        line_visible = 0;
    }
}

double uha_cli_progress_elapsed(void)
{
    return active ? monotonic_seconds() - started : 0.0;
}

static void format_duration(char *buffer, size_t size, double seconds)
{
    uint64_t whole = (uint64_t)(seconds > 0.0 ? seconds : 0.0);
    snprintf(buffer, size, "%" PRIu64 ":%02" PRIu64, whole / 60, whole % 60);
}

static void render_progress(const char *stage, uint64_t completed, uint64_t total,
                            uint64_t packed, int files)
{
    double now, phase_seconds, rate;
    int changed, finished;
    char line[512], elapsed[40], eta[64] = "", size_text[160], packed_text[96] = "";
    if (!active || display_mode == 0)
        return;
    now = monotonic_seconds();
    changed = strcmp(stage, previous_stage) != 0 || completed < last_completed || total != last_total;
    if (changed) {
        snprintf(previous_stage, sizeof(previous_stage), "%s", stage);
        stage_started = now;
        stage_initial = completed;
    }
    finished = total > 0 && completed >= total && last_completed < total;
    last_completed = completed;
    last_total = total;
    if (!changed && !finished && now - last_render < (terminal ? 0.15 : 1.0))
        return;
    last_render = now;
    phase_seconds = now - stage_started;
    rate = phase_seconds > 0.0 ? (double)(completed - stage_initial) / phase_seconds : 0.0;
    format_duration(elapsed, sizeof(elapsed), now - started);
    if (total > completed && rate > 0.0) {
        char duration[40];
        format_duration(duration, sizeof(duration), (double)(total - completed) / rate);
        snprintf(eta, sizeof(eta), " | ETA %s", duration);
    }
    if (files == 2) {
        snprintf(size_text, sizeof(size_text), "%" PRIu64 "/%" PRIu64 " entries", completed, total);
    } else if (files) {
        snprintf(size_text, sizeof(size_text), "%" PRIu64 "/%" PRIu64 " files | %.1f MiB",
                 completed, total, (double)packed / 1048576.0);
    } else if (total > 0) {
        double percentage = 100.0 * (double)completed / (double)total;
        if (percentage > 100.0) percentage = 100.0;
        snprintf(size_text, sizeof(size_text), "%5.1f%% | %.1f/%.1f MiB | %.2f MiB/s",
                 percentage, (double)completed / 1048576.0, (double)total / 1048576.0,
                 rate / 1048576.0);
        if (packed != UHA_PROGRESS_SIZE_UNKNOWN && display_mode >= 2)
            snprintf(packed_text, sizeof(packed_text), " | %.1f MiB packed", (double)packed / 1048576.0);
    } else {
        snprintf(size_text, sizeof(size_text), "working");
    }
    snprintf(line, sizeof(line), "%s %s | %s elapsed%s%s", stage, size_text, elapsed, eta, packed_text);
    if (terminal) {
        size_t width = strlen(line);
#ifndef _WIN32
        struct winsize dimensions;
        if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &dimensions) == 0 && dimensions.ws_col > 1 &&
            width >= dimensions.ws_col)
            width = dimensions.ws_col - 1;
#endif
        /* Clear only the active progress line; ordinary messages end it first. */
        printf("\r%.*s", (int)width, line);
#ifdef _WIN32
        printf("                    \r%.*s", (int)width, line);
#else
        fputs("\033[K", stdout);
#endif
        line_visible = 1;
    } else {
        puts(line);
    }
    fflush(stdout);
}

static void codec_progress(const char *stage, uint64_t completed, uint64_t total,
                           uint64_t packed, void *context)
{
    (void)context;
    render_progress(stage, completed, total, packed, 0);
}

void uha_cli_progress_begin(void)
{
    started = monotonic_seconds();
    stage_started = started;
    last_render = 0.0;
    last_completed = last_total = stage_initial = 0;
    previous_stage[0] = '\0';
    active = 1;
#ifdef _WIN32
    terminal = _isatty(_fileno(stdout));
#else
    terminal = isatty(STDOUT_FILENO);
#endif
    uha_progress_set_callback(codec_progress, NULL);
}

void uha_cli_progress_reading(uint64_t completed, uint64_t total, uint64_t bytes)
{
    render_progress("Reading files", completed, total, bytes, 1);
}

void uha_cli_progress_entries(const char *stage, uint64_t completed, uint64_t total)
{
    render_progress(stage, completed, total, 0, 2);
}

void uha_cli_progress_finish(void)
{
    uha_progress_set_callback(NULL, NULL);
    uha_cli_progress_break_line();
    active = 0;
}
