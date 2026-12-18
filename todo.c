/* todo - tiny to-do list in C. Help: todo man
 * Build: cc -O2 -Wall -Wextra -o todo todo.c
 */
#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static const char *R = "", *G = "", *Y = "", *B = "", *M = "", *C = "",
                  *H = "", *D = "", *N = "";
static const char *path;
static char **t;          /* task lines, each "0|text" or "1|text" */
static size_t nt;

static void die(const char *msg, const char *arg)
{
    fflush(stdout);
    fprintf(stderr, "%s%s%s%s\n", R, msg, arg ? arg : "", N);
    exit(1);
}

static void *xrealloc(void *p, size_t n)
{
    p = realloc(p, n);
    if (!p) die("Out of memory", NULL);
    return p;
}

static char *xstrdup(const char *s)
{
    char *p = strdup(s);
    if (!p) die("Out of memory", NULL);
    return p;
}

static void push(char ***arr, size_t *n, size_t *cap, char *s)
{
    if (*n == *cap) {
        *cap = *cap ? *cap * 2 : 16;
        *arr = xrealloc(*arr, *cap * sizeof **arr);
    }
    (*arr)[(*n)++] = s;
}

/* text part of a stored line ("0|text") */
static const char *body(const char *line)
{
    return strlen(line) >= 2 ? line + 2 : "";
}

static void load(void)
{
    struct stat st;
    FILE *fp;
    char *line = NULL;
    size_t cap = 0, tcap = 0;
    ssize_t len;

    nt = 0;
    if (stat(path, &st) != 0) return;               /* no file yet */
    if (!S_ISREG(st.st_mode) || !(fp = fopen(path, "r")))
        die("Cannot read ", path);
    while ((len = getline(&line, &cap, fp)) >= 0) {
        if (len > 0 && line[len - 1] == '\n') line[--len] = '\0';
        push(&t, &nt, &tcap, xstrdup(line));
    }
    free(line);
    fclose(fp);
}

static void save(void)
{
    FILE *fp = fopen(path, "w");
    size_t i;
    if (!fp) die("Cannot save ", path);
    for (i = 0; i < nt; i++)
        if (t[i] && (fputs(t[i], fp) == EOF || fputc('\n', fp) == EOF)) {
            fclose(fp);
            die("Cannot save ", path);
        }
    if (fclose(fp) != 0) die("Cannot save ", path);
}

/* parse 1-9 digits, first one non-zero; advances *s */
static int number(const char **s, unsigned long *v)
{
    const char *p = *s;
    unsigned long x = 0;
    int d = 0;
    if (*p < '1' || *p > '9') return 0;
    while (isdigit((unsigned char)*p) && d < 9) {
        x = x * 10 + (unsigned long)(*p - '0');
        p++;
        d++;
    }
    if (isdigit((unsigned char)*p)) return 0;        /* too long */
    *v = x;
    *s = p;
    return 1;
}

/* mark tasks named by args like: 2 4,6 8-10. Returns calloc'ed flags[nt]. */
static unsigned char *pick(int argc, char **argv)
{
    unsigned char *sel = calloc(nt ? nt : 1, 1);
    int a, any = 0;
    if (!sel) die("Out of memory", NULL);

    for (a = 0; a < argc; a++) {
        char *copy = xstrdup(argv[a]), *save_ptr, *tok;
        for (tok = strtok_r(copy, ", \t\n", &save_ptr); tok;
             tok = strtok_r(NULL, ", \t\n", &save_ptr)) {
            const char *p = tok;
            unsigned long x, y, n;
            if (!number(&p, &x)) die("Invalid task number: ", tok);
            y = x;
            if (*p == '-') {
                p++;
                if (!number(&p, &y)) die("Invalid task number: ", tok);
            }
            if (*p || x > y || y > nt) die("Invalid task number: ", tok);
            for (n = x; n <= y; n++) sel[n - 1] = 1;
            any = 1;
        }
        free(copy);
    }
    if (!any) die("Give at least one task number", NULL);
    return sel;
}

static void list(void)
{
    size_t i, done = 0;
    if (!nt) {
        printf("%sNo tasks. Add one: %stodo add <task>%s\n", Y, C, N);
        return;
    }
    printf("%s%s TO-DO %s\n", H, M, N);
    for (i = 0; i < nt; i++) {
        if (t[i][0] == '1') {
            printf("%s%3zu %s[x] %s%s%s\n", C, i + 1, G, D, body(t[i]), N);
            done++;
        } else {
            printf("%s%3zu %s[ ] %s%s%s%s\n", C, i + 1, Y, N, H, body(t[i]), N);
        }
    }
    printf("%s%zu done%s | %s%zu left%s\n", G, done, N, Y, nt - done, N);
}

