#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define MAX_RULES 100
#define MAX_BODY_LEN 20
#define MAX_SYMBOLS 50

typedef struct {
    char head;
    char bodies[MAX_RULES][MAX_BODY_LEN];
    int body_count;
} Production;

typedef struct {
    Production rules[MAX_SYMBOLS];
    int rule_count;
    char start_symbol;
} Grammar;

// Funções utilitárias
int find_production(Grammar *G, char head) {
    for (int i = 0; i < G->rule_count; i++) {
        if (G->rules[i].head == head) return i;
    }
    return -1;
}

void add_body(Production *P, const char *body) {
    strcpy(P->bodies[P->body_count++], body);
}

void print_grammar(Grammar *G) {
    for (int i = 0; i < G->rule_count; i++) {
        printf("%c -> ", G->rules[i].head);
        for (int j = 0; j < G->rules[i].body_count; j++) {
            printf("%s", G->rules[i].bodies[j][0] ? G->rules[i].bodies[j] : "ε");
            if (j < G->rules[i].body_count - 1) printf(" | ");
        }
        printf("\n");
    }
}

// Simplificação: símbolos inalcançáveis
void remove_unreachable(Grammar *G) {
    bool reachable[MAX_SYMBOLS] = {false};
    reachable[G->start_symbol - 'A'] = true;

    bool changed;
    do {
        changed = false;
        for (int i = 0; i < G->rule_count; i++) {
            if (reachable[G->rules[i].head - 'A']) {
                for (int j = 0; j < G->rules[i].body_count; j++) {
                    for (int k = 0; k < strlen(G->rules[i].bodies[j]); k++) {
                        char c = G->rules[i].bodies[j][k];
                        if (c >= 'A' && c <= 'Z' && !reachable[c - 'A']) {
                            reachable[c - 'A'] = true;
                            changed = true;
                        }
                    }
                }
            }
        }
    } while (changed);

    int new_count = 0;
    for (int i = 0; i < G->rule_count; i++) {
        if (reachable[G->rules[i].head - 'A']) {
            G->rules[new_count++] = G->rules[i];
        }
    }
    G->rule_count = new_count;
}

// Remove produções unitárias
void remove_unit(Grammar *G) {
    bool unit[MAX_SYMBOLS][MAX_SYMBOLS] = {false};

    for (int i = 0; i < G->rule_count; i++) {
        unit[G->rules[i].head - 'A'][G->rules[i].head - 'A'] = true;
    }

    bool changed = true;
    while (changed) {
        changed = false;
        for (int i = 0; i < G->rule_count; i++) {
            char A = G->rules[i].head;
            for (int j = 0; j < G->rules[i].body_count; j++) {
                char *body = G->rules[i].bodies[j];
                if (strlen(body) == 1 && body[0] >= 'A' && body[0] <= 'Z') {
                    char B = body[0];
                    for (int k = 0; k < MAX_SYMBOLS; k++) {
                        if (unit[B - 'A'][k] && !unit[A - 'A'][k]) {
                            unit[A - 'A'][k] = true;
                            changed = true;
                        }
                    }
                }
            }
        }
    }

    Production new_rules[MAX_SYMBOLS];
    int new_count = 0;

    for (int i = 0; i < G->rule_count; i++) {
        char A = G->rules[i].head;
        Production *newP = &new_rules[new_count++];
        newP->head = A;
        newP->body_count = 0;

        bool added[MAX_RULES] = {false};

        for (int k = 0; k < MAX_SYMBOLS; k++) {
            if (unit[A - 'A'][k]) {
                int idx = find_production(G, 'A' + k);
                if (idx != -1) {
                    for (int b = 0; b < G->rules[idx].body_count; b++) {
                        char *body = G->rules[idx].bodies[b];
                        if (!(strlen(body) == 1 && body[0] >= 'A' && body[0] <= 'Z')) {
                            add_body(newP, body);
                        }
                    }
                }
            }
        }
    }
    memcpy(G->rules, new_rules, sizeof(new_rules));
    G->rule_count = new_count;
}

// Forma Normal de Chomsky (simplificada)
void to_chomsky(Grammar *G) {
    // Para simplificar: substitui terminais em corpos longos por novas variáveis
    char next = 'X';
    for (int i = 0; i < G->rule_count; i++) {
        for (int j = 0; j < G->rules[i].body_count; j++) {
            char *body = G->rules[i].bodies[j];
            if (strlen(body) > 2) {
                char new_body[MAX_BODY_LEN] = {0};
                new_body[0] = body[0];
                char prev = body[0];
                for (int k = 1; k < (int)strlen(body) - 1; k++) {
                    char new_var = next++;
                    Production *newP = &G->rules[G->rule_count++];
                    newP->head = new_var;
                    newP->body_count = 1;
                    char tmp[3] = {body[k], body[k + 1], '\0'};
                    strcpy(newP->bodies[0], tmp);
                    prev = new_var;
                }
                strcpy(G->rules[i].bodies[j], new_body);
            }
        }
    }
}

// Fatoração à esquerda (simples)
void left_factor(Grammar *G) {
    // Exemplo simplificado: só detecta prefixos de um caractere
    for (int i = 0; i < G->rule_count; i++) {
        char prefix = G->rules[i].bodies[0][0];
        bool all_same = true;
        for (int j = 1; j < G->rules[i].body_count; j++) {
            if (G->rules[i].bodies[j][0] != prefix) {
                all_same = false;
                break;
            }
        }
        if (all_same && G->rules[i].body_count > 1) {
            char new_var = 'Y';
            Production *newP = &G->rules[G->rule_count++];
            newP->head = new_var;
            newP->body_count = 0;
            for (int j = 0; j < G->rules[i].body_count; j++) {
                add_body(newP, G->rules[i].bodies[j] + 1);
            }
            sprintf(G->rules[i].bodies[0], "%c%c", prefix, new_var);
            G->rules[i].body_count = 1;
        }
    }
}

int main() {
    Grammar G = { .rule_count = 0, .start_symbol = 'S' };

    // Exemplo de gramática
    G.rules[0] = (Production){'S', {"aAa", "bBv"}, 2};
    G.rules[1] = (Production){'A', {"a", "aA"}, 2};
    G.rule_count = 2;

    printf("Gramatica original:\n");
    print_grammar(&G);

    remove_unreachable(&G);
    remove_unit(&G);

    printf("\nDepois da simplificacao:\n");
    print_grammar(&G);

    to_chomsky(&G);
    printf("\nForma Normal de Chomsky:\n");
    print_grammar(&G);

    left_factor(&G);
    printf("\nFatoracao a esquerda:\n");
    print_grammar(&G);

    return 0;
}
