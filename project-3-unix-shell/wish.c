#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define PROMPT "wish> "
#define WHITESPACE " \t\n\r\v\f"

/* Argumentit ja tiedostonimi viittaavat rivipuskuriin. */
struct command {
    char **argv;
    size_t argc;
    char *outfile;
    pid_t pid;
};

struct command_list {
    struct command *items;
    size_t count;
};

struct shell {
    char **dirs;
    size_t dir_count;
};

/* Virheilmoitus kootaan ennen kirjoittamista stderriin. */
static void report_to(int fd, const char *format, va_list args)
{
    char message[1024] = "wish: ";
    size_t used = strlen(message);

    int n = vsnprintf(message + used, sizeof(message) - used - 1, format, args);

    if (n > 0)
        used = strlen(message);
    message[used++] = '\n';

    size_t done = 0;
    while (done < used) {
        ssize_t written = write(fd, message + done, used - done);
        if (written < 0) {
            if (errno == EINTR)
                continue;
            return;
        }
        done += (size_t)written;
    }
}

__attribute__((format(printf, 1, 2)))
static void report(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    report_to(STDERR_FILENO, format, args);
    va_end(args);
}

__attribute__((format(printf, 2, 3)))
static void report_fd(int fd, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    report_to(fd, format, args);
    va_end(args);
}

static char **split_words(char *text, size_t *count)
{
    size_t capacity = 8;
    char **words = malloc(capacity * sizeof(*words));
    char *state = NULL;

    *count = 0;
    if (words == NULL)
        return NULL;

    for (char *word = strtok_r(text, WHITESPACE, &state); word != NULL;
         word = strtok_r(NULL, WHITESPACE, &state)) {

        if (*count + 1 == capacity) {
            char **bigger = realloc(words, 2 * capacity * sizeof(*words));
            if (bigger == NULL) {
                free(words);
                return NULL;
            }
            words = bigger;
            capacity *= 2;
        }
        words[(*count)++] = word;
    }
    words[*count] = NULL;
    return words;
}

static int parse_command(char *text, struct command *cmd)
{
    char *target = strchr(text, '>');

    memset(cmd, 0, sizeof(*cmd));
    if (target != NULL) {
        *target++ = '\0';
        if (strchr(target, '>') != NULL) {
            report("syntax error: more than one '>'");
            return -1;
        }
    }

    cmd->argv = split_words(text, &cmd->argc);
    if (cmd->argv == NULL) {
        report("out of memory");
        return -1;
    }
    if (target == NULL)
        return 0;

    size_t file_count;
    char **files = split_words(target, &file_count);
    if (files == NULL) {
        report("out of memory");
    } else if (cmd->argc == 0) {
        report("syntax error: missing command before '>'");
    } else if (file_count == 0) {
        report("syntax error: missing file name after '>'");
    } else if (file_count > 1) {
        report("syntax error: more than one file name after '>'");
    } else {
        cmd->outfile = files[0];
    }
    free(files);

    if (cmd->outfile == NULL) {
        free(cmd->argv);
        cmd->argv = NULL;
        return -1;
    }
    return 0;
}

static void free_commands(struct command_list *list)
{
    for (size_t i = 0; i < list->count; i++)
        free(list->items[i].argv);
    free(list->items);
    list->items = NULL;
    list->count = 0;
}

/* Koko rivin syntaksi tarkistetaan ennen komentojen suorittamista. */
static int parse_line(char *line, struct command_list *list)
{
    size_t capacity = 1;

    list->items = NULL;
    list->count = 0;
    for (const char *p = line; *p != '\0'; p++)
        if (*p == '&')
            capacity++;
    list->items = malloc(capacity * sizeof(*list->items));
    if (list->items == NULL) {
        report("out of memory");
        return -1;
    }

    char *part = line;
    while (part != NULL) {
        char *next = strchr(part, '&');
        if (next != NULL)
            *next++ = '\0';

        struct command *cmd = &list->items[list->count];
        if (parse_command(part, cmd) < 0) {
            free_commands(list);
            return -1;
        }
        if (cmd->argc > 0)
            list->count++;
        else
            free(cmd->argv);
        part = next;
    }
    return 0;
}

static void free_dirs(char **dirs, size_t count)
{
    for (size_t i = 0; i < count; i++)
        free(dirs[i]);
    free(dirs);
}

/* Vanha polku säilyy, jos uuden varaaminen epäonnistuu. */
static int set_path(struct shell *sh, char *const names[], size_t count)
{
    char **dirs = NULL;

    if (count > 0) {
        dirs = malloc(count * sizeof(*dirs));
        if (dirs == NULL) {
            report("out of memory");
            return -1;
        }
        for (size_t i = 0; i < count; i++) {

            dirs[i] = strdup(names[i]);
            if (dirs[i] == NULL) {
                free_dirs(dirs, i);
                report("out of memory");
                return -1;
            }
        }
    }
    free_dirs(sh->dirs, sh->dir_count);
    sh->dirs = dirs;
    sh->dir_count = count;
    return 0;
}

static char *find_program(const struct shell *sh, const char *name)
{
    if (sh->dir_count == 0) {
        report("search path is empty, cannot run: %.200s", name);
        return NULL;
    }
    for (size_t i = 0; i < sh->dir_count; i++) {
        size_t size = strlen(sh->dirs[i]) + strlen(name) + 2;
        char *file = malloc(size);
        struct stat info;

        if (file == NULL) {
            report("out of memory");
            return NULL;
        }
        snprintf(file, size, "%s/%s", sh->dirs[i], name);

        if (access(file, X_OK) == 0 && stat(file, &info) == 0 &&
            S_ISREG(info.st_mode))
            return file;
        free(file);
    }
    report("command not found: %.200s", name);
    return NULL;
}

