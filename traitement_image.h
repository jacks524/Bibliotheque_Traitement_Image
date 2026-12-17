#ifndef TRAITEMENT_IMAGE_H
#define TRAITEMENT_IMAGE_H

/*
 * Bibliotheque pedagogique de traitement d'images
 * Images en niveaux de gris sur 8 bits : [0, 255].
 *
 * Convention :
 *   M = nombre de lignes
 *   N = nombre de colonnes
 *   Image[y][x] = pixel de la ligne y et colonne x
 *
 * Les fonctions produisent une image Resultat distincte.
 * Les dimensions des tableaux doivent etre connues a la compilation
 * (VLA C99 ou plus recent).
 */

#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define TI_PI 3.14159265358979323846

/* Allocation d'un tableau 2D (M lignes, N colonnes) utilisable comme VLA :
   double (*T)[N] = TI_ALLOUER(double, M, N);  ...  free(T); */
#define TI_ALLOUER(type, M, N) \
    ((type (*)[N]) malloc(sizeof(type) * (size_t)(M) * (size_t)(N)))

/* Borne une valeur reelle dans [0,255] et l'arrondit. */
static inline unsigned char ti__borner(double v)
{
    if (v < 0.0) v = 0.0;
    if (v > 255.0) v = 255.0;
    return (unsigned char)(v + 0.5);
}

/* ---------- Mesures et contraste ---------- */

static inline double ti_luminance(int M, int N,
                                  const unsigned char Image[M][N])
{
    if (M <= 0 || N <= 0) return 0.0;
    double somme = 0.0;
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            somme += Image[y][x];
    return somme / ((double)M * N);
}

static inline double ti_contraste_ecart_type(int M, int N,
                                              const unsigned char Image[M][N])
{
    if (M <= 0 || N <= 0) return 0.0;
    double moyenne = ti_luminance(M, N, Image);
    double somme = 0.0;
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            double d = Image[y][x] - moyenne;
            somme += d * d;
        }
    return sqrt(somme / ((double)M * N));
}

/* Contraste min-max tel que vu dans le cours : (max-min)/(max+min).
   Retourne 0 si max+min vaut 0. */
static inline double ti_contraste_min_max(int M, int N,
                                           const unsigned char Image[M][N])
{
    if (M <= 0 || N <= 0) return 0.0;
    int minv = 255, maxv = 0;
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            int v = Image[y][x];
            if (v < minv) minv = v;
            if (v > maxv) maxv = v;
        }
    if (maxv + minv == 0) return 0.0;
    return (double)(maxv - minv) / (maxv + minv);
}

/* ---------- Transformations ponctuelles ---------- */

static inline void ti_transformation_lineaire(
    int M, int N,
    const unsigned char Image[M][N],
    unsigned char Resultat[M][N])
{
    if (M <= 0 || N <= 0) return;
    int minv = 255, maxv = 0;
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            int v = Image[y][x];
            if (v < minv) minv = v;
            if (v > maxv) maxv = v;
        }

    if (maxv == minv) {
        for (int y = 0; y < M; ++y)
            for (int x = 0; x < N; ++x)
                Resultat[y][x] = Image[y][x];
        return;
    }

    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            double v = 255.0 * (Image[y][x] - minv) / (maxv - minv);
            Resultat[y][x] = (unsigned char)(v + 0.5);
        }
}

static inline void ti_transformation_saturation(
    int M, int N,
    const unsigned char Image[M][N],
    unsigned char Resultat[M][N],
    int Smin, int Smax)
{
    if (M <= 0 || N <= 0 || Smin < 0 || Smax > 255 || Smin >= Smax)
        return;

    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            int I = Image[y][x];
            if (I <= Smin) Resultat[y][x] = 0;
            else if (I >= Smax) Resultat[y][x] = 255;
            else {
                double v = 255.0 * (I - Smin) / (Smax - Smin);
                Resultat[y][x] = (unsigned char)(v + 0.5);
            }
        }
}

static inline int ti_transformation_lineaire_par_morceaux(
    int r, int r1, int s1, int r2, int s2)
{
    if (r1 <= 0 || r1 >= r2 || r2 >= 255 ||
        s1 < 0 || s1 > 255 || s2 < 0 || s2 > 255)
        return -1;

    double v;
    if (r <= r1)
        v = (double)s1 * r / r1;
    else if (r <= r2)
        v = s1 + (double)(s2 - s1) * (r - r1) / (r2 - r1);
    else
        v = s2 + (double)(255 - s2) * (r - r2) / (255 - r2);

    if (v < 0.0) v = 0.0;
    if (v > 255.0) v = 255.0;
    return (int)(v + 0.5);
}

static inline void ti_transformation_gamma(
    int M, int N,
    const unsigned char Image[M][N],
    unsigned char Resultat[M][N],
    double gamma)
{
    if (M <= 0 || N <= 0 || gamma <= 0.0) return;
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            double n = Image[y][x] / 255.0;
            double v = 255.0 * pow(n, 1.0 / gamma);
            Resultat[y][x] = (unsigned char)(v + 0.5);
        }
}

/* Correction de dynamique = etirement min-max. */
static inline void ti_correction_dynamique(
    int M, int N,
    const unsigned char Image[M][N],
    unsigned char Resultat[M][N])
{
    ti_transformation_lineaire(M, N, Image, Resultat);
}

/* ---------- Histogrammes ---------- */

static inline void ti_calcul_histogramme(
    int M, int N,
    const unsigned char Image[M][N],
    unsigned int H[256])
{
    for (int i = 0; i < 256; ++i) H[i] = 0;
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            H[Image[y][x]]++;
}

static inline void ti_egalisation_globale(
    int M, int N,
    const unsigned char Image[M][N],
    unsigned char Resultat[M][N])
{
    if (M <= 0 || N <= 0) return;
    unsigned int H[256];
    double C[256];
    ti_calcul_histogramme(M, N, Image, H);

    double cumul = 0.0;
    double total = (double)M * N;
    for (int i = 0; i < 256; ++i) {
        cumul += H[i] / total;
        C[i] = cumul;
    }

    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            double v = 255.0 * C[Image[y][x]];
            Resultat[y][x] = (unsigned char)(v + 0.5);
        }
}

/* Egalisation locale avec fenetre impaire (ex. 7). Aux bords,
   seuls les pixels existants sont comptabilises. */
static inline void ti_egalisation_locale(
    int M, int N,
    const unsigned char Image[M][N],
    unsigned char Resultat[M][N],
    int tailleFenetre)
{
    if (M <= 0 || N <= 0 || tailleFenetre < 1 ||
        tailleFenetre % 2 == 0) return;

    int rayon = tailleFenetre / 2;
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            unsigned int H[256] = {0};
            int nb = 0;

            for (int dy = -rayon; dy <= rayon; ++dy)
                for (int dx = -rayon; dx <= rayon; ++dx) {
                    int yy = y + dy, xx = x + dx;
                    if (yy >= 0 && yy < M && xx >= 0 && xx < N) {
                        H[Image[yy][xx]]++;
                        nb++;
                    }
                }

            unsigned int cumul = 0;
            int I = Image[y][x];
            for (int i = 0; i <= I; ++i) cumul += H[i];

            double v = 255.0 * cumul / nb;
            Resultat[y][x] = (unsigned char)(v + 0.5);
        }
}

/* ---------- Operations logiques sur images binaires ---------- */

static inline void ti_image_and(int M, int N,
    const unsigned char A[M][N], const unsigned char B[M][N],
    unsigned char R[M][N])
{
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            R[y][x] = (A[y][x] != 0 && B[y][x] != 0) ? 255 : 0;
}

static inline void ti_image_or(int M, int N,
    const unsigned char A[M][N], const unsigned char B[M][N],
    unsigned char R[M][N])
{
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            R[y][x] = (A[y][x] != 0 || B[y][x] != 0) ? 255 : 0;
}

static inline void ti_image_not(int M, int N,
    const unsigned char A[M][N], unsigned char R[M][N])
{
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            R[y][x] = (A[y][x] == 0) ? 255 : 0;
}

static inline void ti_image_xor(int M, int N,
    const unsigned char A[M][N], const unsigned char B[M][N],
    unsigned char R[M][N])
{
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            R[y][x] = ((A[y][x] != 0) != (B[y][x] != 0)) ? 255 : 0;
}

/* ---------- Operations arithmetiques ---------- */

static inline void ti_addition_images(int M, int N,
    const unsigned char A[M][N], const unsigned char B[M][N],
    unsigned char R[M][N])
{
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            int v = A[y][x] + B[y][x];
            R[y][x] = (unsigned char)(v > 255 ? 255 : v);
        }
}

static inline void ti_soustraction_images(int M, int N,
    const unsigned char A[M][N], const unsigned char B[M][N],
    unsigned char R[M][N])
{
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            int v = (int)A[y][x] - (int)B[y][x];
            R[y][x] = (unsigned char)(v < 0 ? 0 : v);
        }
}

static inline void ti_multiplication_image(int M, int N,
    const unsigned char A[M][N], double ratio,
    unsigned char R[M][N])
{
    if (ratio < 0.0) return;
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            double v = A[y][x] * ratio;
            if (v > 255.0) v = 255.0;
            R[y][x] = (unsigned char)(v + 0.5);
        }
}

static inline void ti_fusion_images(int M, int N,
    const unsigned char A[M][N], const unsigned char B[M][N],
    double alpha, unsigned char R[M][N])
{
    if (alpha < 0.0 || alpha > 1.0) return;
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            double v = alpha * A[y][x] + (1.0 - alpha) * B[y][x];
            R[y][x] = (unsigned char)(v + 0.5);
        }
}

/* ---------- Interpolation / changement d'echelle ---------- */

/* Agrandissement par facteur entier >= 1. */
static inline void ti_interpolation_plus_proche_voisin(
    int M, int N, int facteur,
    const unsigned char Image[M][N],
    unsigned char R[M * facteur][N * facteur])
{
    if (facteur < 1) return;
    for (int y = 0; y < M * facteur; ++y)
        for (int x = 0; x < N * facteur; ++x)
            R[y][x] = Image[y / facteur][x / facteur];
}

/* Bilineaire, facteur entier >= 1. Bords traites par duplication
   du dernier pixel/ligne disponible. */
static inline void ti_interpolation_bilineaire(
    int M, int N, int facteur,
    const unsigned char Image[M][N],
    unsigned char R[M * facteur][N * facteur])
{
    if (facteur < 1) return;
    for (int y = 0; y < M * facteur; ++y)
        for (int x = 0; x < N * facteur; ++x) {
            double sy = (double)y / facteur;
            double sx = (double)x / facteur;
            int y0 = (int)sy, x0 = (int)sx;
            int y1 = (y0 + 1 < M) ? y0 + 1 : y0;
            int x1 = (x0 + 1 < N) ? x0 + 1 : x0;
            double a = sx - x0, b = sy - y0;

            double v =
                (1-a)*(1-b)*Image[y0][x0] +
                a*(1-b)*Image[y0][x1] +
                (1-a)*b*Image[y1][x0] +
                a*b*Image[y1][x1];

            R[y][x] = (unsigned char)(v + 0.5);
        }
}

/* Formule 1D de demi-pixel du support de cours.
   Cette fonction est un noyau pedagogique, pas un resize bicubique 2D complet. */
static inline double ti_interpolation_cubique_1D(
    double xm1, double x0, double x1, double x2)
{
    return (-xm1 + 9.0*x0 + 9.0*x1 - x2) / 16.0;
}

/* ---------- Convolution numerique 2D ---------- */

/*
 * Convolution avec un noyau impair (ex. 3x3 ou 5x5).
 * Bords : extension par repetition du pixel de bord (clamp).
 * Le resultat est borne a [0,255].
 * IMPORTANT : un noyau de flou, de nettete ou de detection de contours
 * peut avoir une somme differente de 1. Le facteur normalisation permet
 * de diviser la somme calculee (mettre 1.0 si aucune normalisation).
 */
static inline void ti_convolution_2D(
    int M, int N,
    const unsigned char Image[M][N],
    unsigned char Resultat[M][N],
    int K,
    const double noyau[K][K],
    double normalisation,
    double biais)
{
    if (M <= 0 || N <= 0 || K < 1 || K % 2 == 0 ||
        normalisation == 0.0) return;

    int rayon = K / 2;

    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            double somme = 0.0;

            for (int ky = 0; ky < K; ++ky)
                for (int kx = 0; kx < K; ++kx) {
                    int yy = y + ky - rayon;
                    int xx = x + kx - rayon;

                    /* Extension par repetition des bords */
                    if (yy < 0) yy = 0;
                    if (yy >= M) yy = M - 1;
                    if (xx < 0) xx = 0;
                    if (xx >= N) xx = N - 1;

                    /* Noyau retourne : convolution mathematique */
                    double coefficient = noyau[K - 1 - ky][K - 1 - kx];
                    somme += Image[yy][xx] * coefficient;
                }

            double v = somme / normalisation + biais;
            if (v < 0.0) v = 0.0;
            if (v > 255.0) v = 255.0;
            Resultat[y][x] = (unsigned char)(v + 0.5);
        }
}

/* =====================================================================
 *  Complements chapitre 2
 * ===================================================================== */

/* Application de la transformation lineaire par morceaux a toute l'image
   (table de correspondance LUT calculee une seule fois). Si les points
   de controle sont invalides, l'image est recopiee telle quelle. */
static inline void ti_transformation_par_morceaux_image(
    int M, int N,
    const unsigned char Image[M][N],
    unsigned char Resultat[M][N],
    int r1, int s1, int r2, int s2)
{
    int lut[256];
    for (int i = 0; i < 256; ++i) {
        lut[i] = ti_transformation_lineaire_par_morceaux(i, r1, s1, r2, s2);
        if (lut[i] < 0) lut[i] = i;
    }
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            Resultat[y][x] = (unsigned char)lut[Image[y][x]];
}

/* Agrandissement x2 par interpolation cubique, en appliquant la formule
   1D du cours (-I(-1) + 9 I(0) + 9 I(1) - I(2)) / 16 d'abord sur les lignes
   puis sur les colonnes. Les pixels d'origine sont conserves. */
