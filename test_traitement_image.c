#include <stdio.h>
#include "traitement_image.h"

#define M 4
#define N 4

static void afficher_image(const char *titre,
                           int lignes, int colonnes,
                           unsigned char image[lignes][colonnes])
{
    printf("\n%s\n", titre);
    for (int y = 0; y < lignes; ++y) {
        for (int x = 0; x < colonnes; ++x)
            printf("%3u ", image[y][x]);
        printf("\n");
    }
}

int main(void)
{
    unsigned char A[M][N] = {
        { 20,  40,  60,  80},
        { 40,  80, 120, 160},
        { 60, 120, 180, 220},
        { 80, 160, 220, 255}
    };

    unsigned char B[M][N] = {
        { 10,  20,  30,  40},
        { 20,  40,  60,  80},
        { 30,  60,  90, 120},
        { 40,  80, 120, 160}
    };

    unsigned char R[M][N];

    afficher_image("Image A", M, N, A);
    printf("\nLuminance de A : %.2f\n", ti_luminance(M, N, A));
    printf("Contraste (ecart-type) : %.2f\n",
           ti_contraste_ecart_type(M, N, A));

    ti_addition_images(M, N, A, B, R);
    afficher_image("A + B avec saturation", M, N, R);

    ti_soustraction_images(M, N, A, B, R);
    afficher_image("A - B", M, N, R);

    ti_transformation_gamma(M, N, A, R, 2.0);
    afficher_image("Correction gamma (gamma=2)", M, N, R);

    ti_egalisation_globale(M, N, A, R);
    afficher_image("Egalisation globale", M, N, R);

    /* Noyau moyenneur 3x3 : flou */
    const double noyau_flou[3][3] = {
        {1, 1, 1},
        {1, 1, 1},
        {1, 1, 1}
    };

    ti_convolution_2D(M, N, A, R, 3, noyau_flou, 9.0, 0.0);
    afficher_image("Convolution 3x3 moyenneuse (flou)", M, N, R);

    /* ---------- Chapitre 3 : exemple du cours pour le median ---------- */
    unsigned char V[3][3] = {
        {30,  10, 20},
        {10, 250, 20},
        {25,  10, 30}
    };
    unsigned char RV[3][3];
    ti_filtre_median(3, 3, V, RV, 3);
    printf("\nMedian du voisinage du cours : %u (attendu 20)\n", RV[1][1]);
    ti_filtre_moyenneur(3, 3, V, RV, 3, TI_BORD_PARTIEL);
    printf("Moyenne du voisinage du cours : %u (attendu 45)\n", RV[1][1]);

    /* ---------- Chapitre 4 : FFT puis FFT inverse = identite ---------- */
    double re[4][4], im[4][4];
    ti_fft_image(M, N, A, 4, 4, re, im);
    printf("\nF(0,0) = %.1f (somme des pixels)\n", re[0][0]);
    ti_fft_2D(4, 4, re, im, -1);
    printf("Apres FFT inverse : I(2,2) = %.1f (attendu %u)\n", re[2][2], A[2][2]);

    /* ---------- Chapitre 5 : Sobel ---------- */
    ti_contours_gradient(M, N, A, R, TI_SOBEL, TI_GRAD_NORME);
    afficher_image("Norme du gradient de Sobel", M, N, R);

    /* ---------- Chapitre 6 : Otsu ---------- */
    int T = ti_seuillage_otsu(M, N, A, R);
    printf("\nSeuil d'Otsu de A : %d\n", T);
    afficher_image("Seuillage d'Otsu", M, N, R);

    /* ---------- Chapitre 7 : etiquetage et Freeman ---------- */
    unsigned char Bin[5][6] = {
        {0, 1, 1, 0, 0, 0},
        {0, 1, 1, 0, 0, 0},
        {0, 0, 0, 1, 0, 0},
        {1, 0, 0, 0, 1, 1},
        {1, 1, 0, 0, 0, 0}
    };
    int E[5][6];
    int nb4 = ti_etiquetage(5, 6, Bin, E, 4);
    int nb8 = ti_etiquetage(5, 6, Bin, E, 8);
    printf("\nComposantes connexes : %d en V4, %d en V8 (attendu 4 et 2)\n", nb4, nb8);

    unsigned char Carre[4][4] = {
        {0, 0, 0, 0},
        {0, 1, 1, 0},
        {0, 1, 1, 0},
        {0, 0, 0, 0}
    };
    int code[64], y0, x0;
    int lg = ti_code_freeman(4, 4, Carre, 64, code, &y0, &x0);
    printf("Code de Freeman depuis (%d,%d) : ", y0, x0);
    for (int i = 0; i < lg; ++i) printf("%d", code[i]);
    printf(" (attendu 0642 pour le carre 2x2)\n");

    /* ---------- Chapitre 8 : co-occurrence (exemple du cours) ---------- */
    /* Niveaux 1..4 du cours ramenes a 0..3. */
    unsigned char Tex[4][4] = {
        {0, 3, 3, 2},
        {3, 1, 2, 1},
        {0, 1, 0, 3},
        {0, 1, 1, 2}
    };
    double Pc[4][4];
    const int angles[2] = {0, 45};
    for (int a = 0; a < 2; ++a) {
        int nc = ti_cooccurrence(4, 4, Tex, 4, 0, 1, angles[a], Pc);
        printf("\nCo-occurrence d = 1, %d deg (%d couples) :\n", angles[a], nc);
        for (int i = 0; i < 4; ++i) {
            for (int j = 0; j < 4; ++j) printf("%2.0f ", Pc[i][j] * nc);
            printf("\n");
        }
    }
    printf("(attendu 0 deg : 0 2 0 2 / 1 1 2 0 / 0 1 0 0 / 0 1 1 1)\n");
    printf("(attendu 45 deg : 0 2 1 0 / 1 1 0 0 / 0 0 0 1 / 0 2 1 0)\n");
    TiHaralick h;
    ti_haralick(4, Pc, &h);
    printf("Haralick 45 deg : energie %.3f, inertie %.3f, entropie %.3f, MDI %.3f\n",
           h.energie, h.inertie, h.entropie, h.mdi);

    double h1[4] = {0.5, 0.5, 0, 0}, h2[4] = {0, 0, 0.5, 0.5};
    printf("Chi2 histogrammes disjoints : %.2f (attendu 1)\n", ti_distance_chi2(4, h1, h2));

    return 0;
}