/* Sisäiset komennot muuttavat pääprosessin tilaa. */
static int run_builtin(struct shell *sh, const struct command *cmd)
{
    const char *name = cmd->argv[0];
    int is_exit = strcmp(name, "exit") == 0;
    int is_cd = strcmp(name, "cd") == 0;
    int is_path = strcmp(name, "path") == 0;

    if (!is_exit && !is_cd && !is_path)
        return 0;

    if (cmd->outfile != NULL) {
        report("%s: redirection is not supported for built-in commands", name);
    } else if (is_exit) {
        if (cmd->argc != 1)
            report("exit: expected no arguments");
        else
            exit(0);
    } else if (is_cd) {
        if (cmd->argc != 2)
            report("cd: expected exactly one argument");
        else if (chdir(cmd->argv[1]) < 0)
            report("cd: cannot change directory to '%.200s': %s",
                   cmd->argv[1], strerror(errno));
    } else {
        set_path(sh, cmd->argv + 1, cmd->argc - 1);
    }
    return 1;
}

/* Lapsi tekee uudelleenohjauksen ja suorittaa ohjelman execv-kutsulla. */
static void run_child(const char *program, const struct command *cmd)
{
    int error_fd = STDERR_FILENO;

    if (cmd->outfile != NULL) {
        int fd = open(cmd->outfile, O_WRONLY | O_CREAT | O_TRUNC, 0666);
        if (fd < 0) {
            report("cannot open output file '%.200s': %s", cmd->outfile,
                   strerror(errno));
            _exit(1);
        }
        /* Alkuperäinen stderr säilytetään execv-virhettä varten. */
        error_fd = fcntl(STDERR_FILENO, F_DUPFD_CLOEXEC, STDERR_FILENO + 1);
        if (error_fd < 0) {
            report("cannot redirect output: %s", strerror(errno));
            _exit(1);
        }
        if (dup2(fd, STDOUT_FILENO) < 0 || dup2(fd, STDERR_FILENO) < 0) {
            report_fd(error_fd, "cannot redirect output: %s", strerror(errno));
            _exit(1);
        }
        if (fd > STDERR_FILENO)
            close(fd);
    }

    execv(program, cmd->argv);

    report_fd(error_fd, "cannot execute '%.200s': %s", program,
              strerror(errno));
    _exit(1);
}

static void start_program(const struct shell *sh, struct command *cmd)
{
    char *program = find_program(sh, cmd->argv[0]);

    if (program == NULL)
        return;

    pid_t pid = fork();
    if (pid == 0)
        run_child(program, cmd);
    if (pid < 0)
        report("cannot create process: %s", strerror(errno));
    else
        cmd->pid = pid;
    free(program);
}

/* Kaikki lapset käynnistetään ennen odottamista. */
static void run_line(struct shell *sh, struct command_list *list)
{
    for (size_t i = 0; i < list->count; i++)
        if (!run_builtin(sh, &list->items[i]))
            start_program(sh, &list->items[i]);

    for (size_t i = 0; i < list->count; i++) {
        pid_t result;

        if (list->items[i].pid == 0)
            continue;
        /* Signaalin keskeyttämä odotus aloitetaan uudelleen. */
        do {
            result = waitpid(list->items[i].pid, NULL, 0);
        } while (result < 0 && errno == EINTR);
        if (result < 0)
            report("cannot wait for process: %s", strerror(errno));
    }
}

static int run_shell(struct shell *sh, FILE *input, int interactive)
{
    char *line = NULL;
    size_t size = 0;
    int status = 0;

    for (;;) {
        if (interactive &&
            (fputs(PROMPT, stdout) == EOF || fflush(stdout) == EOF)) {
            report("cannot write prompt: %s", strerror(errno));
            status = 1;
            break;
        }

        errno = 0;
        ssize_t length = getline(&line, &size, input);
        if (length < 0) {

            if (!feof(input) || ferror(input)) {
                report("cannot read input: %s", strerror(errno));
                status = 1;
            }
            break;
        }

        if (memchr(line, '\0', (size_t)length) != NULL) {
            report("syntax error: null byte in input");
            continue;
        }

        struct command_list list;
        if (parse_line(line, &list) == 0) {
            run_line(sh, &list);
            free_commands(&list);
        }
    }
    free(line);
    return status;
}

/* Eräajotiedosto ei periydy lapsiprosesseille. */
static FILE *open_batch(const char *name)
{
    struct stat info;
    int fd = open(name, O_RDONLY | O_CLOEXEC);

    if (fd < 0)
        return NULL;
    if (fstat(fd, &info) == 0) {
        if (S_ISDIR(info.st_mode)) {
            errno = EISDIR;
        } else {
            FILE *file = fdopen(fd, "r");
            if (file != NULL)
                return file;
        }
    }
    int saved = errno;
    close(fd);
    errno = saved;
    return NULL;
}

int main(int argc, char *argv[])
{
    char *initial_path[] = { "/bin" };
    struct shell sh = { NULL, 0 };
    FILE *input = stdin;

    if (argc > 2) {
        report("usage: wish [batch-file]");
        return 1;
    }
    if (argc == 2) {
        input = open_batch(argv[1]);
        if (input == NULL) {
            report("cannot open batch file '%.200s': %s", argv[1],
                   strerror(errno));
            return 1;
        }
    }

    int status = 1;
    if (signal(SIGCHLD, SIG_DFL) == SIG_ERR)
        report("cannot set signal handling: %s", strerror(errno));
    else if (set_path(&sh, initial_path, 1) == 0)
        status = run_shell(&sh, input, argc == 1);

    free_dirs(sh.dirs, sh.dir_count);
    if (input != stdin)
        fclose(input);
    return status;
}