static inline void ti_interpolation_cubique_x2(
    int M, int N,
    const unsigned char Image[M][N],
    unsigned char R[2 * M][2 * N])
{
    if (M <= 0 || N <= 0) return;
    /* 1) lignes paires : pixels d'origine + demi-pixels horizontaux */
    for (int i = 0; i < M; ++i)
        for (int j = 0; j < N; ++j) {
            int jm1 = j - 1 < 0 ? 0 : j - 1;
            int j1  = j + 1 >= N ? N - 1 : j + 1;
            int j2  = j + 2 >= N ? N - 1 : j + 2;
            R[2 * i][2 * j] = Image[i][j];
            R[2 * i][2 * j + 1] = ti__borner(ti_interpolation_cubique_1D(
                Image[i][jm1], Image[i][j], Image[i][j1], Image[i][j2]));
        }
    /* 2) lignes impaires : demi-pixels verticaux */
    for (int i = 0; i < M; ++i) {
        int im1 = i - 1 < 0 ? 0 : i - 1;
        int i1  = i + 1 >= M ? M - 1 : i + 1;
        int i2  = i + 2 >= M ? M - 1 : i + 2;
        for (int x = 0; x < 2 * N; ++x)
            R[2 * i + 1][x] = ti__borner(ti_interpolation_cubique_1D(
                R[2 * im1][x], R[2 * i][x], R[2 * i1][x], R[2 * i2][x]));
    }
}

/* Normalisation min-max d'un tableau de reels vers [0,255]
   (utile pour visualiser des resultats signes : Laplacien, passe-haut...). */
static inline void ti_normaliser_reels(int M, int N,
    const double T[M][N], unsigned char Resultat[M][N])
{
    if (M <= 0 || N <= 0) return;
    double mn = T[0][0], mx = T[0][0];
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            if (T[y][x] < mn) mn = T[y][x];
            if (T[y][x] > mx) mx = T[y][x];
        }
    double e = mx - mn;
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            Resultat[y][x] = (e > 0.0) ? ti__borner(255.0 * (T[y][x] - mn) / e) : 0;
}

/* Meme chose pour un tableau d'entiers (cartes de distance...). */
static inline void ti_normaliser_entiers(int M, int N,
    const int T[M][N], unsigned char Resultat[M][N])
{
    if (M <= 0 || N <= 0) return;
    int mn = T[0][0], mx = T[0][0];
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            if (T[y][x] < mn) mn = T[y][x];
            if (T[y][x] > mx) mx = T[y][x];
        }
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            Resultat[y][x] = (mx > mn)
                ? ti__borner(255.0 * (T[y][x] - mn) / (double)(mx - mn)) : 0;
}

/* =====================================================================
 *  Chapitre 3 : convolution et filtrage
 * ===================================================================== */

/* Modes de gestion des bords vus en cours */
enum {
    TI_BORD_ZERO = 0,        /* pixels hors image = 0                     */
    TI_BORD_REPLICATION = 1, /* on repete le pixel du bord (clamp)        */
    TI_BORD_MIROIR = 2,      /* f(-x, y) = f(x, y)                        */
    TI_BORD_PARTIEL = 3      /* on ne garde que les pixels existants et on
                                renormalise par les coefficients utilises */
};

static inline int ti__indice_miroir(int i, int n)
{
    if (n == 1) return 0;
    while (i < 0 || i >= n) {
        if (i < 0) i = -i;
        if (i >= n) i = 2 * (n - 1) - i;
    }
    return i;
}

/* Lecture d'un pixel eventuellement hors image selon le mode de bord. */
static inline int ti_pixel_bord(int M, int N,
    const unsigned char Image[M][N], int y, int x, int modeBord)
{
    if (y >= 0 && y < M && x >= 0 && x < N) return Image[y][x];
    if (modeBord == TI_BORD_ZERO || modeBord == TI_BORD_PARTIEL) return 0;
    if (modeBord == TI_BORD_MIROIR)
        return Image[ti__indice_miroir(y, M)][ti__indice_miroir(x, N)];
    /* replication */
    if (y < 0) y = 0;
    if (y >= M) y = M - 1;
    if (x < 0) x = 0;
    if (x >= N) x = N - 1;
    return Image[y][x];
}

/* Convolution 2D avec choix du mode de bord (voir enum ci-dessus). */
static inline void ti_convolution_2D_bord(
    int M, int N,
    const unsigned char Image[M][N],
    unsigned char Resultat[M][N],
    int K, const double noyau[K][K],
    double normalisation, double biais, int modeBord)
{
    if (M <= 0 || N <= 0 || K < 1 || K % 2 == 0 ||
        normalisation == 0.0) return;

    int rayon = K / 2;
    double total = 0.0;
    for (int ky = 0; ky < K; ++ky)
        for (int kx = 0; kx < K; ++kx)
            total += noyau[ky][kx];

    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            double somme = 0.0, utilises = 0.0;
            for (int ky = 0; ky < K; ++ky)
                for (int kx = 0; kx < K; ++kx) {
                    int yy = y + ky - rayon, xx = x + kx - rayon;
                    if (modeBord == TI_BORD_PARTIEL &&
                        (yy < 0 || yy >= M || xx < 0 || xx >= N))
                        continue;
                    double c = noyau[K - 1 - ky][K - 1 - kx];
                    somme += c * ti_pixel_bord(M, N, Image, yy, xx, modeBord);
                    utilises += c;
                }
            if (modeBord == TI_BORD_PARTIEL && utilises != 0.0 && total != 0.0)
                somme *= total / utilises;
            Resultat[y][x] = ti__borner(somme / normalisation + biais);
        }
}

/* Filtre moyenneur K x K (K impair : 3, 5, 7...). Passe-bas. */
static inline void ti_filtre_moyenneur(
    int M, int N,
    const unsigned char Image[M][N],
    unsigned char Resultat[M][N],
    int K, int modeBord)
{
    if (K < 1 || K % 2 == 0 || K > 31) return;
    double noyau[K][K];
    for (int i = 0; i < K; ++i)
        for (int j = 0; j < K; ++j)
            noyau[i][j] = 1.0;
    ti_convolution_2D_bord(M, N, Image, Resultat, K, noyau,
                           (double)K * K, 0.0, modeBord);
}

/* Filtre gaussien 5x5 du cours (somme des coefficients = 98). */
static inline void ti_filtre_gaussien_5x5(
    int M, int N,
    const unsigned char Image[M][N],
    unsigned char Resultat[M][N],
    int modeBord)
{
    const double g[5][5] = {
        {1, 2,  3, 2, 1},
        {2, 6,  8, 6, 2},
        {3, 8, 10, 8, 3},
        {2, 6,  8, 6, 2},
        {1, 2,  3, 2, 1}
    };
    ti_convolution_2D_bord(M, N, Image, Resultat, 5, g, 98.0, 0.0, modeBord);
}

/* Filtre gaussien general : h(x,y) = exp(-(x^2+y^2) / (2 sigma^2)).
   Taille du noyau = 2*ceil(3 sigma)+1 (limitee a 31). */
static inline void ti_filtre_gaussien(
    int M, int N,
    const unsigned char Image[M][N],
    unsigned char Resultat[M][N],
    double sigma, int modeBord)
{
    if (M <= 0 || N <= 0) return;
    if (sigma <= 0.0) {
        for (int y = 0; y < M; ++y)
            for (int x = 0; x < N; ++x)
                Resultat[y][x] = Image[y][x];
        return;
    }
    int r = (int)ceil(3.0 * sigma);
    if (r < 1) r = 1;
    if (r > 15) r = 15;
    int K = 2 * r + 1;
    double noyau[K][K];
    double somme = 0.0;
    for (int ky = 0; ky < K; ++ky)
        for (int kx = 0; kx < K; ++kx) {
            double dx = kx - r, dy = ky - r;
            noyau[ky][kx] = exp(-(dx * dx + dy * dy) / (2.0 * sigma * sigma));
            somme += noyau[ky][kx];
        }
    ti_convolution_2D_bord(M, N, Image, Resultat, K, noyau, somme, 0.0, modeBord);
}

/* Filtres d'ordre (non lineaires) sur fenetre K x K.
   rang : 0 = minimum, 1 = median, 2 = maximum.
   Aux bords seuls les pixels existants sont pris en compte. */
static inline void ti__filtre_ordre(
    int M, int N,
    const unsigned char Image[M][N],
    unsigned char Resultat[M][N],
    int K, int rang)
{
    if (M <= 0 || N <= 0 || K < 1 || K % 2 == 0 || K > 31) return;
    int r = K / 2;
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            if (rang == 1) {
                unsigned int H[256] = {0};
                int nb = 0;
                for (int dy = -r; dy <= r; ++dy)
                    for (int dx = -r; dx <= r; ++dx) {
                        int yy = y + dy, xx = x + dx;
                        if (yy >= 0 && yy < M && xx >= 0 && xx < N) {
                            H[Image[yy][xx]]++;
                            nb++;
                        }
                    }
                /* la mediane est la (nb/2 + 1)-ieme valeur triee */
                int cible = nb / 2 + 1, cumul = 0, v = 0;
                for (v = 0; v < 256; ++v) {
                    cumul += (int)H[v];
                    if (cumul >= cible) break;
                }
                Resultat[y][x] = (unsigned char)(v > 255 ? 255 : v);
            } else {
                int v = (rang == 0) ? 255 : 0;
                for (int dy = -r; dy <= r; ++dy)
                    for (int dx = -r; dx <= r; ++dx) {
                        int yy = y + dy, xx = x + dx;
                        if (yy < 0 || yy >= M || xx < 0 || xx >= N) continue;
                        int p = Image[yy][xx];
                        if (rang == 0 && p < v) v = p;
                        if (rang == 2 && p > v) v = p;
                    }
                Resultat[y][x] = (unsigned char)v;
            }
        }
}

/* Filtre median K x K : tres efficace contre le bruit poivre et sel. */
static inline void ti_filtre_median(int M, int N,
    const unsigned char Image[M][N], unsigned char Resultat[M][N], int K)
{
    ti__filtre_ordre(M, N, Image, Resultat, K, 1);
}

/* Filtre minimum (K = 3 : voisinage V8). Assombrit, elimine le sel. */
static inline void ti_filtre_min(int M, int N,
    const unsigned char Image[M][N], unsigned char Resultat[M][N], int K)
{
    ti__filtre_ordre(M, N, Image, Resultat, K, 0);
}

/* Filtre maximum (K = 3 : voisinage V8). Eclaircit, elimine le poivre. */
static inline void ti_filtre_max(int M, int N,
    const unsigned char Image[M][N], unsigned char Resultat[M][N], int K)
{
    ti__filtre_ordre(M, N, Image, Resultat, K, 2);
}

/* Filtre passe-haut de rehaussement (nettete) :
   [ 0 -1  0 ; -1  5 -1 ; 0 -1  0 ] = image + contours (Laplacien). */
static inline void ti_filtre_rehausseur(int M, int N,
    const unsigned char Image[M][N], unsigned char Resultat[M][N])
{
    const double h[3][3] = { {0, -1, 0}, {-1, 5, -1}, {0, -1, 0} };
    ti_convolution_2D_bord(M, N, Image, Resultat, 3, h, 1.0, 0.0,
                           TI_BORD_REPLICATION);
}

/* =====================================================================
 *  Chapitre 4 : transformee de Fourier (FFT radix 2)
 * ===================================================================== */

/* Plus petite puissance de 2 >= n (taille de "padding"). */
static inline int ti_puissance2_superieure(int n)
{
    int p = 1;
    while (p < n) p <<= 1;
    return p;
}

static inline int ti__est_puissance2(int n)
{
    return n > 0 && (n & (n - 1)) == 0;
}

/* FFT 1D en place. n doit etre une puissance de 2.
   sens = +1 : transformee directe  F(u) = sum f(x) exp(-2i pi ux/n)
   sens = -1 : transformee inverse (resultat divise par n). */
static inline void ti_fft_1D(int n, double re[n], double im[n], int sens)
{
    if (!ti__est_puissance2(n)) return;

    /* 1) permutation par inversion des bits */
    for (int i = 1, j = 0; i < n; ++i) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) {
            double t = re[i]; re[i] = re[j]; re[j] = t;
            t = im[i]; im[i] = im[j]; im[j] = t;
        }
    }

    /* 2) papillons */
    for (int len = 2; len <= n; len <<= 1) {
        int moitie = len / 2;
        double angle = -2.0 * TI_PI / len * (sens >= 0 ? 1.0 : -1.0);
        for (int k = 0; k < moitie; ++k) {
            double wr = cos(angle * k), wi = sin(angle * k);
            for (int i = 0; i < n; i += len) {
                int a = i + k, b = i + k + moitie;
                double tr = re[b] * wr - im[b] * wi;
                double tim = re[b] * wi + im[b] * wr;
                re[b] = re[a] - tr;
                im[b] = im[a] - tim;
                re[a] += tr;
                im[a] += tim;
            }
        }
    }

    if (sens < 0)
        for (int i = 0; i < n; ++i) {
            re[i] /= n;
            im[i] /= n;
        }
}

/* FFT 2D en place (lignes puis colonnes). P et Q puissances de 2. */
static inline void ti_fft_2D(int P, int Q, double re[P][Q], double im[P][Q],
                             int sens)
{
    if (!ti__est_puissance2(P) || !ti__est_puissance2(Q)) return;
    for (int u = 0; u < P; ++u)
        ti_fft_1D(Q, re[u], im[u], sens);

    double *cr = (double *)malloc(sizeof(double) * (size_t)P);
    double *ci = (double *)malloc(sizeof(double) * (size_t)P);
    if (cr && ci) {
        for (int v = 0; v < Q; ++v) {
            for (int u = 0; u < P; ++u) { cr[u] = re[u][v]; ci[u] = im[u][v]; }
            ti_fft_1D(P, cr, ci, sens);
            for (int u = 0; u < P; ++u) { re[u][v] = cr[u]; im[u][v] = ci[u]; }
        }
    }
    free(cr);
    free(ci);
}

/* Echange des quadrants (1 <-> 3, 2 <-> 4) : la composante continue
   F(0,0) se retrouve au centre de l'image du spectre. */
static inline void ti_fft_permuter_quadrants(int P, int Q, double T[P][Q])
{
    int p2 = P / 2, q2 = Q / 2;
    for (int y = 0; y < p2; ++y)
        for (int x = 0; x < Q; ++x) {
            int y2 = y + p2, x2 = (x + q2) % Q;
            double t = T[y][x];
            T[y][x] = T[y2][x2];
            T[y2][x2] = t;
        }
}

/* Image M x N -> plan complexe P x Q complete par des zeros, puis FFT. */
static inline void ti_fft_image(int M, int N, const unsigned char Image[M][N],
    int P, int Q, double re[P][Q], double im[P][Q])
{
    for (int u = 0; u < P; ++u)
        for (int v = 0; v < Q; ++v) {
            re[u][v] = (u < M && v < N) ? Image[u][v] : 0.0;
            im[u][v] = 0.0;
        }
    ti_fft_2D(P, Q, re, im, +1);
}

/* Spectre d'amplitude affichable : log(1 + |F|), quadrants permutes,
   normalise sur [0,255]. */
