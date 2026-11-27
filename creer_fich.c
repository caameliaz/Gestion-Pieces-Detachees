/* genere le fichier Fich */
#include <stdio.h>
#include <stdlib.h>

#define N 20

typedef struct {
    int num_client;
    int type_v;
    int num_piece;
} commande_t;

int main(void)
{
    static const commande_t cmds[N] = {
        { 0, 0, 0}, { 1, 0, 1}, { 2, 0, 2}, { 3, 1, 0}, { 4, 2, 1},
        { 5, 0, 3}, { 6, 0, 4}, { 7, 1, 1}, { 8, 1, 2}, { 9, 1, 3},
        {10, 2, 0}, {11, 1, 4}, {12, 2, 2}, {13, 2, 3}, {14, 3, 0},
        {15, 2, 4}, {16, 3, 1}, {17, 3, 2}, {18, 3, 3}, {19, 3, 4}
    };

    FILE *f = fopen("Fich", "wb");
    if (f == NULL) { perror("fopen"); return EXIT_FAILURE; }
    if (fwrite(cmds, sizeof(commande_t), N, f) != N) { perror("fwrite"); fclose(f); return EXIT_FAILURE; }
    fclose(f);
    printf("Fich cree : %d commandes.\n", N);
    return EXIT_SUCCESS;
}