static void add(int argc, char **argv)
{
    size_t len = 1, i, n = 0, cap = 0;
    char *all, *save_ptr, *tok, **added = NULL;
    FILE *fp;
    int a;

    for (a = 0; a < argc; a++) len += strlen(argv[a]) + 1;
    all = xrealloc(NULL, len);
    all[0] = '\0';
    for (a = 0; a < argc; a++) {                    /* join with spaces */
        if (a) strcat(all, " ");
        strcat(all, argv[a]);
    }

    for (tok = strtok_r(all, ",\r\n", &save_ptr); tok;
         tok = strtok_r(NULL, ",\r\n", &save_ptr)) {
        char *end;
        while (*tok && isspace((unsigned char)*tok)) tok++;
        end = tok + strlen(tok);
        while (end > tok && isspace((unsigned char)end[-1])) end--;
        *end = '\0';
        if (*tok) push(&added, &n, &cap, tok);
    }
    if (!n) die("Task cannot be empty", NULL);

    if (!(fp = fopen(path, "a"))) die("Cannot save ", path);
    for (i = 0; i < n; i++) fprintf(fp, "0|%s\n", added[i]);
    if (fclose(fp) != 0) die("Cannot save ", path);

    for (i = 0; i < n; i++) printf("%s+ Added:%s %s\n", G, N, added[i]);
    free(added);
    free(all);
}

static void toggle(int argc, char **argv)
{
    size_t i;
    unsigned char *sel;
    load();
    sel = pick(argc, argv);
    for (i = 0; i < nt; i++) {
        char *nl;
        const char *txt;
        if (!sel[i]) continue;
        txt = body(t[i]);
        nl = xrealloc(NULL, strlen(txt) + 3);
        if (t[i][0] == '1') {
            sprintf(nl, "0|%s", txt);
            printf("%s[ ] Reopened:%s %s\n", Y, N, txt);
        } else {
            sprintf(nl, "1|%s", txt);
            printf("%s[x] Done:%s %s\n", G, N, txt);
        }
        free(t[i]);
        t[i] = nl;
    }
    save();
    free(sel);
}

static void removal(int argc, char **argv)
{
    size_t i, k = 0;
    unsigned char *sel;
    load();
    sel = pick(argc, argv);
    for (i = 0; i < nt; i++) {
        if (sel[i]) {
            printf("%s- Deleted:%s %s\n", R, N, body(t[i]));
            free(t[i]);
        } else {
            t[k++] = t[i];
        }
    }
    nt = k;
    save();
    free(sel);
}

static void usage(FILE *out)
{
    fprintf(out,
        "%s%susage:%s todo <command>\n"
        "  %sls%s                      list tasks (default)\n"
        "  %sadd%s <task>[, ...]       add tasks\n"
        "  %sdo%s  <n>...              check or uncheck (2, 1,3 or 4-6)\n"
        "  %srm%s  <n>...              delete\n"
        "  %sman%s                     full manual\n",
        H, M, N, B, N, G, N, Y, N, R, N, C, N);
}

static void manual(void)
{
    printf(
        "%s%sTODO MANUAL%s\n\n"
        "%sCOMMANDS%s\n"
        "  %stodo%s or %stodo ls%s          list tasks with their numbers\n"
        "  %stodo add%s <task>[, ...]   add tasks; a comma starts a new one\n"
        "  %stodo do%s <n>...           check or uncheck tasks\n"
        "  %stodo rm%s <n>...           delete tasks (no undo)\n"
        "  %stodo man%s                 this manual\n\n"
        "%sTASK NUMBERS%s\n"
        "  One (2), several (1 3 or 1,3) or a range (4-6).\n"
        "  If any number is wrong, nothing changes.\n"
        "  Numbers shift after deleting, so list again first.\n\n"
        "%sEXAMPLES%s\n"
        "  todo add buy milk, call mom\n"
        "  todo add \"don't forget (urgent)\"\n"
        "  todo do 1 3\n"
        "  todo rm 2 4-6\n\n"
        "%sQUOTING%s\n"
        "  Quote text with ' ( ) & ; | < > # or * in it.\n\n"
        "%sFILES AND SETTINGS%s\n"
        "  Tasks are saved in ~/.todo, one per line: 0|open, 1|done.\n"
        "  If you edit it by hand, end the last line with a newline.\n"
        "  TODO_FILE=path  use another file\n"
        "  NO_COLOR=1      turn colors off\n",
        H, M, N, H, N,
        B, N, B, N, G, N, Y, N, R, N, C, N,
        H, N, H, N, H, N, H, N);
}

int main(int argc, char **argv)
{
    const char *cmd = argc > 1 ? argv[1] : "ls";
    const char *env = getenv("TODO_FILE"), *nc = getenv("NO_COLOR");
    static char outbuf[1 << 16];

    if (isatty(1) && (!nc || !*nc)) {
        R = "\033[31m"; G = "\033[32m"; Y = "\033[33m"; B = "\033[34m";
        M = "\033[35m"; C = "\033[36m"; H = "\033[1m";  D = "\033[2m";
        N = "\033[0m";
    }
    setvbuf(stdout, outbuf, _IOFBF, sizeof outbuf);   /* one write */

    if (env && *env) {
        path = env;
    } else {
        const char *home = getenv("HOME");
        char *p;
        if (!home) home = "";
        p = xrealloc(NULL, strlen(home) + sizeof "/.todo");
        sprintf(p, "%s/.todo", home);
        path = p;
    }

    if (!strcmp(cmd, "ls"))       { load(); list(); }
    else if (!strcmp(cmd, "add")) add(argc - 2, argv + 2);
    else if (!strcmp(cmd, "do"))  toggle(argc - 2, argv + 2);
    else if (!strcmp(cmd, "rm"))  removal(argc - 2, argv + 2);
    else if (!strcmp(cmd, "man")) manual();
    else { usage(stderr); return 1; }

    return fflush(stdout) == 0 ? 0 : 1;
}
