#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------- tokens ---------- */

typedef enum {
    TOK_IDENT,    /* a word: machine, level, reg, a    */
    TOK_NUMBER,   /* a run of digits: 0, 12            */
    TOK_PUNCT,    /* punctuation or an operator        */
    TOK_EOF       /* no more input                     */
} TokenType;

typedef struct {
    TokenType type;
    char      text[64];
    int       line;
} Token;

static const char *type_name(TokenType t) {
    switch (t) {
        case TOK_IDENT:  return "IDENT";
        case TOK_NUMBER: return "NUMBER";
        case TOK_PUNCT:  return "PUNCT";
        case TOK_EOF:    return "EOF";
    }
    return "???";
}

/* ---------- scanner ---------- */

static const char *src;    /* where the finger is pointing */
static int line;           /* which line we're on          */

static void scanner_init(const char *source) {
    src  = source;
    line = 1;
}

static Token make_token(TokenType type, const char *start, int length) {
    Token t;
    t.type = type;
    if (length > 63) length = 63;
    memcpy(t.text, start, length);
    t.text[length] = '\0';
    t.line = line;
    return t;
}

/* Operators made of two characters. Checked before single ones,
   so that "==" never scans as "=" followed by "=". */
static const char *two_char_ops[] = {
    "==", "!=", "<=", ">=", "&&", "||", "..", NULL
};

static Token next_token(void) {
    /* Skip whitespace. Count newlines as they go past. */
    while (*src == ' ' || *src == '\t' || *src == '\r' || *src == '\n') {
        if (*src == '\n') line++;
        src++;
    }

    if (*src == '\0') return make_token(TOK_EOF, "", 0);

    const char *start = src;

    /* A letter starts a word. Keep going while letters or digits. */
    if (isalpha((unsigned char)*src) || *src == '_') {
        while (isalnum((unsigned char)*src) || *src == '_') src++;
        return make_token(TOK_IDENT, start, (int)(src - start));
    }

    /* A digit starts a number. Keep going while digits. */
    if (isdigit((unsigned char)*src)) {
        while (isdigit((unsigned char)*src)) src++;
        return make_token(TOK_NUMBER, start, (int)(src - start));
    }

    /* Try a two-character operator first (maximal munch). */
    for (int i = 0; two_char_ops[i] != NULL; i++) {
        if (src[0] == two_char_ops[i][0] && src[1] == two_char_ops[i][1]) {
            src += 2;
            return make_token(TOK_PUNCT, start, 2);
        }
    }

    /* Otherwise a single punctuation character. */
    src++;
    return make_token(TOK_PUNCT, start, 1);
}

/* ---------- file reading ---------- */

char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (f == NULL) return NULL;

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    rewind(f);

    char *buffer = malloc(size + 1);
    if (buffer == NULL) { fclose(f); return NULL; }

    fread(buffer, 1, size, f);
    buffer[size] = '\0';
    fclose(f);
    return buffer;
}

/* ---------- main ---------- */

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "usage: fslc FILE.fsl\n");
        return 1;
    }

    char *source = read_file(argv[1]);
    if (source == NULL) {
        fprintf(stderr, "fslc: cannot read %s\n", argv[1]);
        return 1;
    }

    scanner_init(source);
    for (;;) {
        Token t = next_token();
        printf("line %2d  %-7s %s\n", t.line, type_name(t.type), t.text);
        if (t.type == TOK_EOF) break;
    }

    free(source);
    return 0;
}