static inline int ti_spectre_amplitude(int P, int Q,
    const double re[P][Q], const double im[P][Q], unsigned char Resultat[P][Q])
{
    double (*A)[Q] = TI_ALLOUER(double, P, Q);
    if (!A) return -1;
    for (int u = 0; u < P; ++u)
        for (int v = 0; v < Q; ++v)
            A[u][v] = log(1.0 + sqrt(re[u][v] * re[u][v] + im[u][v] * im[u][v]));
    ti_fft_permuter_quadrants(P, Q, A);
    ti_normaliser_reels(P, Q, A, Resultat);
    free(A);
    return 0;
}

/* Spectre d'une image (P, Q = puissances de 2 >= M, N). */
static inline int ti_fourier_spectre(int M, int N,
    const unsigned char Image[M][N], int P, int Q, unsigned char Resultat[P][Q])
{
    if (P < M || Q < N || !ti__est_puissance2(P) || !ti__est_puissance2(Q))
        return -1;
    double (*re)[Q] = TI_ALLOUER(double, P, Q);
    double (*im)[Q] = TI_ALLOUER(double, P, Q);
    int ok = -1;
    if (re && im) {
        ti_fft_image(M, N, Image, P, Q, re, im);
        ok = ti_spectre_amplitude(P, Q, re, im, Resultat);
    }
    free(re);
    free(im);
    return ok;
}

/* Distance d'une frequence (u, v) non centree au point (u0, v0) exprime
   en coordonnees centrees (0,0 = composante continue). */
static inline double ti__distance_frequence(int P, int Q, int u, int v,
                                            double u0, double v0)
{
    double fu = (u < P / 2) ? u : u - P;
    double fv = (v < Q / 2) ? v : v - Q;
    return sqrt((fu - u0) * (fu - u0) + (fv - v0) * (fv - v0));
}

/* Types de filtres frequentiels */
enum {
    TI_FFT_PASSE_BAS = 0,     /* ideal : on garde D <= D0                 */
    TI_FFT_PASSE_HAUT = 1,    /* ideal : on garde D >  D0                 */
    TI_FFT_NOTCH = 2,         /* coupe-bande ponctuel en (u0,v0) et (-u0,-v0),
                                 rayon D0 : supprime un bruit periodique */
    TI_FFT_REHAUSSEMENT = 3   /* image + k * passe-haut(D0)               */
};

/*
 * Filtrage dans le domaine frequentiel :
 *   padding P x Q -> FFT -> masque -> FFT inverse -> recadrage M x N.
 * u0, v0 : position du pic a supprimer (notch) par rapport au centre
 *          du spectre (ligne, colonne).
 * k      : gain du rehaussement.
 * Spectre (P x Q) : si non NULL, recoit le spectre filtre affichable.
 * Le passe-haut (valeurs signees) est normalise min-max pour l'affichage.
 * Retourne 0 si succes, -1 sinon.
 */
static inline int ti_fourier_filtrage(
    int M, int N,
    const unsigned char Image[M][N],
    unsigned char Resultat[M][N],
    int type, double D0, double u0, double v0, double k,
    int P, int Q, unsigned char Spectre[P][Q])
{
    if (M <= 0 || N <= 0 || P < M || Q < N ||
        !ti__est_puissance2(P) || !ti__est_puissance2(Q)) return -1;

    double (*re)[Q] = TI_ALLOUER(double, P, Q);
    double (*im)[Q] = TI_ALLOUER(double, P, Q);
    if (!re || !im) { free(re); free(im); return -1; }

    ti_fft_image(M, N, Image, P, Q, re, im);

    for (int u = 0; u < P; ++u)
        for (int v = 0; v < Q; ++v) {
            double d = ti__distance_frequence(P, Q, u, v, 0.0, 0.0);
            int garder = 1;
            switch (type) {
            case TI_FFT_PASSE_BAS:
                garder = (d <= D0);
                break;
            case TI_FFT_PASSE_HAUT:
            case TI_FFT_REHAUSSEMENT:
                garder = (d > D0);
                break;
            case TI_FFT_NOTCH:
                garder = ti__distance_frequence(P, Q, u, v, u0, v0) > D0 &&
                         ti__distance_frequence(P, Q, u, v, -u0, -v0) > D0;
                break;
            default:
                break;
            }
            if (!garder) { re[u][v] = 0.0; im[u][v] = 0.0; }
        }

    if (Spectre != NULL) ti_spectre_amplitude(P, Q, re, im, Spectre);

    ti_fft_2D(P, Q, re, im, -1);

    if (type == TI_FFT_PASSE_HAUT) {
        double mn = re[0][0], mx = re[0][0];
        for (int y = 0; y < M; ++y)
            for (int x = 0; x < N; ++x) {
                if (re[y][x] < mn) mn = re[y][x];
                if (re[y][x] > mx) mx = re[y][x];
            }
        for (int y = 0; y < M; ++y)
            for (int x = 0; x < N; ++x)
                Resultat[y][x] = (mx > mn)
                    ? ti__borner(255.0 * (re[y][x] - mn) / (mx - mn)) : 0;
    } else if (type == TI_FFT_REHAUSSEMENT) {
        for (int y = 0; y < M; ++y)
            for (int x = 0; x < N; ++x)
                Resultat[y][x] = ti__borner(Image[y][x] + k * re[y][x]);
    } else {
        for (int y = 0; y < M; ++y)
            for (int x = 0; x < N; ++x)
                Resultat[y][x] = ti__borner(re[y][x]);
    }

    free(re);
    free(im);
    return 0;
}

/* =====================================================================
 *  Chapitre 5 : detection de contours
 * ===================================================================== */

enum { TI_ROBERTS = 0, TI_PREWITT = 1, TI_SOBEL = 2, TI_ISOTROPE = 3 };
enum { TI_GRAD_X = 0, TI_GRAD_Y = 1, TI_GRAD_NORME = 2, TI_GRAD_NORME_L1 = 3 };

/*
 * Composantes du gradient (masques appliques par correlation, comme dans
 * le cours) :
 *   Roberts  Gx = [0 1; -1 0]            Gy = [1 0; 0 -1]
 *   Prewitt  Gx = [-1 0 1] x3 lignes      Gy = [-1 -1 -1; 0 0 0; 1 1 1]
 *   Sobel    poids 2 sur l'axe central    Isotrope : poids sqrt(2)
 * Bords : replication.
 */
static inline void ti_gradient(int M, int N, const unsigned char Image[M][N],
    int operateur, double Gx[M][N], double Gy[M][N])
{
    double c = 1.0;
    if (operateur == TI_SOBEL) c = 2.0;
    else if (operateur == TI_ISOTROPE) c = sqrt(2.0);

    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            if (operateur == TI_ROBERTS) {
                int y1 = (y + 1 < M) ? y + 1 : y;
                int x1 = (x + 1 < N) ? x + 1 : x;
                Gx[y][x] = (double)Image[y][x1] - Image[y1][x];
                Gy[y][x] = (double)Image[y][x] - Image[y1][x1];
            } else {
                int ym = y > 0 ? y - 1 : 0, yp = y < M - 1 ? y + 1 : M - 1;
                int xm = x > 0 ? x - 1 : 0, xp = x < N - 1 ? x + 1 : N - 1;
                double a = Image[ym][xm], b = Image[ym][x], d = Image[ym][xp];
                double g = Image[y][xm],                    f = Image[y][xp];
                double h = Image[yp][xm], i = Image[yp][x], j = Image[yp][xp];
                Gx[y][x] = (d + c * f + j) - (a + c * g + h);
                Gy[y][x] = (h + c * i + j) - (a + c * b + d);
            }
        }
}

/* Image de contours : |Gx|, |Gy|, sqrt(Gx^2+Gy^2) ou |Gx|+|Gy|
   (composante = TI_GRAD_X, TI_GRAD_Y, TI_GRAD_NORME, TI_GRAD_NORME_L1). */
static inline int ti_contours_gradient(int M, int N,
    const unsigned char Image[M][N], unsigned char Resultat[M][N],
    int operateur, int composante)
{
    double (*Gx)[N] = TI_ALLOUER(double, M, N);
    double (*Gy)[N] = TI_ALLOUER(double, M, N);
    if (!Gx || !Gy) { free(Gx); free(Gy); return -1; }
    ti_gradient(M, N, Image, operateur, Gx, Gy);
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            double gx = Gx[y][x], gy = Gy[y][x], v;
            switch (composante) {
            case TI_GRAD_X:        v = fabs(gx); break;
            case TI_GRAD_Y:        v = fabs(gy); break;
            case TI_GRAD_NORME_L1: v = fabs(gx) + fabs(gy); break;
            default:               v = sqrt(gx * gx + gy * gy); break;
            }
            Resultat[y][x] = ti__borner(v);
        }
    free(Gx);
    free(Gy);
    return 0;
}

/* Direction du gradient theta = atan2(Gy, Gx) codee sur [1,255]
   (0 = pixel dont la norme est inferieure a seuilNorme). */
static inline int ti_direction_gradient(int M, int N,
    const unsigned char Image[M][N], unsigned char Resultat[M][N],
    int operateur, double seuilNorme)
{
    double (*Gx)[N] = TI_ALLOUER(double, M, N);
    double (*Gy)[N] = TI_ALLOUER(double, M, N);
    if (!Gx || !Gy) { free(Gx); free(Gy); return -1; }
    ti_gradient(M, N, Image, operateur, Gx, Gy);
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            double gx = Gx[y][x], gy = Gy[y][x];
            if (sqrt(gx * gx + gy * gy) < seuilNorme) { Resultat[y][x] = 0; continue; }
            double t = atan2(gy, gx); /* ]-pi, pi] */
            Resultat[y][x] = ti__borner(1.0 + (t + TI_PI) / (2.0 * TI_PI) * 254.0);
        }
    free(Gx);
    free(Gy);
    return 0;
}

/* Seuillage du gradient : contour (255) si norme >= S (ex. S = 25 ou 60). */
static inline int ti_seuillage_gradient(int M, int N,
    const unsigned char Image[M][N], unsigned char Resultat[M][N],
    int operateur, double S)
{
    double (*Gx)[N] = TI_ALLOUER(double, M, N);
    double (*Gy)[N] = TI_ALLOUER(double, M, N);
    if (!Gx || !Gy) { free(Gx); free(Gy); return -1; }
    ti_gradient(M, N, Image, operateur, Gx, Gy);
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            Resultat[y][x] = (sqrt(Gx[y][x] * Gx[y][x] + Gy[y][x] * Gy[y][x]) >= S)
                             ? 255 : 0;
    free(Gx);
    free(Gy);
    return 0;
}

/* Derivee premiere simple : masque [-1 1] (centree = 0) ou [-1 0 1]
   (centree = 1), selon x (axe = 0) ou y (axe = 1). Affiche |derivee|. */
static inline void ti_derivee_simple(int M, int N,
    const unsigned char Image[M][N], unsigned char Resultat[M][N],
    int centree, int axe)
{
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            int a, b;
            if (axe == 0) {
                int xp = x + 1 < N ? x + 1 : N - 1;
                int xm = centree ? (x > 0 ? x - 1 : 0) : x;
                a = Image[y][xm]; b = Image[y][xp];
            } else {
                int yp = y + 1 < M ? y + 1 : M - 1;
                int ym = centree ? (y > 0 ? y - 1 : 0) : y;
                a = Image[ym][x]; b = Image[yp][x];
            }
            Resultat[y][x] = ti__borner(fabs((double)b - a));
        }
}

/* Laplacien (valeurs signees) :
   voisinage 4 : [0 1 0; 1 -4 1; 0 1 0]   voisinage 8 : [1 1 1; 1 -8 1; 1 1 1] */
static inline void ti_laplacien_valeurs(int M, int N,
    const unsigned char Image[M][N], double L[M][N], int voisinage)
{
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            int ym = y > 0 ? y - 1 : 0, yp = y < M - 1 ? y + 1 : M - 1;
            int xm = x > 0 ? x - 1 : 0, xp = x < N - 1 ? x + 1 : N - 1;
            double s = (double)Image[ym][x] + Image[yp][x] + Image[y][xm] + Image[y][xp];
            if (voisinage == 8) {
                s += (double)Image[ym][xm] + Image[ym][xp] + Image[yp][xm] + Image[yp][xp];
                L[y][x] = s - 8.0 * Image[y][x];
            } else {
                L[y][x] = s - 4.0 * Image[y][x];
            }
        }
}

/* Image du Laplacien : |L| borne a [0,255]. */
static inline int ti_laplacien(int M, int N, const unsigned char Image[M][N],
    unsigned char Resultat[M][N], int voisinage)
{
    double (*L)[N] = TI_ALLOUER(double, M, N);
    if (!L) return -1;
    ti_laplacien_valeurs(M, N, Image, L, voisinage);
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            Resultat[y][x] = ti__borner(fabs(L[y][x]));
    free(L);
    return 0;
}

/* Rehaussement : I - k * Laplacien (le centre du masque etant negatif). */
static inline int ti_rehaussement_laplacien(int M, int N,
    const unsigned char Image[M][N], unsigned char Resultat[M][N],
    int voisinage, double k)
{
    double (*L)[N] = TI_ALLOUER(double, M, N);
    if (!L) return -1;
    ti_laplacien_valeurs(M, N, Image, L, voisinage);
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            Resultat[y][x] = ti__borner(Image[y][x] - k * L[y][x]);
    free(L);
    return 0;
}

/* Passages par zero du Laplacien : contour si le signe change avec le
   voisin de droite ou du dessous et que l'ecart depasse seuil. */
static inline int ti_passages_par_zero(int M, int N,
    const unsigned char Image[M][N], unsigned char Resultat[M][N],
    int voisinage, double seuil)
{
    double (*L)[N] = TI_ALLOUER(double, M, N);
    if (!L) return -1;
    ti_laplacien_valeurs(M, N, Image, L, voisinage);
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            int contour = 0;
            if (x + 1 < N && L[y][x] * L[y][x + 1] < 0.0 &&
                fabs(L[y][x] - L[y][x + 1]) > seuil) contour = 1;
            if (y + 1 < M && L[y][x] * L[y + 1][x] < 0.0 &&
                fabs(L[y][x] - L[y + 1][x]) > seuil) contour = 1;
            Resultat[y][x] = contour ? 255 : 0;
        }
    free(L);
    return 0;
}

/* Suppression des non-maxima : amincit les contours a 1 pixel en ne
   gardant que les maxima locaux de la norme dans la direction du gradient. */
