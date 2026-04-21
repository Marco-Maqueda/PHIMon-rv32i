/*
 * log.h -- Simulation logger.
 * Output defaults to stdout. Call log_set_file() to redirect to a file.
 */

#ifndef LOG_H
#define LOG_H

#include <stdio.h>
#include <stdarg.h>

/* ANSI colour codes (ignored gracefully if file output is active) */
#define _COL_RESET  "\033[0m"
#define _COL_GREY   "\033[90m"
#define _COL_CYAN   "\033[36m"
#define _COL_YELLOW "\033[33m"
#define _COL_RED    "\033[31m"

typedef enum { LOG_TRACE, LOG_INFO, LOG_WARN, LOG_ERROR } LogLevel;

/* Global log destination — NULL means stdout */
static FILE *_log_dest = NULL;

static inline void log_set_file(FILE *f)  { _log_dest = f; }
static inline void log_set_stdout(void)   { _log_dest = NULL; }
static inline FILE *log_dest(void)        { return _log_dest ? _log_dest : stdout; }

static inline void sim_log(LogLevel level, const char *fmt, ...)
{
    FILE       *out = log_dest();
    int         use_color = (out == stdout);
    const char *color, *label;

    switch (level) {
    case LOG_TRACE: color = _COL_GREY;   label = "TRACE"; break;
    case LOG_INFO:  color = _COL_CYAN;   label = "INFO "; break;
    case LOG_WARN:  color = _COL_YELLOW; label = "WARN "; break;
    case LOG_ERROR: color = _COL_RED;    label = "ERROR"; break;
    default:        color = _COL_RESET;  label = "?????"; break;
    }

    if (use_color) fprintf(out, "%s", color);
    fprintf(out, "[%s]  ", label);

    va_list args;
    va_start(args, fmt);
    vfprintf(out, fmt, args);
    va_end(args);

    if (use_color) fprintf(out, "%s", _COL_RESET);
    fprintf(out, "\n");
    fflush(out);
}

#define LOG_TRACE(...) sim_log(LOG_TRACE, __VA_ARGS__)
#define LOG_INFO(...)  sim_log(LOG_INFO,  __VA_ARGS__)
#define LOG_WARN(...)  sim_log(LOG_WARN,  __VA_ARGS__)
#define LOG_ERROR(...) sim_log(LOG_ERROR, __VA_ARGS__)

#endif