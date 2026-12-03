/*
 * lbf - the Larafrick Brainf*ck interpreter.
 *
 * This is the "PHP binary" of Larafrick. Everything else in a Larafrick
 * app is Brainf*ck. Build it once:
 *
 *     cc -O2 -o lbf framework/lbf.c
 *
 * Usage:
 *
 *     lbf [-c cells] [-s] program.bf            input comes from stdin
 *     lbf [-c cells] [-s] program.bf word...    input is "word word...\n"
 *     lbf [-c cells] -S host:port program.bf    a development web server
 *
 * The rules that Larafrick programs rely on:
 *
 *   - The tape has 65,536 cells (change it with -c).
 *   - Each cell holds 8 bits and wraps: 255 + 1 = 0 and 0 - 1 = 255.
 *   - The pointer starts on cell 0. Moving off either end is an error.
 *   - At end of input, `,` stores 0.
 *   - Every character except + - < > [ ] . , is a comment.
 *
 * With -S, lbf listens on host:port. For each connection it forks, reads
 * the program file again (so a new build takes effect at once), and runs
 * it with the connection as stdin and stdout. lbf knows nothing about
 * HTTP; the program reads the request and writes the response. Each
 * connection gets one log line on stderr.
 *
 * lbf folds runs of + - < > into single steps, [-] into a clear, and
 * "move loops" like [->>+<<] into multiply steps. That is why long
 * pointer moves are cheap.
 *
 * Exit codes: 0 ok, 1 usage or I/O error, 2 unmatched bracket,
 *             3 pointer moved off the tape.
 */
#define _POSIX_C_SOURCE 200809L
#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

enum { OP_ADD, OP_MOVE, OP_OUT, OP_IN, OP_OPEN, OP_CLOSE, OP_CLEAR, OP_MUL, OP_SCAN, OP_END };

typedef struct {
    int op;
    long arg;
    long arg2;
} ins_t;

typedef struct {
    ins_t *code;
    long length;
} prog_t;

#define MAX_TARGETS 64

/* Input and output go through these, so the server can log a request. */
static const char *words_input = NULL;
static size_t words_pos = 0;
static char first_in[256], first_out[64];
static size_t first_in_len = 0, first_out_len = 0;
static int logging = 0;

static int next_byte(void)
{
    int ch;
    if (words_input) {
        ch = words_input[words_pos] ? (unsigned char)words_input[words_pos++] : EOF;
    } else {
        ch = getchar();
    }
    if (logging && ch != EOF && first_in_len < sizeof first_in - 1 && !memchr(first_in, '\n', first_in_len))
        first_in[first_in_len++] = (char)ch;
    return ch;
}

static void put_byte(int ch)
{
    if (logging && first_out_len < sizeof first_out - 1) first_out[first_out_len++] = (char)ch;
    putchar(ch);
}

/*
 * prog[open] is a [ and prog[open+1 .. *n-1] is its body. When the body
 * is a move loop, replace the whole loop with OP_MUL steps and a clear.
 */
static int fold_move_loop(ins_t *prog, long open, long *n)
{
    long offsets[MAX_TARGETS], deltas[MAX_TARGETS];
    int count = 0;
    long offset = 0, self = 0;
    for (long i = open + 1; i < *n; i++) {
        if (prog[i].op == OP_MOVE) {
            offset += prog[i].arg;
        } else if (prog[i].op == OP_ADD) {
            if (offset == 0) {
                self += prog[i].arg;
                continue;
            }
            int k = 0;
            while (k < count && offsets[k] != offset) k++;
            if (k == count) {
                if (count == MAX_TARGETS) return 0;
                offsets[count] = offset;
                deltas[count++] = 0;
            }
            deltas[k] += prog[i].arg;
        } else {
            return 0;
        }
    }
    if (offset != 0 || self % 256 != 255) return 0;
    *n = open;
    for (int k = 0; k < count; k++)
        if (deltas[k] % 256) prog[(*n)++] = (ins_t){OP_MUL, offsets[k], deltas[k] % 256};
    prog[(*n)++] = (ins_t){OP_CLEAR, 0, 0};
    return 1;
}

static char *slurp(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    if (!f) {
        perror(path);
        return NULL;
    }
    size_t cap = 1 << 16, n = 0;
    char *buf = malloc(cap);
    size_t got;
    while (buf && (got = fread(buf + n, 1, cap - n, f)) > 0) {
        n += got;
        if (n == cap) {
            cap *= 2;
            buf = realloc(buf, cap);
        }
    }
    fclose(f);
    *len = n;
    return buf;
}

static int is_cmd(char c)
{
    return c == '+' || c == '-' || c == '<' || c == '>' || c == '[' || c == ']' || c == '.' || c == ',';
}