static inline int ti_suppression_non_maxima(int M, int N,
    const unsigned char Image[M][N], unsigned char Resultat[M][N], int operateur)
{
    double (*Gx)[N] = TI_ALLOUER(double, M, N);
    double (*Gy)[N] = TI_ALLOUER(double, M, N);
    double (*G)[N]  = TI_ALLOUER(double, M, N);
    if (!Gx || !Gy || !G) { free(Gx); free(Gy); free(G); return -1; }
    ti_gradient(M, N, Image, operateur, Gx, Gy);
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            G[y][x] = sqrt(Gx[y][x] * Gx[y][x] + Gy[y][x] * Gy[y][x]);

    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            double a = atan2(Gy[y][x], Gx[y][x]) * 180.0 / TI_PI;
            if (a < 0) a += 180.0;
            int dy1, dx1;               /* voisin dans le sens du gradient */
            if (a < 22.5 || a >= 157.5) { dy1 = 0; dx1 = 1; }
            else if (a < 67.5)          { dy1 = 1; dx1 = 1; }
            else if (a < 112.5)         { dy1 = 1; dx1 = 0; }
            else                        { dy1 = 1; dx1 = -1; }
            double v1 = 0.0, v2 = 0.0;
            int ya = y + dy1, xa = x + dx1, yb = y - dy1, xb = x - dx1;
            if (ya >= 0 && ya < M && xa >= 0 && xa < N) v1 = G[ya][xa];
            if (yb >= 0 && yb < M && xb >= 0 && xb < N) v2 = G[yb][xb];
            Resultat[y][x] = (G[y][x] >= v1 && G[y][x] >= v2)
                             ? ti__borner(G[y][x]) : 0;
        }
    free(Gx);
    free(Gy);
    free(G);
    return 0;
}

/* --- Transformee de Hough (droites, forme polaire) ---
   rho = x cos(theta) + y sin(theta), theta dans [-90, 90[ degres.
   Accumulateur : nRho = 2*D + 1 lignes (D = diagonale), nTheta colonnes. */

static inline int ti_hough_diagonale(int M, int N)
{
    return (int)ceil(sqrt((double)M * M + (double)N * N));
}

static inline void ti_hough_accumulateur(int M, int N,
    const unsigned char Contours[M][N], int nRho, int nTheta,
    unsigned int Acc[nRho][nTheta])
{
    int D = (nRho - 1) / 2;
    double *ct = (double *)malloc(sizeof(double) * (size_t)nTheta);
    double *st = (double *)malloc(sizeof(double) * (size_t)nTheta);
    for (int r = 0; r < nRho; ++r)
        for (int t = 0; t < nTheta; ++t)
            Acc[r][t] = 0;
    if (!ct || !st) { free(ct); free(st); return; }
    for (int t = 0; t < nTheta; ++t) {
        double th = (-90.0 + t * 180.0 / nTheta) * TI_PI / 180.0;
        ct[t] = cos(th);
        st[t] = sin(th);
    }
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            if (!Contours[y][x]) continue;
            for (int t = 0; t < nTheta; ++t) {
                int r = (int)floor(x * ct[t] + y * st[t] + 0.5) + D;
                if (r >= 0 && r < nRho) Acc[r][t]++;
            }
        }
    free(ct);
    free(st);
}

/* Trace la droite (rho, theta en degres) dans l'image. */
static inline void ti_hough_tracer_droite(int M, int N,
    unsigned char Image[M][N], double rho, double thetaDeg, unsigned char valeur)
{
    double th = thetaDeg * TI_PI / 180.0, c = cos(th), s = sin(th);
    if (fabs(s) > fabs(c)) {
        for (int x = 0; x < N; ++x) {
            int y = (int)floor((rho - x * c) / s + 0.5);
            if (y >= 0 && y < M) Image[y][x] = valeur;
        }
    } else {
        for (int y = 0; y < M; ++y) {
            int x = (int)floor((rho - y * s) / c + 0.5);
            if (x >= 0 && x < N) Image[y][x] = valeur;
        }
    }
}

/*
 * Detection de droites complete :
 *   1) contours = norme de Sobel >= seuilContour
 *   2) accumulateur de Hough
 *   3) les nbDroites pics les plus forts (suppression d'un voisinage)
 *   4) Resultat = image attenuee + droites en blanc
 * rhos[], thetas[], votes[] (taille >= nbDroites) recoivent les droites.
 * AccImage (nRho x nTheta, peut etre NULL) recoit l'accumulateur normalise.
 * Retourne le nombre de droites trouvees (ou -1 en cas d'erreur).
 */
static inline int ti_hough_droites(int M, int N,
    const unsigned char Image[M][N], unsigned char Resultat[M][N],
    double seuilContour, int nbDroites,
    int rhos[], double thetas[], unsigned int votes[],
    int nRho, int nTheta, unsigned char AccImage[nRho][nTheta])
{
    unsigned char (*C)[N] = TI_ALLOUER(unsigned char, M, N);
    unsigned int (*Acc)[nTheta] = TI_ALLOUER(unsigned int, nRho, nTheta);
    if (!C || !Acc) { free(C); free(Acc); return -1; }

    ti_seuillage_gradient(M, N, Image, C, TI_SOBEL, seuilContour);
    ti_hough_accumulateur(M, N, C, nRho, nTheta, Acc);

    unsigned int maxv = 0;
    for (int r = 0; r < nRho; ++r)
        for (int t = 0; t < nTheta; ++t)
            if (Acc[r][t] > maxv) maxv = Acc[r][t];
    if (AccImage != NULL)
        for (int r = 0; r < nRho; ++r)
            for (int t = 0; t < nTheta; ++t)
                AccImage[r][t] = maxv ? ti__borner(255.0 * Acc[r][t] / maxv) : 0;

    int D = (nRho - 1) / 2, trouvees = 0, voisin = 8;
    for (int n = 0; n < nbDroites; ++n) {
        unsigned int best = 0;
        int br = -1, bt = -1;
        for (int r = 0; r < nRho; ++r)
            for (int t = 0; t < nTheta; ++t)
                if (Acc[r][t] > best) { best = Acc[r][t]; br = r; bt = t; }
        if (best == 0) break;
        rhos[trouvees] = br - D;
        thetas[trouvees] = -90.0 + bt * 180.0 / nTheta;
        votes[trouvees] = best;
        trouvees++;
        for (int r = br - voisin; r <= br + voisin; ++r)
            for (int t = bt - voisin; t <= bt + voisin; ++t)
                if (r >= 0 && r < nRho && t >= 0 && t < nTheta) Acc[r][t] = 0;
    }

    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            Resultat[y][x] = (unsigned char)(Image[y][x] / 2);
    for (int i = 0; i < trouvees; ++i)
        ti_hough_tracer_droite(M, N, Resultat, rhos[i], thetas[i], 255);

    free(C);
    free(Acc);
    return trouvees;
}

/* =====================================================================
 *  Chapitre 6 : segmentation
 * ===================================================================== */

/* Seuillage binaire : g = 255 si f >= T, 0 sinon. */
static inline void ti_seuillage(int M, int N, const unsigned char Image[M][N],
    unsigned char Resultat[M][N], int T)
{
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            Resultat[y][x] = (Image[y][x] >= T) ? 255 : 0;
}

/* Multi-seuillage : n seuils croissants -> n+1 classes, affichees avec
   des niveaux de gris regulierement espaces (0, 255/n, ..., 255). */
static inline void ti_seuillage_multiple(int M, int N,
    const unsigned char Image[M][N], unsigned char Resultat[M][N],
    int n, const int seuils[])
{
    if (n < 1) { ti_seuillage(M, N, Image, Resultat, 128); return; }
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            int c = 0;
            for (int i = 0; i < n; ++i)
                if (Image[y][x] >= seuils[i]) c++;
            Resultat[y][x] = ti__borner(255.0 * c / n);
        }
}

/* Seuil automatique = niveau de gris moyen. */
static inline int ti_seuil_moyenne(int M, int N, const unsigned char Image[M][N])
{
    return (int)(ti_luminance(M, N, Image) + 0.5);
}

/* Seuil automatique = (max + min) / 2. */
static inline int ti_seuil_milieu(int M, int N, const unsigned char Image[M][N])
{
    int mn = 255, mx = 0;
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            if (Image[y][x] < mn) mn = Image[y][x];
            if (Image[y][x] > mx) mx = Image[y][x];
        }
    return (mn + mx + 1) / 2;
}

/* Otsu sur un histogramme : on balaye T et on minimise la variance
   intra-classe  sw^2 = P1 s1^2 + P2 s2^2  (classe 1 : i < T, classe 2 : i >= T). */
static inline int ti_otsu_histogramme(const unsigned int H[256])
{
    double total = 0.0, sommeTot = 0.0, carresTot = 0.0;
    int premier = -1;
    for (int i = 0; i < 256; ++i) {
        total += H[i];
        sommeTot += (double)i * H[i];
        carresTot += (double)i * i * H[i];
        if (premier < 0 && H[i]) premier = i;
    }
    if (total == 0.0) return 128;

    double c1 = 0.0, s1 = 0.0, q1 = 0.0, meilleur = -1.0;
    int T = premier;
    for (int t = 1; t < 256; ++t) {
        c1 += H[t - 1];
        s1 += (double)(t - 1) * H[t - 1];
        q1 += (double)(t - 1) * (t - 1) * H[t - 1];
        double c2 = total - c1;
        if (c1 == 0.0 || c2 == 0.0) continue;
        double s2 = sommeTot - s1, q2 = carresTot - q1;
        double m1 = s1 / c1, m2 = s2 / c2;
        double v1 = q1 / c1 - m1 * m1, v2 = q2 / c2 - m2 * m2;
        double sw = (c1 / total) * v1 + (c2 / total) * v2;
        if (meilleur < 0.0 || sw < meilleur) { meilleur = sw; T = t; }
    }
    return T;
}

static inline int ti_seuil_otsu(int M, int N, const unsigned char Image[M][N])
{
    unsigned int H[256];
    ti_calcul_histogramme(M, N, Image, H);
    return ti_otsu_histogramme(H);
}

/* Seuillage d'Otsu. Retourne le seuil T trouve. */
static inline int ti_seuillage_otsu(int M, int N,
    const unsigned char Image[M][N], unsigned char Resultat[M][N])
{
    int T = ti_seuil_otsu(M, N, Image);
    ti_seuillage(M, N, Image, Resultat, T);
    return T;
}

/* Seuillage local adaptatif : l'image est decoupee en blocs taille x taille,
   chaque bloc est seuille avec son propre seuil d'Otsu. Les blocs trop
   homogenes (variance < varianceMin, ex. 100) ne sont pas seuilles
   localement : tout le bloc est classe d'apres sa moyenne et le seuil
   d'Otsu global. Retourne le seuil global. */
static inline int ti_seuillage_local(int M, int N,
    const unsigned char Image[M][N], unsigned char Resultat[M][N],
    int taille, double varianceMin)
{
    if (taille < 2) taille = 2;
    int Tg = ti_seuil_otsu(M, N, Image);
    for (int by = 0; by < M; by += taille)
        for (int bx = 0; bx < N; bx += taille) {
            int ye = by + taille < M ? by + taille : M;
            int xe = bx + taille < N ? bx + taille : N;
            unsigned int H[256] = {0};
            double s = 0.0, q = 0.0, n = 0.0;
            for (int y = by; y < ye; ++y)
                for (int x = bx; x < xe; ++x) {
                    int v = Image[y][x];
                    H[v]++;
                    s += v;
                    q += (double)v * v;
                    n += 1.0;
                }
            double m = s / n, var = q / n - m * m;
            int T = (var < varianceMin) ? -1 : ti_otsu_histogramme(H);
            for (int y = by; y < ye; ++y)
                for (int x = bx; x < xe; ++x) {
                    if (T < 0) Resultat[y][x] = (m >= Tg) ? 255 : 0;
                    else       Resultat[y][x] = (Image[y][x] >= T) ? 255 : 0;
                }
        }
    return Tg;
}

/* K-moyennes sur les niveaux de gris (1 <= k <= 16).
   Les centres sont initialises regulierement entre min et max puis on
   itere (affectation au centre le plus proche / recalcul des moyennes)
   jusqu'a stabilite. Chaque pixel prend la valeur de son centre.
   centres[] (taille k, peut etre NULL) recoit les centres finaux.
   Retourne le nombre d'iterations effectuees. */
static inline int ti_kmeans(int M, int N, const unsigned char Image[M][N],
    unsigned char Resultat[M][N], int k, int iterMax, double centres[])
{
    if (k < 1) k = 1;
    if (k > 16) k = 16;
    if (iterMax < 1) iterMax = 1;
    unsigned int H[256];
    ti_calcul_histogramme(M, N, Image, H);
    int mn = 255, mx = 0;
    for (int i = 0; i < 256; ++i)
        if (H[i]) { if (i < mn) mn = i; if (i > mx) mx = i; }
    if (mn > mx) { mn = 0; mx = 255; }

    double c[16];
    int lab[256];
    for (int j = 0; j < k; ++j) c[j] = mn + (j + 0.5) * (mx - mn) / k;
    for (int i = 0; i < 256; ++i) lab[i] = -1;

    int it = 0;
    for (; it < iterMax; ++it) {
        int change = 0;
        for (int i = 0; i < 256; ++i) {
            int best = 0;
            for (int j = 1; j < k; ++j)
                if (fabs(i - c[j]) < fabs(i - c[best])) best = j;
            if (lab[i] != best) { lab[i] = best; change = 1; }
        }
        double s[16] = {0}, n[16] = {0};
        for (int i = 0; i < 256; ++i) { s[lab[i]] += (double)i * H[i]; n[lab[i]] += H[i]; }
        for (int j = 0; j < k; ++j) if (n[j] > 0) c[j] = s[j] / n[j];
        if (!change) { it++; break; }
    }

    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            Resultat[y][x] = ti__borner(c[lab[Image[y][x]]]);
    if (centres != NULL)
        for (int j = 0; j < k; ++j) centres[j] = c[j];
    return it;
}

/* Union-find (table d'equivalence) */
static inline int ti__racine(int parent[], int i)
{
    while (parent[i] != i) {
        parent[i] = parent[parent[i]];
        i = parent[i];
    }
    return i;
}

