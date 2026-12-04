#include "terminal.h"
#include "framebuffer.h"
#include "input.h"

#define LINE_SIZE 128
#define PROMPT "myos> "

struct command {
    const char *name;
    void (*function)(char *args);
};

static int str_equal(const char *a, const char *b)
{
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

static void cmd_echo(char *args)
{
    fb_print(args);
    fb_putc('\n');
}

static void cmd_clear(__attribute__((unused)) char *args)
{
    fb_clear();
}

static void cmd_version(__attribute__((unused)) char *args)
{
    fb_print("myos version 0.1\n");
}

static void cmd_help(char *args);

static const struct command commands[] = {
    { "echo",    cmd_echo    },
    { "clear",   cmd_clear   },
    { "version", cmd_version },
    { "help",    cmd_help    },
};

#define COMMAND_COUNT (sizeof(commands) / sizeof(commands[0]))

static void cmd_help(__attribute__((unused)) char *args)
{
    unsigned int i;

    fb_print("Commands:\n");
    for (i = 0; i < COMMAND_COUNT; i++) {
        fb_print("  ");
        fb_print(commands[i].name);
        fb_putc('\n');
    }
}

static void run_line(char *line)
{
    char *name;
    char *args;
    unsigned int i;

    while (*line == ' ') {
        line++;
    }
    if (*line == '\0') {
        return;
    }

    name = line;
    while (*line && *line != ' ') {
        line++;
    }
    if (*line == ' ') {
        *line = '\0';
        line++;
        while (*line == ' ') {
            line++;
        }
    }
    args = line;

    for (i = 0; i < COMMAND_COUNT; i++) {
        if (str_equal(name, commands[i].name)) {
            commands[i].function(args);
            return;
        }
    }
    fb_print("unknown command: ");
    fb_print(name);
    fb_putc('\n');
}

void terminal_run(void)
{
    char line[LINE_SIZE];

    for (;;) {
        fb_print(PROMPT);
        readline(line, LINE_SIZE);
        run_line(line);
    }
}
