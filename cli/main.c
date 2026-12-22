#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <getopt.h>
#include <limits.h>

#include "differentiator/differentiator.h"
#include "io.h"

typedef struct {
    const char* input;
    const char* expression;
    const char* output;
    const char* variable;
    DiffFormat  format;
    DiffDump    dump;
    bool        help;
} Options;

static const struct option kLongOptions[] = {
    {"input",  required_argument, NULL, 'i'},
    {"expr",   required_argument, NULL, 'e'},
    {"output", required_argument, NULL, 'o'},
    {"var",    required_argument, NULL, 'v'},
    {"latex",  no_argument,       NULL, 'l'},
    {"dump",   required_argument, NULL, 'd'},
    {"help",   no_argument,       NULL, 'h'},
    {NULL,     0,                 NULL,  0 }
};

static bool InitSignals(void);
static void PrintUsage(FILE* stream);
static bool ParseOptions(int argc, char* argv[], Options* options);
static void PrintDiffError(DiffError error);

int main(int argc, char* argv[]) {
    Options options = {.format = DIFF_FORMAT_TEXT, .dump = DIFF_DUMP_NONE};

    if (!ParseOptions(argc, argv, &options)) {
        PrintUsage(stderr);
        return 2;
    }

    if (options.help) {
        PrintUsage(stdout);
        return 0;
    }

    if (!InitSignals()) return 1;

    char buffer[MAX_FILE_SIZE + 1];
    if (options.expression == NULL) {
        if (!ReadExpression(options.input, buffer)) return 1;
        options.expression = buffer;
    }

    char* result = DiffExpressionWithDump(options.expression, options.variable,
                                          options.format, options.dump);
    if (result == NULL) {
        PrintDiffError(DiffGetLastError());
        return 1;
    }

    bool success = WriteResult(options.output, result);
    free(result);

    return success ? 0 : 1;
}

static bool InitSignals(void) {
    struct sigaction action = {.sa_handler = SIG_IGN, .sa_flags = 0};

    if (sigemptyset(&action.sa_mask) == -1) {
        perror("sigemptyset");
        return false;
    }

    // Report a broken output pipe through write() and errno.
    if (sigaction(SIGPIPE, &action, NULL) == -1) {
        perror("sigaction");
        return false;
    }

    return true;
}

static void PrintUsage(FILE* stream) {
    fprintf(stream, "Usage: diff [-i FILE | -e EXPR] [-o FILE] [-v NAME] [-l] [-d N]\n"
                    "  -i, --input FILE   Read from FILE (default: stdin until EOF)\n"
                    "  -e, --expr EXPR    Read EXPR from the command line\n"
                    "  -o, --output FILE  Write to FILE (default: stdout)\n"
                    "  -v, --var NAME     Differentiate with respect to NAME\n"
                    "  -l, --latex        Print LaTeX\n"
                    "  -d, --dump N       Debug only: 0 all, 1 original, "
                                         "2 differentiated, 3 optimized\n"
                    "  -h, --help         Show this help\n");
}

static bool ParseOptions(int argc, char* argv[], Options* options) {
    bool seen[UCHAR_MAX + 1] = {false};
    size_t option_count = 0;

    opterr = 0;

    while (true) {
        const char* arg = argv[optind];

        int index  = -1;
        int option = getopt_long(argc, argv, "+:i:e:o:v:ld:h", kLongOptions, &index);

        if (option == -1) break;
        if (option == ':') {
            fprintf(stderr, "Missing argument for %s\n", arg);
            return false;
        }
        if (option == '?') {
            fprintf(stderr, "Unknown option or unexpected argument: %s\n", arg);
            return false;
        }

        if (index >= 0 && strcspn(arg + 2, "=") != strlen(kLongOptions[index].name)) {
            fprintf(stderr, "Unknown option: %s\n", arg);
            return false;
        }

        if (seen[option]) {
            fprintf(stderr, "Repeated option: -%c\n", option);
            return false;
        }
        seen[option] = true;
        ++option_count;

        // A separate argument may be a misplaced flag. Allow negative expressions.
        if (   optarg != NULL && optarg == argv[optind - 1]
            && optarg[0] == '-' && optarg[1] != '\0'
            && (option != 'e' || optarg[1] == '-')) {
            fprintf(stderr, "Missing argument for -%c\n", option);
            return false;
        }

        if ((option == 'i' || option == 'o') && optarg[0] == '\0') {
            fprintf(stderr, "Empty file name for -%c\n", option);
            return false;
        }

        switch (option) {
        case 'i': options->input      = optarg;            break;
        case 'e': options->expression = optarg;            break;
        case 'o': options->output     = optarg;            break;
        case 'v': options->variable   = optarg;            break;
        case 'l': options->format     = DIFF_FORMAT_LATEX; break;
        case 'h': options->help       = true;              break;

        case 'd':
            if (optarg[0] < '0' || optarg[0] > '3' || optarg[1] != '\0') {
                fprintf(stderr, "Expected --dump number 0, 1, 2 or 3\n");
                return false;
            }

            options->dump = (DiffDump)(optarg[0] - '0');
            break;
        }
    }

    if (optind < argc) {
        fprintf(stderr, "Unexpected positional argument: %s\n", argv[optind]);
        return false;
    }

    if (options->help && (argc != 2 || option_count != 1)) {
        fprintf(stderr, "Use --help on its own\n");
        return false;
    }

    if (options->input != NULL && options->expression != NULL) {
        fprintf(stderr, "--input and --expr are mutually exclusive\n");
        return false;
    }

    return true;
}

static void PrintDiffError(DiffError error) {
    fprintf(stderr, "%s", error.message);
    if (error.position != DIFF_NO_POSITION) {
        fprintf(stderr, " (byte %zu)", error.position);
    }

    if (error.code == DIFF_AMBIGUOUS_VARIABLE) {
        fprintf(stderr, ". Use --var NAME");
    }
    fprintf(stderr, "\n");
}