/* Division recursive (quadtree) : un bloc est homogene si max-min <= seuil. */
static inline void ti__division(int M, int N, const unsigned char Image[M][N],
    int E[M][N], int y0, int x0, int h, int w, int seuil, int *nb)
{
    int mn = 255, mx = 0;
    for (int y = y0; y < y0 + h; ++y)
        for (int x = x0; x < x0 + w; ++x) {
            if (Image[y][x] < mn) mn = Image[y][x];
            if (Image[y][x] > mx) mx = Image[y][x];
        }
    if (mx - mn <= seuil || (h == 1 && w == 1)) {
        for (int y = y0; y < y0 + h; ++y)
            for (int x = x0; x < x0 + w; ++x)
                E[y][x] = *nb;
        (*nb)++;
        return;
    }
    int h1 = h / 2, w1 = w / 2;
    if (h > 1 && w > 1) {
        ti__division(M, N, Image, E, y0,      x0,      h1,     w1,     seuil, nb);
        ti__division(M, N, Image, E, y0,      x0 + w1, h1,     w - w1, seuil, nb);
        ti__division(M, N, Image, E, y0 + h1, x0,      h - h1, w1,     seuil, nb);
        ti__division(M, N, Image, E, y0 + h1, x0 + w1, h - h1, w - w1, seuil, nb);
    } else if (h > 1) {
        ti__division(M, N, Image, E, y0,      x0, h1,     w, seuil, nb);
        ti__division(M, N, Image, E, y0 + h1, x0, h - h1, w, seuil, nb);
    } else {
        ti__division(M, N, Image, E, y0, x0,      h, w1,     seuil, nb);
        ti__division(M, N, Image, E, y0, x0 + w1, h, w - w1, seuil, nb);
    }
}

/* Division-fusion (split and merge).
   1) Division en quadtree tant que max-min > seuil.
   2) Fusion des regions adjacentes si la region fusionnee reste
      homogene (max-min <= seuil).
   Chaque pixel prend la moyenne de sa region finale.
   Retourne le nombre de regions (ou -1 si erreur memoire). */
static inline int ti_split_and_merge(int M, int N,
    const unsigned char Image[M][N], unsigned char Resultat[M][N], int seuil)
{
    int (*E)[N] = TI_ALLOUER(int, M, N);
    if (!E) return -1;
    int nb = 0;
    ti__division(M, N, Image, E, 0, 0, M, N, seuil, &nb);

    int *parent = (int *)malloc(sizeof(int) * (size_t)nb);
    int *mn = (int *)malloc(sizeof(int) * (size_t)nb);
    int *mx = (int *)malloc(sizeof(int) * (size_t)nb);
    double *somme = (double *)malloc(sizeof(double) * (size_t)nb);
    double *cpt = (double *)malloc(sizeof(double) * (size_t)nb);
    if (!parent || !mn || !mx || !somme || !cpt) {
        free(E); free(parent); free(mn); free(mx); free(somme); free(cpt);
        return -1;
    }
    for (int i = 0; i < nb; ++i) {
        parent[i] = i; mn[i] = 255; mx[i] = 0; somme[i] = 0.0; cpt[i] = 0.0;
    }
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            int r = E[y][x], v = Image[y][x];
            if (v < mn[r]) mn[r] = v;
            if (v > mx[r]) mx[r] = v;
            somme[r] += v;
            cpt[r] += 1.0;
        }

    int regions = nb;
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            for (int k = 0; k < 2; ++k) {
                int yy = y + (k == 1), xx = x + (k == 0);
                if (yy >= M || xx >= N) continue;
                int a = ti__racine(parent, E[y][x]);
                int b = ti__racine(parent, E[yy][xx]);
                if (a == b) continue;
                int lo = mn[a] < mn[b] ? mn[a] : mn[b];
                int hi = mx[a] > mx[b] ? mx[a] : mx[b];
                if (hi - lo > seuil) continue;
                parent[b] = a;
                mn[a] = lo; mx[a] = hi;
                somme[a] += somme[b]; cpt[a] += cpt[b];
                regions--;
            }

    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            int r = ti__racine(parent, E[y][x]);
            Resultat[y][x] = ti__borner(somme[r] / cpt[r]);
        }

    free(E); free(parent); free(mn); free(mx); free(somme); free(cpt);
    return regions;
}

/* Croissance de regions a partir de germes (germesY[i], germesX[i]).
   Un pixel 4-voisin est ajoute si |I - moyenne de la region| <= seuil.
   Resultat : 0 = non affecte ; region i = niveau de gris propre
   (255 s'il n'y a qu'un germe). Retourne le nombre de pixels affectes. */
static inline int ti_croissance_region(int M, int N,
    const unsigned char Image[M][N], unsigned char Resultat[M][N],
    int nbGermes, const int germesY[], const int germesX[], double seuil)
{
    int *file = (int *)malloc(sizeof(int) * (size_t)M * (size_t)N);
    if (!file) return -1;
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            Resultat[y][x] = 0;
    if (nbGermes > 200) nbGermes = 200;

    int total = 0;
    const int dy4[4] = {-1, 1, 0, 0}, dx4[4] = {0, 0, -1, 1};
    for (int g = 0; g < nbGermes; ++g) {
        int gy = germesY[g], gx = germesX[g];
        if (gy < 0 || gy >= M || gx < 0 || gx >= N || Resultat[gy][gx]) continue;
        unsigned char val = (nbGermes == 1) ? 255
                          : (unsigned char)(55 + g * 200 / (nbGermes - 1));
        if (val == 0) val = 1;
        double somme = Image[gy][gx], cpt = 1.0;
        int debut = 0, fin = 0;
        file[fin++] = gy * N + gx;
        Resultat[gy][gx] = val;
        while (debut < fin) {
            int p = file[debut++], py = p / N, px = p % N;
            for (int k = 0; k < 4; ++k) {
                int qy = py + dy4[k], qx = px + dx4[k];
                if (qy < 0 || qy >= M || qx < 0 || qx >= N || Resultat[qy][qx]) continue;
                if (fabs(Image[qy][qx] - somme / cpt) <= seuil) {
                    Resultat[qy][qx] = val;
                    somme += Image[qy][qx];
                    cpt += 1.0;
                    file[fin++] = qy * N + qx;
                }
            }
        }
        total += fin;
    }
    free(file);
    return total;
}

/* =====================================================================
 *  Chapitre 7 : images binaires (pixel objet = valeur non nulle)
 * ===================================================================== */

/* Distances entre deux pixels */
static inline int ti_distance_D4(int y1, int x1, int y2, int x2)
{
    return abs(y1 - y2) + abs(x1 - x2);
}

static inline int ti_distance_D8(int y1, int x1, int y2, int x2)
{
    int a = abs(y1 - y2), b = abs(x1 - x2);
    return a > b ? a : b;
}

static inline double ti_distance_euclidienne(int y1, int x1, int y2, int x2)
{
    double a = y1 - y2, b = x1 - x2;
    return sqrt(a * a + b * b);
}

/* Binarisation : objet (255) si I >= seuil, inverse si inverser != 0. */
static inline void ti_binariser(int M, int N, const unsigned char Image[M][N],
    unsigned char Resultat[M][N], int seuil, int inverser)
{
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            int obj = Image[y][x] >= seuil;
            if (inverser) obj = !obj;
            Resultat[y][x] = obj ? 255 : 0;
        }
}

/* Etiquetage des composantes connexes (connexite 4 ou 8), en deux passes
   avec table d'equivalence. E recoit 0 pour le fond et 1..nb pour les
   objets. Retourne nb (ou -1 si erreur memoire). */
static inline int ti_etiquetage(int M, int N, const unsigned char Image[M][N],
    int E[M][N], int connexite)
{
    int *parent = (int *)malloc(sizeof(int) * ((size_t)M * (size_t)N + 1));
    if (!parent) return -1;
    int nb = 0;
    parent[0] = 0;

    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            if (!Image[y][x]) { E[y][x] = 0; continue; }
            int voisins[4], nv = 0;
            if (x > 0 && E[y][x - 1]) voisins[nv++] = E[y][x - 1];
            if (y > 0 && E[y - 1][x]) voisins[nv++] = E[y - 1][x];
            if (connexite == 8 && y > 0) {
                if (x > 0 && E[y - 1][x - 1]) voisins[nv++] = E[y - 1][x - 1];
                if (x + 1 < N && E[y - 1][x + 1]) voisins[nv++] = E[y - 1][x + 1];
            }
            if (nv == 0) {
                nb++;
                parent[nb] = nb;
                E[y][x] = nb;
                continue;
            }
            int m = ti__racine(parent, voisins[0]);
            for (int i = 1; i < nv; ++i) {
                int r = ti__racine(parent, voisins[i]);
                if (r < m) m = r;
            }
            for (int i = 0; i < nv; ++i) {
                int r = ti__racine(parent, voisins[i]);
                if (r != m) parent[r] = m;
            }
            E[y][x] = m;
        }

    /* renumerotation consecutive 1..K */
    int *num = (int *)calloc((size_t)nb + 1, sizeof(int));
    if (!num) { free(parent); return -1; }
    int K = 0;
    for (int i = 1; i <= nb; ++i) {
        int r = ti__racine(parent, i);
        if (!num[r]) num[r] = ++K;
    }
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            if (E[y][x]) E[y][x] = num[ti__racine(parent, E[y][x])];
    free(parent);
    free(num);
    return K;
}

/* Version image : chaque composante recoit un niveau 1..255 (cyclique). */
static inline int ti_etiquetage_image(int M, int N,
    const unsigned char Image[M][N], unsigned char Resultat[M][N], int connexite)
{
    int (*E)[N] = TI_ALLOUER(int, M, N);
    if (!E) return -1;
    int K = ti_etiquetage(M, N, Image, E, connexite);
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            Resultat[y][x] = E[y][x] ? (unsigned char)(1 + (E[y][x] - 1) % 255) : 0;
    free(E);
    return K;
}

/* Morphologie mathematique avec element structurant 3x3 :
   connexite 4 = croix (V4), connexite 8 = carre (V8).
   Erosion = min, dilatation = max sur l'element structurant (equivalent
   aux definitions binaires sur une image 0/255, et generalise aux
   niveaux de gris). Les pixels hors image sont ignores. */
static inline void ti__morpho(int M, int N, const unsigned char Image[M][N],
    unsigned char Resultat[M][N], int connexite, int dilater)
{
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            int v = Image[y][x];
            for (int dy = -1; dy <= 1; ++dy)
                for (int dx = -1; dx <= 1; ++dx) {
                    if (connexite == 4 && dy != 0 && dx != 0) continue;
                    int yy = y + dy, xx = x + dx;
                    if (yy < 0 || yy >= M || xx < 0 || xx >= N) continue;
                    int p = Image[yy][xx];
                    if (dilater ? p > v : p < v) v = p;
                }
            Resultat[y][x] = (unsigned char)v;
        }
}

static inline void ti_erosion(int M, int N, const unsigned char Image[M][N],
    unsigned char Resultat[M][N], int connexite)
{
    ti__morpho(M, N, Image, Resultat, connexite, 0);
}

static inline void ti_dilatation(int M, int N, const unsigned char Image[M][N],
    unsigned char Resultat[M][N], int connexite)
{
    ti__morpho(M, N, Image, Resultat, connexite, 1);
}

/* Ouverture = erosion puis dilatation (supprime les petits objets). */
static inline int ti_ouverture(int M, int N, const unsigned char Image[M][N],
    unsigned char Resultat[M][N], int connexite)
{
    unsigned char (*T)[N] = TI_ALLOUER(unsigned char, M, N);
    if (!T) return -1;
    ti_erosion(M, N, Image, T, connexite);
    ti_dilatation(M, N, T, Resultat, connexite);
    free(T);
    return 0;
}

/* Fermeture = dilatation puis erosion (bouche les petits trous). */
static inline int ti_fermeture(int M, int N, const unsigned char Image[M][N],
    unsigned char Resultat[M][N], int connexite)
{
    unsigned char (*T)[N] = TI_ALLOUER(unsigned char, M, N);
    if (!T) return -1;
    ti_dilatation(M, N, Image, T, connexite);
    ti_erosion(M, N, T, Resultat, connexite);
    free(T);
    return 0;
}

/* Gradient interne = A - (A erode B). */
static inline int ti_gradient_interne(int M, int N,
    const unsigned char Image[M][N], unsigned char Resultat[M][N], int connexite)
{
    unsigned char (*T)[N] = TI_ALLOUER(unsigned char, M, N);
    if (!T) return -1;
    ti_erosion(M, N, Image, T, connexite);
    ti_soustraction_images(M, N, Image, T, Resultat);
    free(T);
    return 0;
}

/* Gradient externe = (A dilate B) - A. */
static inline int ti_gradient_externe(int M, int N,
    const unsigned char Image[M][N], unsigned char Resultat[M][N], int connexite)
{
    unsigned char (*T)[N] = TI_ALLOUER(unsigned char, M, N);
    if (!T) return -1;
    ti_dilatation(M, N, Image, T, connexite);
    ti_soustraction_images(M, N, T, Image, Resultat);
    free(T);
    return 0;
}

/* Gradient morphologique = (A dilate B) - (A erode B). */
static inline int ti_gradient_morphologique(int M, int N,
    const unsigned char Image[M][N], unsigned char Resultat[M][N], int connexite)
{
    unsigned char (*D)[N] = TI_ALLOUER(unsigned char, M, N);
    unsigned char (*E)[N] = TI_ALLOUER(unsigned char, M, N);
    if (!D || !E) { free(D); free(E); return -1; }
    ti_dilatation(M, N, Image, D, connexite);
    ti_erosion(M, N, Image, E, connexite);
    ti_soustraction_images(M, N, D, E, Resultat);
    free(D);
    free(E);
    return 0;
}

/* Carte de distance D4 (type 4) ou D8 (type 8) de chaque pixel objet au
   fond le plus proche, par balayage aller puis retour (chanfrein).
   Retourne la distance maximale. */
static inline int ti_carte_distance(int M, int N, const unsigned char Image[M][N],
    int D[M][N], int type)
{
    const int INF = M + N + 2;
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            D[y][x] = Image[y][x] ? INF : 0;

    for (int y = 0; y < M; ++y)               /* passe aller */
        for (int x = 0; x < N; ++x) {
            if (!D[y][x]) continue;
            int m = D[y][x];
            if (y > 0 && D[y - 1][x] + 1 < m) m = D[y - 1][x] + 1;
            if (x > 0 && D[y][x - 1] + 1 < m) m = D[y][x - 1] + 1;
            if (type == 8 && y > 0) {
                if (x > 0 && D[y - 1][x - 1] + 1 < m) m = D[y - 1][x - 1] + 1;
                if (x + 1 < N && D[y - 1][x + 1] + 1 < m) m = D[y - 1][x + 1] + 1;
            }
            D[y][x] = m;
        }
    int maxd = 0;
    for (int y = M - 1; y >= 0; --y)          /* passe retour */
        for (int x = N - 1; x >= 0; --x) {
            if (!D[y][x]) continue;
            int m = D[y][x];
            if (y + 1 < M && D[y + 1][x] + 1 < m) m = D[y + 1][x] + 1;
            if (x + 1 < N && D[y][x + 1] + 1 < m) m = D[y][x + 1] + 1;
            if (type == 8 && y + 1 < M) {
                if (x + 1 < N && D[y + 1][x + 1] + 1 < m) m = D[y + 1][x + 1] + 1;
                if (x > 0 && D[y + 1][x - 1] + 1 < m) m = D[y + 1][x - 1] + 1;
            }
            D[y][x] = m;
        }
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            if (D[y][x] >= INF) D[y][x] = 0;   /* aucun fond dans l'image */
            if (D[y][x] > maxd) maxd = D[y][x];
        }
    return maxd;
}