/* Read and compile a program. Returns 0, or an exit code. */
static int compile(const char *path, prog_t *out)
{
    size_t len;
    char *src = slurp(path, &len);
    if (!src) return 1;

    size_t m = 0;
    for (size_t i = 0; i < len; i++)
        if (is_cmd(src[i])) src[m++] = src[i];
    len = m;

    ins_t *prog = malloc(sizeof(ins_t) * (len + 1));
    long *stack = malloc(sizeof(long) * (len + 1));
    long n = 0, sp = 0;

    for (size_t i = 0; i < len; i++) {
        char c = src[i];
        if (c == '+' || c == '-') {
            long v = 0;
            while (i < len && (src[i] == '+' || src[i] == '-')) v += src[i++] == '+' ? 1 : -1;
            i--;
            v = ((v % 256) + 256) % 256;
            if (v) prog[n++] = (ins_t){OP_ADD, v, 0};
        } else if (c == '<' || c == '>') {
            long v = 0;
            while (i < len && (src[i] == '<' || src[i] == '>')) v += src[i++] == '>' ? 1 : -1;
            i--;
            if (v) prog[n++] = (ins_t){OP_MOVE, v, 0};
        } else if (c == '.') {
            prog[n++] = (ins_t){OP_OUT, 0, 0};
        } else if (c == ',') {
            prog[n++] = (ins_t){OP_IN, 0, 0};
        } else if (c == '[') {
            if (i + 2 < len && (src[i + 1] == '-' || src[i + 1] == '+') && src[i + 2] == ']') {
                prog[n++] = (ins_t){OP_CLEAR, 0, 0};
                i += 2;
            } else {
                stack[sp++] = n;
                prog[n++] = (ins_t){OP_OPEN, 0, 0};
            }
        } else if (c == ']') {
            if (sp == 0) {
                fprintf(stderr, "lbf: unmatched ] in %s\n", path);
                free(src), free(prog), free(stack);
                return 2;
            }
            long open = stack[--sp];
            if (fold_move_loop(prog, open, &n)) continue;
            if (n == open + 2 && prog[open + 1].op == OP_MOVE) {
                /* [>>>>] and friends: a scan for a zero cell. */
                prog[open] = (ins_t){OP_SCAN, prog[open + 1].arg, 0};
                n = open + 1;
                continue;
            }
            prog[open].arg = n;
            prog[n++] = (ins_t){OP_CLOSE, open, 0};
        }
    }
    free(src);
    free(stack);
    if (sp != 0) {
        fprintf(stderr, "lbf: unmatched [ in %s\n", path);
        free(prog);
        return 2;
    }
    prog[n++] = (ins_t){OP_END, 0, 0};
    out->code = prog;
    out->length = n;
    return 0;
}

static int off_tape(long p)
{
    fflush(stdout);
    fprintf(stderr, "lbf: pointer moved off the tape (to cell %ld)\n", p);
    return 3;
}

static int run(const prog_t *program, long cells, int stats)
{
    const ins_t *prog = program->code;
    unsigned char *tape = calloc((size_t)cells, 1);
    long p = 0;
    unsigned long long steps = 0;

    for (long pc = 0;; pc++) {
        ins_t in = prog[pc];
        steps++;
        switch (in.op) {
        case OP_ADD:
            tape[p] = (unsigned char)(tape[p] + in.arg);
            break;
        case OP_MOVE:
            p += in.arg;
            if (p < 0 || p >= cells) return off_tape(p);
            break;
        case OP_OUT:
            put_byte(tape[p]);
            break;
        case OP_IN: {
            int ch = next_byte();
            tape[p] = ch == EOF ? 0 : (unsigned char)ch;
            break;
        }
        case OP_OPEN:
            if (!tape[p]) pc = in.arg;
            break;
        case OP_CLOSE:
            if (tape[p]) pc = in.arg;
            break;
        case OP_CLEAR:
            tape[p] = 0;
            break;
        case OP_MUL:
            if (tape[p]) {
                long q = p + in.arg;
                if (q < 0 || q >= cells) return off_tape(q);
                tape[q] = (unsigned char)(tape[q] + tape[p] * in.arg2);
            }
            break;
        case OP_SCAN:
            while (tape[p]) {
                p += in.arg;
                if (p < 0 || p >= cells) return off_tape(p);
            }
            break;
        case OP_END:
            fflush(stdout);
            if (stats) fprintf(stderr, "lbf: %llu steps\n", steps);
            free(tape);
            return 0;
        }
    }
}

/* ------------------------------------------------------------------ */
/* The development server                                              */

static void log_request(double ms)
{
    char line[96] = "", status[8] = "---";
    size_t i = 0;
    while (i < first_in_len && i < 90 && first_in[i] != '\r' && first_in[i] != '\n') {
        char c = first_in[i];
        line[i++] = (c >= 32 && c < 127) ? c : '?';
    }
    line[i] = 0;
    /* Drop the " HTTP/1.1" at the end of the request line. */
    char *version = strstr(line, " HTTP/");
    if (version) *version = 0;
    if (first_out_len >= 12 && memcmp(first_out, "HTTP/1.1 ", 9) == 0) {
        memcpy(status, first_out + 9, 3);
        status[3] = 0;
    }
    char stamp[32];
    time_t now = time(NULL);
    strftime(stamp, sizeof stamp, "%Y-%m-%d %H:%M:%S", localtime(&now));
    int width = 60 - (int)strlen(line);
    if (width < 1) width = 1;
    fprintf(stderr, "  %s %s %.*s %.1fms %s\n", stamp, line[0] ? line : "(no request)", width,
            "............................................................", ms, status);
}

