#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

typedef enum {
    TOKEN_INT,
    TOKEN_STRING,
    TOKEN_PRINT,
    TOKEN_IDENT,      
    TOKEN_NUMBER,
    TOKEN_STR_LIT,
    TOKEN_ASSIGN,
    TOKEN_PLUS,
    TOKEN_MINUS,
    TOKEN_STAR,
    TOKEN_SLASH,
    TOKEN_LPAREN,
    TOKEN_RPAREN,
    TOKEN_NEWLINE,
    TOKEN_EOF
} TokenType;

typedef struct {
    TokenType type;
    char value[256];
} Token;

Token* tokenize(const char* source, int* count) {
    Token* tokens = malloc(sizeof(Token) * 1024);
    int i = 0, t = 0;

    while (source[i] != '\0') {
        if (source[i] == ' ' || source[i] == '\r') { i++; continue; }

        if (source[i] == '\n') {
            tokens[t].type = TOKEN_NEWLINE;
            strcpy(tokens[t].value, "NL");
            t++; i++; continue;
        }

        if (source[i] == '"') {
            i++;
            int j = 0;
            while (source[i] != '"' && source[i] != '\0')
                tokens[t].value[j++] = source[i++];
            tokens[t].value[j] = '\0';
            tokens[t].type = TOKEN_STR_LIT;
            t++; i++; continue;
        }

        if (isdigit(source[i])) {
            int j = 0;
            while (isdigit(source[i]))
                tokens[t].value[j++] = source[i++];
            tokens[t].value[j] = '\0';
            tokens[t].type = TOKEN_NUMBER;
            t++; continue;
        }

        if (isalpha(source[i])) {
            int j = 0;
            while (isalnum(source[i]) || source[i] == '_')
                tokens[t].value[j++] = source[i++];
            tokens[t].value[j] = '\0';

            if      (strcmp(tokens[t].value, "int")    == 0) tokens[t].type = TOKEN_INT;
            else if (strcmp(tokens[t].value, "string") == 0) tokens[t].type = TOKEN_STRING;
            else if (strcmp(tokens[t].value, "print")  == 0) tokens[t].type = TOKEN_PRINT;
            else                                              tokens[t].type = TOKEN_IDENT;
            t++; continue;
        }

        switch (source[i]) {
            case '=': tokens[t].type = TOKEN_ASSIGN; strcpy(tokens[t].value,"="); break;
            case '+': tokens[t].type = TOKEN_PLUS;   strcpy(tokens[t].value,"+"); break;
            case '-': tokens[t].type = TOKEN_MINUS;  strcpy(tokens[t].value,"-"); break;
            case '*': tokens[t].type = TOKEN_STAR;   strcpy(tokens[t].value,"*"); break;
            case '/': tokens[t].type = TOKEN_SLASH;  strcpy(tokens[t].value,"/"); break;
            case '(': tokens[t].type = TOKEN_LPAREN; strcpy(tokens[t].value,"("); break;
            case ')': tokens[t].type = TOKEN_RPAREN; strcpy(tokens[t].value,")"); break;
        }
        t++; i++;
    }

    tokens[t].type = TOKEN_EOF;
    strcpy(tokens[t].value, "EOF");
    *count = t + 1;
    return tokens;
}

typedef struct {
    char name[64];
    int  is_string;
    int  int_val;
    char str_val[256];
} Variable;

Variable vars[256];
int var_count = 0;

Variable* find_var(const char* name) {
    for (int i = 0; i < var_count; i++)
        if (strcmp(vars[i].name, name) == 0)
            return &vars[i];
    return NULL;
}

int eval_expr(Token* tokens, int* pos) {
    int result = 0;

    if (tokens[*pos].type == TOKEN_NUMBER) {
        result = atoi(tokens[*pos].value);
        (*pos)++;
    } else if (tokens[*pos].type == TOKEN_IDENT) {
        Variable* v = find_var(tokens[*pos].value);
        result = v ? v->int_val : 0;
        (*pos)++;
    }

    while (tokens[*pos].type == TOKEN_PLUS  ||
           tokens[*pos].type == TOKEN_MINUS ||
           tokens[*pos].type == TOKEN_STAR  ||
           tokens[*pos].type == TOKEN_SLASH) {
        TokenType op = tokens[*pos].type;
        (*pos)++;

        int right = 0;
        if (tokens[*pos].type == TOKEN_NUMBER) {
            right = atoi(tokens[*pos].value); (*pos)++;
        } else if (tokens[*pos].type == TOKEN_IDENT) {
            Variable* v = find_var(tokens[*pos].value);
            right = v ? v->int_val : 0; (*pos)++;
        }

        if      (op == TOKEN_PLUS)                result += right;
        else if (op == TOKEN_MINUS)               result -= right;
        else if (op == TOKEN_STAR)                result *= right;
        else if (op == TOKEN_SLASH && right != 0) result /= right;
    }
    return result;
}

void parse(Token* tokens, int count) {
    int pos = 0;

    while (pos < count && tokens[pos].type != TOKEN_EOF) {
        if (tokens[pos].type == TOKEN_NEWLINE) { pos++; continue; }

        if (tokens[pos].type == TOKEN_INT) {
            pos++;
            char name[64];
            strcpy(name, tokens[pos].value); pos++;
            pos++;
            int val = eval_expr(tokens, &pos);
            strcpy(vars[var_count].name, name);
            vars[var_count].is_string = 0;
            vars[var_count].int_val   = val;
            var_count++; continue;
        }

        if (tokens[pos].type == TOKEN_STRING) {
            pos++;
            char name[64];
            strcpy(name, tokens[pos].value); pos++;
            pos++;
            strcpy(vars[var_count].name, name);
            vars[var_count].is_string = 1;
            strcpy(vars[var_count].str_val, tokens[pos].value);
            pos++;
            var_count++; continue;
        }

        if (tokens[pos].type == TOKEN_PRINT) {
            pos++; pos++;
            if (tokens[pos].type == TOKEN_STR_LIT) {
                printf("%s\n", tokens[pos].value); pos++;
            
            } else if (tokens[pos].type == TOKEN_IDENT) {
                Variable* v = find_var(tokens[pos].value);
                if (v) {
                    if (v->is_string) printf("%s\n", v->str_val);
                    else              printf("%d\n", v->int_val);
                }
                pos++;
            } else if (tokens[pos].type == TOKEN_NUMBER) {
                printf("%d\n", atoi(tokens[pos].value)); pos++;
            }
            pos++; continue;
        }
        pos++;
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printf("Uso: ./ilec <archivo.ile>\n");
        printf("Ejemplo: ./ilec example.ile\n");
        return 1;
    }
    FILE* f = fopen(argv[1], "r");
    if (!f) { printf("Error: archivo '%s' no encontrado\n", argv[1]); return 1; }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    rewind(f);
    char* source = malloc(size + 1);
    fread(source, 1, size, f);
    source[size] = '\0';
    fclose(f);

    int count = 0;
    Token* tokens = tokenize(source, &count);
    parse(tokens, count);
    free(tokens);
    free(source);
    return 0;
}