/* Seuillage par hysteresis : pixels >= haut gardes, puis ajout des
   pixels >= bas 8-connexes a un pixel deja garde. */
static inline int ti_seuillage_hysteresis(int M, int N,
    const unsigned char Image[M][N], unsigned char Resultat[M][N], int bas, int haut)
{
    int *pile = (int *)malloc(sizeof(int) * (size_t)M * (size_t)N);
    if (!pile) return -1;
    int n = 0;
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            Resultat[y][x] = 0;
        }
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            if (Image[y][x] < haut || Resultat[y][x]) continue;
            Resultat[y][x] = 255;
            pile[n++] = y * N + x;
            while (n > 0) {
                int p = pile[--n], py = p / N, px = p % N;
                for (int dy = -1; dy <= 1; ++dy)
                    for (int dx = -1; dx <= 1; ++dx) {
                        int qy = py + dy, qx = px + dx;
                        if (qy < 0 || qy >= M || qx < 0 || qx >= N) continue;
                        if (Resultat[qy][qx] || Image[qy][qx] < bas) continue;
                        Resultat[qy][qx] = 255;
                        pile[n++] = qy * N + qx;
                    }
            }
        }
    free(pile);
    return 0;
}

/* Detecteur complet : lissage gaussien + Sobel + suppression des
   non-maxima + hysteresis (enchainement des notions du cours). */
static inline int ti_canny(int M, int N, const unsigned char Image[M][N],
    unsigned char Resultat[M][N], double sigma, int bas, int haut)
{
    unsigned char (*L)[N] = TI_ALLOUER(unsigned char, M, N);
    unsigned char (*G)[N] = TI_ALLOUER(unsigned char, M, N);
    if (!L || !G) { free(L); free(G); return -1; }
    ti_filtre_gaussien(M, N, Image, L, sigma, TI_BORD_REPLICATION);
    int ok = ti_suppression_non_maxima(M, N, L, G, TI_SOBEL);
    if (ok == 0) ok = ti_seuillage_hysteresis(M, N, G, Resultat, bas, haut);
    free(L);
    free(G);
    return ok;
}

/* --- Code de Freeman (8-connexite) ---
   0 = E, 1 = NE, 2 = N, 3 = NO, 4 = O, 5 = SO, 6 = S, 7 = SE
   (y croit vers le bas, donc "N" = ligne precedente). */

static inline int ti__freeman_dx(int d)
{
    const int DX[8] = {1, 1, 0, -1, -1, -1, 0, 1};
    return DX[d & 7];
}

static inline int ti__freeman_dy(int d)
{
    const int DY[8] = {0, -1, -1, -1, 0, 1, 1, 1};
    return DY[d & 7];
}

static inline int ti__freeman_direction(int dx, int dy)
{
    for (int d = 0; d < 8; ++d)
        if (ti__freeman_dx(d) == dx && ti__freeman_dy(d) == dy) return d;
    return 0;
}

/*
 * Code de Freeman du contour exterieur du premier objet rencontre
 * (pixel le plus en haut a gauche), parcouru dans le sens horaire
 * (suivi de Moore, critere d'arret de Jacob).
 * code[] recoit au plus capacite directions ; (yDepart, xDepart) le
 * pixel de depart (-1 si l'image est vide). Retourne la longueur.
 */
static inline int ti_code_freeman(int M, int N, const unsigned char Image[M][N],
    int capacite, int code[], int *yDepart, int *xDepart)
{
    int y0 = -1, x0 = -1;
    for (int y = 0; y < M && y0 < 0; ++y)
        for (int x = 0; x < N; ++x)
            if (Image[y][x]) { y0 = y; x0 = x; break; }
    if (yDepart) *yDepart = y0;
    if (xDepart) *xDepart = x0;
    if (y0 < 0) return 0;

    int y = y0, x = x0, retour = 4;   /* le voisin Ouest est du fond */
    int len = 0, premier = -1;
    long garde = 4L * M * N + 8;
    while (garde-- > 0) {
        int d = -1;
        for (int k = 1; k <= 8; ++k) {          /* sens horaire */
            int dd = (retour - k + 16) % 8;
            int ny = y + ti__freeman_dy(dd), nx = x + ti__freeman_dx(dd);
            if (ny >= 0 && ny < M && nx >= 0 && nx < N && Image[ny][nx]) {
                d = dd;
                break;
            }
        }
        if (d < 0) break;                               /* pixel isole */
        if (y == y0 && x == x0 && len > 0 && d == premier) break;
        if (len >= capacite) break;
        if (len == 0) premier = d;
        code[len++] = d;
        int b = (d + 1) % 8;   /* dernier voisin de fond examine */
        int bx = ti__freeman_dx(b) - ti__freeman_dx(d);
        int by = ti__freeman_dy(b) - ti__freeman_dy(d);
        x += ti__freeman_dx(d);
        y += ti__freeman_dy(d);
        retour = ti__freeman_direction(bx, by);
    }
    return len;
}

/* Dessine un contour decrit par son code de Freeman. */
static inline void ti_dessiner_freeman(int M, int N, unsigned char Image[M][N],
    int y0, int x0, int longueur, const int code[], unsigned char valeur)
{
    int y = y0, x = x0;
    if (y >= 0 && y < M && x >= 0 && x < N) Image[y][x] = valeur;
    for (int i = 0; i < longueur; ++i) {
        y += ti__freeman_dy(code[i]);
        x += ti__freeman_dx(code[i]);
        if (y >= 0 && y < M && x >= 0 && x < N) Image[y][x] = valeur;
    }
}

/* Squelettisation (amincissement de Zhang-Suen) d'une image binaire :
   reduit les objets a des lignes de 1 pixel d'epaisseur.
   Retourne le nombre d'iterations. */
static inline int ti_squelette(int M, int N, const unsigned char Image[M][N],
    unsigned char Resultat[M][N])
{
    unsigned char (*S)[N] = TI_ALLOUER(unsigned char, M, N);
    if (!S) return -1;
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            Resultat[y][x] = Image[y][x] ? 1 : 0;

    int iterations = 0, change = 1;
    while (change && iterations < 1000) {
        change = 0;
        iterations++;
        for (int passe = 0; passe < 2; ++passe) {
            for (int y = 0; y < M; ++y)
                for (int x = 0; x < N; ++x) {
                    S[y][x] = 0;
                    if (!Resultat[y][x]) continue;
                    /* P2..P9 : N, NE, E, SE, S, SO, O, NO */
                    int p[8];
                    const int vy[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
                    const int vx[8] = {0, 1, 1, 1, 0, -1, -1, -1};
                    int B = 0;
                    for (int k = 0; k < 8; ++k) {
                        int yy = y + vy[k], xx = x + vx[k];
                        p[k] = (yy >= 0 && yy < M && xx >= 0 && xx < N) ? Resultat[yy][xx] : 0;
                        B += p[k];
                    }
                    int A = 0;
                    for (int k = 0; k < 8; ++k)
                        if (!p[k] && p[(k + 1) % 8]) A++;
                    if (B < 2 || B > 6 || A != 1) continue;
                    if (passe == 0) {
                        if (p[0] * p[2] * p[4] != 0) continue;
                        if (p[2] * p[4] * p[6] != 0) continue;
                    } else {
                        if (p[0] * p[2] * p[6] != 0) continue;
                        if (p[0] * p[4] * p[6] != 0) continue;
                    }
                    S[y][x] = 1;
                }
            for (int y = 0; y < M; ++y)
                for (int x = 0; x < N; ++x)
                    if (S[y][x]) { Resultat[y][x] = 0; change = 1; }
        }
    }
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            Resultat[y][x] = Resultat[y][x] ? 255 : 0;
    free(S);
    return iterations;
}

/* =====================================================================
 *  Chapitre 8 : texture
 * ===================================================================== */

/* --- (1) Statistiques du premier ordre (histogramme) --- */

typedef struct {
    double moyenne;        /* moment d'ordre 1                              */
    double variance;       /* moment centre d'ordre 2                       */
    double ecart_type;
    double skewness;       /* moment centre d'ordre 3 (formule du cours)    */
    double kurtosis;       /* moment centre d'ordre 4 (formule du cours)    */
    double skewness_norm;  /* mu3 / sigma^3 (sans unite, ex. 0.25, -1.15)  */
    double kurtosis_norm;  /* mu4 / sigma^4 - 3 (sans unite)                */
    double rugosite;       /* R = 1 - 1 / (1 + sigma^2 / 255^2)             */
    double uniformite;     /* U = somme p(i)^2                              */
    double entropie;       /* e = - somme p(i) log2 p(i)                    */
} TiStatsTexture;

/* Statistiques calculees a partir d'un histogramme de 256 niveaux. */
static inline void ti_stats_histogramme(const unsigned int H[256], TiStatsTexture *s)
{
    double n = 0.0, m = 0.0;
    memset(s, 0, sizeof *s);
    for (int i = 0; i < 256; ++i) { n += H[i]; m += (double)i * H[i]; }
    if (n == 0.0) return;
    m /= n;
    double m2 = 0.0, m3 = 0.0, m4 = 0.0, u = 0.0, e = 0.0;
    for (int i = 0; i < 256; ++i) {
        if (!H[i]) continue;
        double p = H[i] / n, d = i - m;
        m2 += p * d * d;
        m3 += p * d * d * d;
        m4 += p * d * d * d * d;
        u += p * p;
        e -= p * log2(p);
    }
    s->moyenne = m;
    s->variance = m2;
    s->ecart_type = sqrt(m2);
    s->skewness = m3;
    s->kurtosis = m4;
    s->skewness_norm = (m2 > 0.0) ? m3 / pow(m2, 1.5) : 0.0;
    s->kurtosis_norm = (m2 > 0.0) ? m4 / (m2 * m2) - 3.0 : 0.0;
    s->rugosite = 1.0 - 1.0 / (1.0 + m2 / (255.0 * 255.0));
    s->uniformite = u;
    s->entropie = e;
}

static inline void ti_stats_premier_ordre(int M, int N,
    const unsigned char Image[M][N], TiStatsTexture *s)
{
    unsigned int H[256];
    ti_calcul_histogramme(M, N, Image, H);
    ti_stats_histogramme(H, s);
}

enum {
    TI_TEX_MOYENNE = 0, TI_TEX_VARIANCE = 1, TI_TEX_SKEWNESS = 2,
    TI_TEX_KURTOSIS = 3, TI_TEX_ENTROPIE = 4, TI_TEX_UNIFORMITE = 5
};

/* Carte de texture locale : la mesure choisie est calculee dans une
   fenetre taille x taille autour de chaque pixel, puis normalisee sur
   [0,255]. Utile pour voir quelles zones ont la meme texture. */
static inline int ti_carte_texture(int M, int N, const unsigned char Image[M][N],
    unsigned char Resultat[M][N], int taille, int mesure)
{
    if (taille < 3) taille = 3;
    if (taille % 2 == 0) taille++;
    int r = taille / 2;
    double (*C)[N] = TI_ALLOUER(double, M, N);
    if (!C) return -1;
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            unsigned int H[256] = {0};
            for (int dy = -r; dy <= r; ++dy)
                for (int dx = -r; dx <= r; ++dx) {
                    int yy = y + dy, xx = x + dx;
                    if (yy >= 0 && yy < M && xx >= 0 && xx < N) H[Image[yy][xx]]++;
                }
            TiStatsTexture s;
            ti_stats_histogramme(H, &s);
            double v;
            switch (mesure) {
            case TI_TEX_MOYENNE:    v = s.moyenne; break;
            case TI_TEX_SKEWNESS:   v = s.skewness_norm; break;
            case TI_TEX_KURTOSIS:   v = s.kurtosis_norm; break;
            case TI_TEX_ENTROPIE:   v = s.entropie; break;
            case TI_TEX_UNIFORMITE: v = s.uniformite; break;
            default:                v = s.variance; break;
            }
            C[y][x] = v;
        }
    ti_normaliser_reels(M, N, C, Resultat);
    free(C);
    return 0;
}

/* --- Distance du Chi2 entre histogrammes normalises (K classes) ---
   chi2(hi, hj) = 1/2 somme (hi(m) - hj(m))^2 / (hi(m) + hj(m)), dans [0,1]. */
static inline double ti_distance_chi2(int K, const double h1[], const double h2[])
{
    double d = 0.0;
    for (int m = 0; m < K; ++m) {
        double s = h1[m] + h2[m];
        if (s > 0.0) d += (h1[m] - h2[m]) * (h1[m] - h2[m]) / s;
    }
    return 0.5 * d;
}

/* Histogramme normalise a K classes d'une fenetre centree en (yc, xc). */
static inline void ti_histogramme_fenetre(int M, int N, const unsigned char Image[M][N],
    int yc, int xc, int taille, int K, double h[])
{
    int r = taille / 2;
    double n = 0.0;
    for (int m = 0; m < K; ++m) h[m] = 0.0;
    for (int y = yc - r; y <= yc + r; ++y)
        for (int x = xc - r; x <= xc + r; ++x)
            if (y >= 0 && y < M && x >= 0 && x < N) {
                h[Image[y][x] * K / 256] += 1.0;
                n += 1.0;
            }
    if (n > 0.0)
        for (int m = 0; m < K; ++m) h[m] /= n;
}

/* Carte de similarite : distance du Chi2 entre l'histogramme local de
   chaque pixel et celui d'une fenetre de reference (refY, refX).
   Noir = meme texture que la reference, blanc = texture differente. */
static inline int ti_carte_chi2(int M, int N, const unsigned char Image[M][N],
    unsigned char Resultat[M][N], int refY, int refX, int taille, int K)
{
    if (K < 2) K = 2;
    if (K > 256) K = 256;
    double *ref = (double *)malloc(sizeof(double) * (size_t)K);
    double *h = (double *)malloc(sizeof(double) * (size_t)K);
    if (!ref || !h) { free(ref); free(h); return -1; }
    ti_histogramme_fenetre(M, N, Image, refY, refX, taille, K, ref);
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            ti_histogramme_fenetre(M, N, Image, y, x, taille, K, h);
            Resultat[y][x] = ti__borner(255.0 * ti_distance_chi2(K, ref, h));
        }
    free(ref);
    free(h);
    return 0;
}