static void serve_one(int fd, const char *path, long cells)
{
    struct timeval timeout = {10, 0};
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof timeout);
    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    dup2(fd, 0);
    dup2(fd, 1);
    logging = 1;
    prog_t program;
    int rc = compile(path, &program);
    if (rc == 0) {
        rc = run(&program, cells, 0);
    } else {
        fputs("HTTP/1.1 500 Internal Server Error\r\nContent-Type: text/plain\r\nConnection: close\r\n\r\n"
              "lbf could not load the program. Run the build again.\n",
              stdout);
    }
    fflush(stdout);
    clock_gettime(CLOCK_MONOTONIC, &t1);
    /* Say "no more data", then read what the client still sends, so that
       closing the socket does not reset the connection. */
    shutdown(fd, SHUT_WR);
    struct timeval drain = {1, 0};
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &drain, sizeof drain);
    char sink[4096];
    while (read(fd, sink, sizeof sink) > 0) {
    }
    close(fd);
    log_request((t1.tv_sec - t0.tv_sec) * 1e3 + (t1.tv_nsec - t0.tv_nsec) / 1e6);
    if (rc) fprintf(stderr, "  lbf stopped with exit code %d\n", rc);
    _exit(rc);
}

static int serve(const char *address, const char *path, long cells)
{
    char host[256];
    const char *colon = strrchr(address, ':');
    if (!colon || colon == address || (size_t)(colon - address) >= sizeof host || !colon[1]) {
        fprintf(stderr, "lbf: -S needs host:port, like 127.0.0.1:8000\n");
        return 1;
    }
    memcpy(host, address, (size_t)(colon - address));
    host[colon - address] = 0;

    struct addrinfo hints = {0}, *res;
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;
    int err = getaddrinfo(host, colon + 1, &hints, &res);
    if (err) {
        fprintf(stderr, "lbf: cannot use %s: %s\n", address, gai_strerror(err));
        return 1;
    }
    int listener = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    int yes = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
    if (listener < 0 || bind(listener, res->ai_addr, res->ai_addrlen) < 0 || listen(listener, 64) < 0) {
        fprintf(stderr, "lbf: cannot listen on %s: %s\n", address, strerror(errno));
        return 1;
    }
    freeaddrinfo(res);
    signal(SIGCHLD, SIG_IGN); /* children clean up after themselves */
    fprintf(stderr, "\n  Larafrick development server started: http://%s\n  Press Ctrl+C to stop.\n\n", address);
    for (;;) {
        int fd = accept(listener, NULL, NULL);
        if (fd < 0) {
            if (errno == EINTR) continue;
            perror("lbf: accept");
            continue;
        }
        pid_t pid = fork();
        if (pid == 0) {
            close(listener);
            serve_one(fd, path, cells);
        }
        close(fd);
    }
}

/* ------------------------------------------------------------------ */

static int usage(void)
{
    fprintf(stderr,
            "usage: lbf [-c cells] [-s] program.bf [word...]\n"
            "       lbf [-c cells] -S host:port program.bf\n");
    return 1;
}

int main(int argc, char **argv)
{
    long cells = 65536;
    int stats = 0, i = 1;
    const char *address = NULL;

    for (; i < argc && argv[i][0] == '-' && argv[i][1]; i++) {
        if (strcmp(argv[i], "-c") == 0 && i + 1 < argc) {
            cells = strtol(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "-s") == 0) {
            stats = 1;
        } else if (strcmp(argv[i], "-S") == 0 && i + 1 < argc) {
            address = argv[++i];
        } else {
            return usage();
        }
    }
    if (i >= argc || cells <= 0) return usage();
    const char *path = argv[i++];

    if (address) {
        if (i < argc) return usage();
        return serve(address, path, cells);
    }

    /* Extra words become the input, like a command line. */
    if (i < argc) {
        size_t total = 1;
        for (int k = i; k < argc; k++) total += strlen(argv[k]) + 1;
        char *buf = malloc(total + 1), *w = buf;
        for (int k = i; k < argc; k++) {
            if (k > i) *w++ = ' ';
            size_t l = strlen(argv[k]);
            memcpy(w, argv[k], l);
            w += l;
        }
        *w++ = '\n';
        *w = 0;
        words_input = buf;
    }

    static char outbuf[1 << 16];
    setvbuf(stdout, outbuf, _IOFBF, sizeof outbuf);
    prog_t program;
    int rc = compile(path, &program);
    if (rc) return rc;
    return run(&program, cells, stats);
}