/* --- (2) Matrices de co-occurrence (Haralick) ---
   Directions du cours : 0 = vers la droite, 45 = diagonale vers le bas
   a droite, 90 = vers le bas, 135 = diagonale vers le bas a gauche. */

static inline void ti__decalage_cooccurrence(int angle, int d, int *dy, int *dx)
{
    switch (angle) {
    case 45:  *dy = d; *dx = d;  break;
    case 90:  *dy = d; *dx = 0;  break;
    case 135: *dy = d; *dx = -d; break;
    default:  *dy = 0; *dx = d;  break;
    }
}

/* Matrice de co-occurrence Ng x Ng normalisee (somme = 1) pour une
   distance et une direction. Si quantifier != 0, les niveaux 0..255
   sont ramenes a Ng niveaux (I * Ng / 256) ; sinon l'image doit deja
   contenir des niveaux dans [0, Ng-1]. Retourne le nombre de couples. */
static inline int ti_cooccurrence(int M, int N, const unsigned char Image[M][N],
    int Ng, int quantifier, int distance, int angle, double P[Ng][Ng])
{
    int dy, dx, total = 0;
    ti__decalage_cooccurrence(angle, distance, &dy, &dx);
    for (int i = 0; i < Ng; ++i)
        for (int j = 0; j < Ng; ++j)
            P[i][j] = 0.0;
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            int y2 = y + dy, x2 = x + dx;
            if (y2 < 0 || y2 >= M || x2 < 0 || x2 >= N) continue;
            int a = quantifier ? Image[y][x] * Ng / 256 : Image[y][x];
            int b = quantifier ? Image[y2][x2] * Ng / 256 : Image[y2][x2];
            if (a >= Ng || b >= Ng) continue;
            P[a][b] += 1.0;
            total++;
        }
    if (total > 0)
        for (int i = 0; i < Ng; ++i)
            for (int j = 0; j < Ng; ++j)
                P[i][j] /= total;
    return total;
}

typedef struct {
    double moyenne;      /* somme i p(i,j)                       */
    double variance;     /* somme (i - moyenne)^2 p(i,j)         */
    double energie;      /* somme p(i,j)^2                       */
    double inertie;      /* contraste : somme (i - j)^2 p(i,j)   */
    double entropie;     /* - somme p log2 p                     */
    double mdi;          /* moment differentiel inverse :
                            somme p(i,j) / (1 + (i - j)^2)       */
} TiHaralick;

/* Parametres de Haralick d'une matrice normalisee. Remarque : la
   diapositive ecrit MOYENNE = somme p(i,j), qui vaut toujours 1 ; on
   utilise la moyenne ponderee par i, definition habituelle. */
static inline void ti_haralick(int Ng, const double P[Ng][Ng], TiHaralick *h)
{
    memset(h, 0, sizeof *h);
    for (int i = 0; i < Ng; ++i)
        for (int j = 0; j < Ng; ++j) h->moyenne += i * P[i][j];
    for (int i = 0; i < Ng; ++i)
        for (int j = 0; j < Ng; ++j) {
            double p = P[i][j];
            if (p <= 0.0) continue;
            h->variance += (i - h->moyenne) * (i - h->moyenne) * p;
            h->energie += p * p;
            h->inertie += (double)(i - j) * (i - j) * p;
            h->entropie -= p * log2(p);
            h->mdi += p / (1.0 + (double)(i - j) * (i - j));
        }
}

/* Image de la matrice (log(1 + 10^4 p) normalise) pour la visualiser. */
static inline void ti_cooccurrence_image(int Ng, const double P[Ng][Ng],
    unsigned char Resultat[Ng][Ng])
{
    double mx = 0.0;
    for (int i = 0; i < Ng; ++i)
        for (int j = 0; j < Ng; ++j)
            if (P[i][j] > mx) mx = P[i][j];
    for (int i = 0; i < Ng; ++i)
        for (int j = 0; j < Ng; ++j)
            Resultat[i][j] = (mx > 0.0)
                ? ti__borner(255.0 * log(1.0 + 1e4 * P[i][j]) / log(1.0 + 1e4 * mx)) : 0;
}

enum { TI_HAR_ENERGIE = 0, TI_HAR_INERTIE = 1, TI_HAR_ENTROPIE = 2, TI_HAR_MDI = 3 };

/* Carte locale d'un parametre de Haralick (fenetre taille x taille,
   Ng <= 16 niveaux pour limiter le temps de calcul). */
static inline int ti_carte_haralick(int M, int N, const unsigned char Image[M][N],
    unsigned char Resultat[M][N], int taille, int Ng, int distance, int angle, int mesure)
{
    if (Ng < 2) Ng = 2;
    if (Ng > 16) Ng = 16;
    if (taille < 3) taille = 3;
    int r = taille / 2, dy, dx;
    ti__decalage_cooccurrence(angle, distance, &dy, &dx);
    double (*C)[N] = TI_ALLOUER(double, M, N);
    unsigned char (*Q)[N] = TI_ALLOUER(unsigned char, M, N);
    if (!C || !Q) { free(C); free(Q); return -1; }
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            Q[y][x] = (unsigned char)(Image[y][x] * Ng / 256);

    double P[16][16];
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            double n = 0.0;
            for (int i = 0; i < Ng; ++i)
                for (int j = 0; j < Ng; ++j) P[i][j] = 0.0;
            for (int yy = y - r; yy <= y + r; ++yy)
                for (int xx = x - r; xx <= x + r; ++xx) {
                    int y2 = yy + dy, x2 = xx + dx;
                    if (yy < 0 || yy >= M || xx < 0 || xx >= N) continue;
                    if (y2 < 0 || y2 >= M || x2 < 0 || x2 >= N) continue;
                    P[Q[yy][xx]][Q[y2][x2]] += 1.0;
                    n += 1.0;
                }
            double v = 0.0;
            for (int i = 0; i < Ng; ++i)
                for (int j = 0; j < Ng; ++j) {
                    if (P[i][j] <= 0.0) continue;
                    double p = P[i][j] / n;
                    switch (mesure) {
                    case TI_HAR_INERTIE:  v += (double)(i - j) * (i - j) * p; break;
                    case TI_HAR_ENTROPIE: v -= p * log2(p); break;
                    case TI_HAR_MDI:      v += p / (1.0 + (double)(i - j) * (i - j)); break;
                    default:              v += p * p; break;
                    }
                }
            C[y][x] = v;
        }
    ti_normaliser_reels(M, N, C, Resultat);
    free(C);
    free(Q);
    return 0;
}

/* --- (3) Analyse frequentielle : filtres de Gabor ---
   Gs(x,y) = cos(2 pi (x cos t + y sin t) / lambda) exp(-(x^2+y^2) / 2 sigma^2)
   Ga(x,y) = sin(...)                              exp(...)
   La moyenne de Gs est retiree pour que les zones uniformes ne repondent
   pas. norme^2 = reel^2 + imaginaire^2. */

enum { TI_GABOR_REEL = 0, TI_GABOR_IMAGINAIRE = 1, TI_GABOR_NORME2 = 2 };

static inline int ti_gabor_rayon(double sigma)
{
    int r = (int)ceil(3.0 * sigma);
    if (r < 1) r = 1;
    if (r > 20) r = 20;
    return r;
}

/* Noyaux de Gabor (taille K = 2 * ti_gabor_rayon(sigma) + 1). */
static inline void ti_noyau_gabor(int K, double sigma, double lambda, double thetaDeg,
    double Gs[K][K], double Ga[K][K])
{
    int r = K / 2;
    double t = thetaDeg * TI_PI / 180.0, c = cos(t), s = sin(t), moy = 0.0, poids = 0.0;
    for (int i = 0; i < K; ++i)
        for (int j = 0; j < K; ++j) {
            double x = j - r, y = i - r;
            double g = exp(-(x * x + y * y) / (2.0 * sigma * sigma));
            double a = 2.0 * TI_PI * (x * c + y * s) / lambda;
            Gs[i][j] = g * cos(a);
            Ga[i][j] = g * sin(a);
            moy += Gs[i][j];
            poids += g;
        }
    for (int i = 0; i < K; ++i)               /* composante continue nulle */
        for (int j = 0; j < K; ++j) {
            double x = j - r, y = i - r;
            Gs[i][j] -= moy / poids * exp(-(x * x + y * y) / (2.0 * sigma * sigma));
        }
}

/* Filtre de Gabor applique a l'image. Affichage : partie reelle,
   imaginaire ou norme^2 (normalisees sur [0,255]). moyenne et ecart
   (peuvent etre NULL) recoivent les statistiques de la norme^2, qui
   forment le vecteur de caracteristiques de la texture. */
static inline int ti_filtre_gabor(int M, int N, const unsigned char Image[M][N],
    unsigned char Resultat[M][N], double sigma, double lambda, double thetaDeg,
    int affichage, double *moyenne, double *ecart)
{
    if (sigma <= 0.0 || lambda <= 0.0) return -1;
    int r = ti_gabor_rayon(sigma), K = 2 * r + 1;
    double (*Gs)[K] = TI_ALLOUER(double, K, K);
    double (*Ga)[K] = TI_ALLOUER(double, K, K);
    double (*V)[N] = TI_ALLOUER(double, M, N);
    if (!Gs || !Ga || !V) { free(Gs); free(Ga); free(V); return -1; }
    ti_noyau_gabor(K, sigma, lambda, thetaDeg, Gs, Ga);

    double s1 = 0.0, s2 = 0.0;
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            double re = 0.0, im = 0.0;
            for (int i = 0; i < K; ++i) {
                int yy = y + i - r;
                if (yy < 0) yy = 0;
                if (yy >= M) yy = M - 1;
                for (int j = 0; j < K; ++j) {
                    int xx = x + j - r;
                    if (xx < 0) xx = 0;
                    if (xx >= N) xx = N - 1;
                    re += Gs[i][j] * Image[yy][xx];
                    im += Ga[i][j] * Image[yy][xx];
                }
            }
            double n2 = re * re + im * im;
            s1 += n2;
            s2 += n2 * n2;
            V[y][x] = (affichage == TI_GABOR_REEL) ? re
                    : (affichage == TI_GABOR_IMAGINAIRE) ? im : n2;
        }
    double n = (double)M * N, m = s1 / n;
    if (moyenne) *moyenne = m;
    if (ecart) *ecart = sqrt(fmax(0.0, s2 / n - m * m));
    ti_normaliser_reels(M, N, V, Resultat);
    free(Gs);
    free(Ga);
    free(V);
    return 0;
}

/* Image du noyau (partie 0 = reelle, 1 = imaginaire) pour le visualiser. */
static inline int ti_noyau_gabor_image(int K, double sigma, double lambda,
    double thetaDeg, int partie, unsigned char R[K][K])
{
    double (*Gs)[K] = TI_ALLOUER(double, K, K);
    double (*Ga)[K] = TI_ALLOUER(double, K, K);
    if (!Gs || !Ga) { free(Gs); free(Ga); return -1; }
    ti_noyau_gabor(K, sigma, lambda, thetaDeg, Gs, Ga);
    double mx = 1e-12;
    for (int i = 0; i < K; ++i)
        for (int j = 0; j < K; ++j)
            mx = fmax(mx, fabs(partie ? Ga[i][j] : Gs[i][j]));
    for (int i = 0; i < K; ++i)
        for (int j = 0; j < K; ++j)
            R[i][j] = ti__borner(127.5 + 127.5 * (partie ? Ga[i][j] : Gs[i][j]) / mx);
    free(Gs);
    free(Ga);
    return 0;
}

/* --- Comparaison de textures par vecteurs de caracteristiques --- */

#define TI_NB_CARACTERISTIQUES 8

/* v = [moyenne, ecart-type, skewness, kurtosis, entropie,
        energie, inertie, MDI (co-occurrence 16 niveaux, d = 1, 0 deg)] */
static inline void ti_vecteur_texture(int M, int N, const unsigned char Image[M][N],
    double v[TI_NB_CARACTERISTIQUES])
{
    TiStatsTexture s;
    TiHaralick h;
    double P[16][16];
    ti_stats_premier_ordre(M, N, Image, &s);
    ti_cooccurrence(M, N, Image, 16, 1, 1, 0, P);
    ti_haralick(16, P, &h);
    v[0] = s.moyenne;
    v[1] = s.ecart_type;
    v[2] = s.skewness_norm;
    v[3] = s.kurtosis_norm;
    v[4] = s.entropie;
    v[5] = h.energie;
    v[6] = h.inertie;
    v[7] = h.mdi;
}

static inline double ti_distance_vecteurs(int n, const double a[], const double b[])
{
    double d = 0.0;
    for (int i = 0; i < n; ++i) d += (a[i] - b[i]) * (a[i] - b[i]);
    return sqrt(d);
}

/* --- Echelle : pyramide d'images ---
   Reduction de moitie (M/2 x N/2). Sans lissage, on garde un pixel sur
   deux : les hautes frequences se replient (aliasing, moire). Avec
   lissage, on applique d'abord le gaussien 5x5 du cours (filtre
   anti-repliement), principe de la pyramide gaussienne. */
static inline int ti_reduction_moitie(int M, int N, const unsigned char Image[M][N],
    int Mr, int Nr, unsigned char R[Mr][Nr], int lisser)
{
    if (Mr != M / 2 || Nr != N / 2 || Mr < 1 || Nr < 1) return -1;
    const unsigned char (*S)[N] = Image;
    unsigned char (*L)[N] = NULL;
    if (lisser) {
        L = TI_ALLOUER(unsigned char, M, N);
        if (!L) return -1;
        ti_filtre_gaussien_5x5(M, N, Image, L, TI_BORD_REPLICATION);
        S = (const unsigned char (*)[N])L;
    }
    for (int y = 0; y < Mr; ++y)
        for (int x = 0; x < Nr; ++x)
            R[y][x] = S[2 * y][2 * x];
    free(L);
    return 0;
}

/* --- (4) Synthese de texture (optionnel dans le cours) --- */

enum {
    TI_SYNTH_REPETITION = 0,   /* simple copier-coller periodique           */
    TI_SYNTH_ALEATOIRE = 1,    /* blocs pris au hasard, juxtaposes          */
    TI_SYNTH_QUILTING = 2      /* recouvrement + frontiere d'erreur minimale
                                  (Efros et Freeman, 2001)                  */
};

/* Coupe d'erreur minimale verticale dans une zone h x o (programmation
   dynamique) : chemin[i] = premiere colonne a prendre du nouveau bloc. */
static inline void ti__coupe_minimale(int h, int o, const double E[], int chemin[])
{
    double *C = (double *)malloc(sizeof(double) * (size_t)h * (size_t)o);
    if (!C) { for (int i = 0; i < h; ++i) chemin[i] = o / 2; return; }
    for (int j = 0; j < o; ++j) C[j] = E[j];
    for (int i = 1; i < h; ++i)
        for (int j = 0; j < o; ++j) {
            double m = C[(i - 1) * o + j];
            if (j > 0 && C[(i - 1) * o + j - 1] < m) m = C[(i - 1) * o + j - 1];
            if (j + 1 < o && C[(i - 1) * o + j + 1] < m) m = C[(i - 1) * o + j + 1];
            C[i * o + j] = E[i * o + j] + m;
        }
    int j = 0;
    for (int k = 1; k < o; ++k)
        if (C[(h - 1) * o + k] < C[(h - 1) * o + j]) j = k;
    chemin[h - 1] = j;
    for (int i = h - 2; i >= 0; --i) {
        int b = j;
        if (j > 0 && C[i * o + j - 1] < C[i * o + b]) b = j - 1;
        if (j + 1 < o && C[i * o + j + 1] < C[i * o + b]) b = j + 1;
        j = b;
        chemin[i] = j;
    }
    free(C);
}

/*
 * Genere une texture Mo x No a partir de l'echantillon M x N.
 * bloc : taille des blocs ; recouvrement : largeur de la zone commune
 * (methode QUILTING). graine : germe du generateur aleatoire.
 * Retourne 0 si succes.
 */
static inline int ti_synthese_texture(int M, int N, const unsigned char Ech[M][N],
    int Mo, int No, unsigned char R[Mo][No], int bloc, int recouvrement,
    int methode, unsigned int graine)
{
    if (methode == TI_SYNTH_REPETITION) {
        for (int y = 0; y < Mo; ++y)
            for (int x = 0; x < No; ++x)
                R[y][x] = Ech[y % M][x % N];
        return 0;
    }
    if (bloc > M) bloc = M;
    if (bloc > N) bloc = N;
    if (bloc < 4) bloc = 4 > M || 4 > N ? (M < N ? M : N) : 4;
    int O = (methode == TI_SYNTH_QUILTING) ? recouvrement : 0;
    if (O >= bloc / 2) O = bloc / 2 - 1;
    if (O < 0) O = 0;
    if (methode == TI_SYNTH_QUILTING && O < 1) O = 1;
    int pas = bloc - O;
    if (pas < 1) pas = 1;

    double *E = (double *)malloc(sizeof(double) * (size_t)bloc * (size_t)bloc);
    int *cheminV = (int *)malloc(sizeof(int) * (size_t)bloc);
    int *cheminH = (int *)malloc(sizeof(int) * (size_t)bloc);
    if (!E || !cheminV || !cheminH) { free(E); free(cheminV); free(cheminH); return -1; }

    srand(graine);
    int ly = M - bloc + 1, lx = N - bloc + 1;
    for (int by = 0; by < Mo; by += pas)
        for (int bx = 0; bx < No; bx += pas) {
            int h = bloc < Mo - by ? bloc : Mo - by;
            int w = bloc < No - bx ? bloc : No - bx;
            int oh = (by > 0) ? (O < h ? O : h) : 0;   /* recouvrement haut   */
            int ow = (bx > 0) ? (O < w ? O : w) : 0;   /* recouvrement gauche */
            int sy = rand() % ly, sx = rand() % lx;

            if (methode == TI_SYNTH_QUILTING && (oh > 0 || ow > 0)) {
                /* on teste des candidats et on garde le meilleur */
                double meilleur = -1.0;
                int essais = 400;
                for (int c = 0; c < essais; ++c) {
                    int cy = rand() % ly, cx = rand() % lx;
                    double err = 0.0;
                    for (int i = 0; i < h && (meilleur < 0 || err < meilleur); ++i)
                        for (int j = 0; j < w; ++j) {
                            if (i >= oh && j >= ow) continue;
                            double d = (double)R[by + i][bx + j] - Ech[cy + i][cx + j];
                            err += d * d;
                        }
                    if (meilleur < 0 || err < meilleur) { meilleur = err; sy = cy; sx = cx; }
                }
                /* frontieres d'erreur minimale */
                if (ow > 0) {
                    for (int i = 0; i < h; ++i)
                        for (int j = 0; j < ow; ++j) {
                            double d = (double)R[by + i][bx + j] - Ech[sy + i][sx + j];
                            E[i * ow + j] = d * d;
                        }
                    ti__coupe_minimale(h, ow, E, cheminV);
                }
                if (oh > 0) {   /* coupe horizontale = coupe verticale transposee */
                    for (int j = 0; j < w; ++j)
                        for (int i = 0; i < oh; ++i) {
                            double d = (double)R[by + i][bx + j] - Ech[sy + i][sx + j];
                            E[j * oh + i] = d * d;
                        }
                    ti__coupe_minimale(w, oh, E, cheminH);
                }
            }

            for (int i = 0; i < h; ++i)
                for (int j = 0; j < w; ++j) {
                    if (methode == TI_SYNTH_QUILTING) {
                        if (ow > 0 && j < ow && j < cheminV[i]) continue;
                        if (oh > 0 && i < oh && i < cheminH[j]) continue;
                    }
                    R[by + i][bx + j] = Ech[sy + i][sx + j];
                }
        }
    free(E);
    free(cheminV);
    free(cheminH);
    return 0;
}

/* =====================================================================
 *  Chaine complete de traitement (cours 08)
 *  acquisition -> pre-traitement -> segmentation -> post-traitement
 *  -> analyse des resultats
 * ===================================================================== */

/* Post-traitement : supprime les composantes plus petites que aireMin.
   Retourne le nombre d'objets conserves. */
static inline int ti_supprimer_petits_objets(int M, int N, const unsigned char Image[M][N],
    unsigned char Resultat[M][N], int aireMin, int connexite)
{
    int (*E)[N] = TI_ALLOUER(int, M, N);
    if (!E) return -1;
    int K = ti_etiquetage(M, N, Image, E, connexite);
    int *aire = (int *)calloc((size_t)K + 1, sizeof(int));
    if (K < 0 || !aire) { free(E); free(aire); return -1; }
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) aire[E[y][x]]++;
    int gardes = 0;
    for (int k = 1; k <= K; ++k) if (aire[k] >= aireMin) gardes++;
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            Resultat[y][x] = (E[y][x] && aire[E[y][x]] >= aireMin) ? 255 : 0;
    free(E);
    free(aire);
    return gardes;
}

/* Post-traitement : remplit les trous des objets (zones de fond qui ne
   touchent pas le bord de l'image). */
static inline int ti_remplir_trous(int M, int N, const unsigned char Image[M][N],
    unsigned char Resultat[M][N])
{
    int *pile = (int *)malloc(sizeof(int) * (size_t)M * (size_t)N);
    if (!pile) return -1;
    /* 0 = fond non atteint, 1 = objet, 2 = fond relie au bord */
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) Resultat[y][x] = Image[y][x] ? 1 : 0;
    int n = 0;
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            if ((y == 0 || x == 0 || y == M - 1 || x == N - 1) && Resultat[y][x] == 0) {
                Resultat[y][x] = 2;
                pile[n++] = y * N + x;
            }
    const int vy[4] = {-1, 1, 0, 0}, vx[4] = {0, 0, -1, 1};
    while (n > 0) {
        int p = pile[--n], py = p / N, px = p % N;
        for (int k = 0; k < 4; ++k) {
            int qy = py + vy[k], qx = px + vx[k];
            if (qy < 0 || qy >= M || qx < 0 || qx >= N || Resultat[qy][qx] != 0) continue;
            Resultat[qy][qx] = 2;
            pile[n++] = qy * N + qx;
        }
    }
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) Resultat[y][x] = (Resultat[y][x] == 2) ? 0 : 255;
    free(pile);
    return 0;
}

/* Description d'un objet (analyse des resultats). */
typedef struct {
    int etiquette;
    int aire;                     /* nombre de pixels                         */
    int perimetre;                /* pixels de l'objet ayant un 4-voisin fond */
    double cy, cx;                /* centre de gravite                        */
    int ymin, xmin, ymax, xmax;   /* boite englobante                         */
} TiObjet;

/* Etiquette l'image binaire et mesure chaque objet. Remplit au plus
   max objets ; retourne le nombre total d'objets (ou -1). */
static inline int ti_analyse_objets(int M, int N, const unsigned char Image[M][N],
    int connexite, int max, TiObjet objets[])
{
    int (*E)[N] = TI_ALLOUER(int, M, N);
    if (!E) return -1;
    int K = ti_etiquetage(M, N, Image, E, connexite);
    if (K < 0) { free(E); return -1; }
    for (int k = 0; k < K && k < max; ++k) {
        TiObjet *o = &objets[k];
        o->etiquette = k + 1;
        o->aire = o->perimetre = 0;
        o->cy = o->cx = 0.0;
        o->ymin = M; o->xmin = N; o->ymax = -1; o->xmax = -1;
    }
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            int k = E[y][x] - 1;
            if (k < 0 || k >= max) continue;
            TiObjet *o = &objets[k];
            o->aire++;
            o->cy += y;
            o->cx += x;
            if (y < o->ymin) o->ymin = y;
            if (y > o->ymax) o->ymax = y;
            if (x < o->xmin) o->xmin = x;
            if (x > o->xmax) o->xmax = x;
            if (y == 0 || x == 0 || y == M - 1 || x == N - 1 ||
                !E[y - 1][x] || !E[y + 1][x] || !E[y][x - 1] || !E[y][x + 1])
                o->perimetre++;
        }
    for (int k = 0; k < K && k < max; ++k)
        if (objets[k].aire > 0) {
            objets[k].cy /= objets[k].aire;
            objets[k].cx /= objets[k].aire;
        }
    free(E);
    return K;
}

/* Trace le contour d'un rectangle. */
static inline void ti_dessiner_rectangle(int M, int N, unsigned char Image[M][N],
    int y0, int x0, int y1, int x1, unsigned char valeur)
{
    for (int x = x0; x <= x1; ++x) {
        if (x < 0 || x >= N) continue;
        if (y0 >= 0 && y0 < M) Image[y0][x] = valeur;
        if (y1 >= 0 && y1 < M) Image[y1][x] = valeur;
    }
    for (int y = y0; y <= y1; ++y) {
        if (y < 0 || y >= M) continue;
        if (x0 >= 0 && x0 < N) Image[y][x0] = valeur;
        if (x1 >= 0 && x1 < N) Image[y][x1] = valeur;
    }
}

/* Parametres de la chaine complete. */
typedef struct {
    int debruitage;    /* 0 aucun, 1 median 3x3, 2 gaussien (sigma 1)       */
    int contraste;     /* 0 aucun, 1 etirement lineaire, 2 egalisation      */
    int segmentation;  /* 0 Otsu, 1 seuil fixe, 2 Otsu local (blocs 32)     */
    int seuil;         /* seuil fixe (segmentation = 1)                     */
    int inverser;      /* objets sombres sur fond clair                     */
    int ouverture;     /* iterations d'ouverture (supprime les petits points)*/
    int fermeture;     /* iterations de fermeture (bouche les trous fins)   */
    int remplir;       /* remplir les trous des objets                      */
    int aire_min;      /* aire minimale d'un objet garde                    */
    int connexite;     /* 4 ou 8                                            */
} TiParamsChaine;

/*
 * Chaine complete. Les images intermediaires sont renvoyees pour
 * l'affichage : Pretraite, Segmente (binaire), Nettoye (binaire apres
 * post-traitement). Etiquettes recoit les objets numerotes 1..255.
 * seuilUtilise (peut etre NULL) recoit le seuil global employe.
 * Retourne le nombre d'objets trouves (ou -1).
 */
static inline int ti_chaine_complete(int M, int N, const unsigned char Image[M][N],
    const TiParamsChaine *p, unsigned char Pretraite[M][N], unsigned char Segmente[M][N],
    unsigned char Nettoye[M][N], unsigned char Etiquettes[M][N], int *seuilUtilise)
{
    unsigned char (*T)[N] = TI_ALLOUER(unsigned char, M, N);
    if (!T) return -1;
    int connexite = (p->connexite == 4) ? 4 : 8;

    /* 1) pre-traitement : bruit puis contraste */
    if (p->debruitage == 1) ti_filtre_median(M, N, Image, T, 3);
    else if (p->debruitage == 2) ti_filtre_gaussien(M, N, Image, T, 1.0, TI_BORD_REPLICATION);
    else memcpy(T, Image, (size_t)M * N);
    if (p->contraste == 1) ti_transformation_lineaire(M, N, T, Pretraite);
    else if (p->contraste == 2) ti_egalisation_globale(M, N, T, Pretraite);
    else memcpy(Pretraite, T, (size_t)M * N);

    /* 2) segmentation */
    int seuil;
    if (p->segmentation == 1) {
        seuil = p->seuil;
        ti_seuillage(M, N, Pretraite, Segmente, seuil);
    } else if (p->segmentation == 2) {
        seuil = ti_seuillage_local(M, N, Pretraite, Segmente, 32, 100.0);
    } else {
        seuil = ti_seuillage_otsu(M, N, Pretraite, Segmente);
    }
    if (p->inverser) ti_image_not(M, N, Segmente, Segmente);
    if (seuilUtilise) *seuilUtilise = seuil;

    /* 3) post-traitement : morphologie, trous, petits objets */
    memcpy(Nettoye, Segmente, (size_t)M * N);
    for (int i = 0; i < p->ouverture; ++i) { ti_erosion(M, N, Nettoye, T, connexite); memcpy(Nettoye, T, (size_t)M * N); }
    for (int i = 0; i < p->ouverture; ++i) { ti_dilatation(M, N, Nettoye, T, connexite); memcpy(Nettoye, T, (size_t)M * N); }
    for (int i = 0; i < p->fermeture; ++i) { ti_dilatation(M, N, Nettoye, T, connexite); memcpy(Nettoye, T, (size_t)M * N); }
    for (int i = 0; i < p->fermeture; ++i) { ti_erosion(M, N, Nettoye, T, connexite); memcpy(Nettoye, T, (size_t)M * N); }
    if (p->remplir) { ti_remplir_trous(M, N, Nettoye, T); memcpy(Nettoye, T, (size_t)M * N); }
    int n = 0;
    if (p->aire_min > 1) {
        n = ti_supprimer_petits_objets(M, N, Nettoye, T, p->aire_min, connexite);
        memcpy(Nettoye, T, (size_t)M * N);
    }

    /* 4) analyse : etiquetage final */
    n = ti_etiquetage_image(M, N, Nettoye, Etiquettes, connexite);
    free(T);
    return n;
}

#endif /* TRAITEMENT_IMAGE_H */
