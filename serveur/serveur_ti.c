/*
 * Serveur HTTP minimal (C11, sans dependance externe) qui expose la
 * bibliotheque traitement_image.h au front React.
 *
 *   POST /api/traiter?op=<operation>&largeur=W&hauteur=H&<parametres>
 *        corps : W*H octets en niveaux de gris (ligne par ligne)
 *                + W*H octets d'une seconde image si image_b=1
 *        reponse JSON : image resultat (base64), histogrammes, mesures...
 *   GET  /api/sante       -> {"ok":true}
 *   GET  /<fichier>       -> fichiers statiques du front construit
 *                            (par defaut ../frontend/dist)
 *
 * Compilation :
 *   Windows (MinGW) : gcc -std=c11 -O2 -Wall -Wextra serveur_ti.c -o serveur_ti.exe -lws2_32 -lm
 *   Linux / macOS   : gcc -std=c11 -O2 -Wall -Wextra serveur_ti.c -o serveur_ti -lm
 *
 * Lancement : serveur_ti [port=8080] [dossier_front=../frontend/dist]
 * Le serveur n'ecoute que sur 127.0.0.1 (usage local).
 */

#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>
#include <math.h>

#include "../traitement_image.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET socket_t;
#define FERMER_SOCKET closesocket
#else
#include <signal.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
typedef int socket_t;
#define INVALID_SOCKET (-1)
#define FERMER_SOCKET close
#endif

#define TAILLE_MAX 4096                     /* cote maximal d'une image   */
#define CORPS_MAX  (64u * 1024u * 1024u)    /* corps HTTP maximal         */

/* ===================================================================
 *  Tampon de texte extensible
 * =================================================================== */

typedef struct {
    char *d;
    size_t n, cap;
} Tampon;

static void tp_ajouter(Tampon *t, const void *s, size_t n)
{
    if (t->n + n + 1 > t->cap) {
        size_t c = t->cap ? t->cap : 1024;
        while (t->n + n + 1 > c) c *= 2;
        char *d = (char *)realloc(t->d, c);
        if (!d) {
            fprintf(stderr, "memoire insuffisante\n");
            exit(1);
        }
        t->d = d;
        t->cap = c;
    }
    memcpy(t->d + t->n, s, n);
    t->n += n;
    t->d[t->n] = '\0';
}

static void tp_texte(Tampon *t, const char *s)
{
    tp_ajouter(t, s, strlen(s));
}

static void tp_format(Tampon *t, const char *fmt, ...)
{
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (n < 0) return;
    if ((size_t)n < sizeof buf) {
        tp_ajouter(t, buf, (size_t)n);
        return;
    }
    char *gros = (char *)malloc((size_t)n + 1);
    if (!gros) return;
    va_start(ap, fmt);
    vsnprintf(gros, (size_t)n + 1, fmt, ap);
    va_end(ap);
    tp_ajouter(t, gros, (size_t)n);
    free(gros);
}

static void tp_liberer(Tampon *t)
{
    free(t->d);
    t->d = NULL;
    t->n = t->cap = 0;
}

static void tp_base64(Tampon *t, const unsigned char *d, size_t n)
{
    static const char T[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    char q[4];
    for (size_t i = 0; i < n; i += 3) {
        unsigned long v = (unsigned long)d[i] << 16;
        if (i + 1 < n) v |= (unsigned long)d[i + 1] << 8;
        if (i + 2 < n) v |= d[i + 2];
        q[0] = T[(v >> 18) & 63];
        q[1] = T[(v >> 12) & 63];
        q[2] = (i + 1 < n) ? T[(v >> 6) & 63] : '=';
        q[3] = (i + 2 < n) ? T[v & 63] : '=';
        tp_ajouter(t, q, 4);
    }
}

/* ===================================================================
 *  Lecture des parametres de l'URL (?cle=valeur&...)
 * =================================================================== */

static int valeur_hexa(int c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static int param_texte(const char *q, const char *nom, char *out, size_t taille)
{
    size_t ln = strlen(nom);
    const char *p = q;
    while (p && *p) {
        const char *fin = strchr(p, '&');
        size_t lseg = fin ? (size_t)(fin - p) : strlen(p);
        if (lseg > ln && strncmp(p, nom, ln) == 0 && p[ln] == '=') {
            const char *v = p + ln + 1;
            size_t lv = lseg - ln - 1, o = 0;
            for (size_t i = 0; i < lv && o + 1 < taille; ++i) {
                char c = v[i];
                if (c == '+') c = ' ';
                else if (c == '%' && i + 2 < lv) {
                    int h1 = valeur_hexa(v[i + 1]);
                    int h2 = valeur_hexa(v[i + 2]);
                    if (h1 >= 0 && h2 >= 0) {
                        c = (char)(h1 * 16 + h2);
                        i += 2;
                    }
                }
                out[o++] = c;
            }
            out[o] = '\0';
            return 1;
        }
        p = fin ? fin + 1 : NULL;
    }
    if (taille) out[0] = '\0';
    return 0;
}

static double param_reel(const char *q, const char *nom, double defaut)
{
    char b[64];
    if (!param_texte(q, nom, b, sizeof b) || !b[0]) return defaut;
    char *e;
    double v = strtod(b, &e);
    if (e == b || !isfinite(v)) return defaut;
    return v;
}

static int param_entier(const char *q, const char *nom, int defaut)
{
    double v = param_reel(q, nom, defaut);
    if (v > 1e9) v = 1e9;
    if (v < -1e9) v = -1e9;
    return (int)floor(v + 0.5);
}

/* Lit une liste de nombres separes par des virgules / points-virgules. */
static int lire_liste(const char *texte, double valeurs[], int max)
{
    int n = 0;
    const char *p = texte;
    while (*p && n < max) {
        while (*p == ' ' || *p == ',' || *p == ';') p++;
        if (!*p) break;
        char *e;
        double v = strtod(p, &e);
        if (e == p) break;
        valeurs[n++] = v;
        p = e;
    }
    return n;
}

/* ===================================================================
 *  Sortie d'un traitement
 * =================================================================== */

typedef struct {
    unsigned char *img;
    int largeur, hauteur;
    unsigned char *img2;            /* image secondaire (spectre, accumulateur) */
    int largeur2, hauteur2;
    char titre2[64];
    const char *palette;            /* "gris", "etiquettes", "direction" */
    Tampon infos;                   /* membres JSON separes par des virgules */
} Sortie;

static unsigned char *sortie_image(Sortie *s, int h, int w)
{
    free(s->img);
    s->img = (unsigned char *)calloc((size_t)h * (size_t)w, 1);
    s->hauteur = h;
    s->largeur = w;
    return s->img;
}

static unsigned char *sortie_image2(Sortie *s, int h, int w, const char *titre)
{
    free(s->img2);
    s->img2 = (unsigned char *)calloc((size_t)h * (size_t)w, 1);
    s->hauteur2 = h;
    s->largeur2 = w;
    snprintf(s->titre2, sizeof s->titre2, "%s", titre);
    return s->img2;
}

static void info_cle(Sortie *s, const char *cle)
{
    if (s->infos.n) tp_texte(&s->infos, ",");
    tp_format(&s->infos, "\"%s\":", cle);
}

static void info_nombre(Sortie *s, const char *cle, double v)
{
    if (!isfinite(v)) v = 0.0;
    info_cle(s, cle);
    tp_format(&s->infos, "%.6g", v);
}

/* v ne doit contenir ni guillemet ni antislash (textes produits ici). */
static void info_texte(Sortie *s, const char *cle, const char *v)
{
    info_cle(s, cle);
    tp_format(&s->infos, "\"%s\"", v);
}

static void info_json(Sortie *s, const char *cle, const char *json)
{
    info_cle(s, cle);
    tp_texte(&s->infos, json);
}

/* ===================================================================
 *  Generateurs de bruit (outils de test, hors cours)
 * =================================================================== */

static double aleatoire01(void)
{
    return (rand() + 1.0) / ((double)RAND_MAX + 2.0);
}

static void bruit_impulsionnel(int M, int N, unsigned char (*A)[N],
                               unsigned char (*R)[N], double proportion)
{
    srand(42);
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            double u = aleatoire01();
            if (u < proportion / 2) R[y][x] = 0;
            else if (u < proportion) R[y][x] = 255;
            else R[y][x] = A[y][x];
        }
}

static void bruit_gaussien(int M, int N, unsigned char (*A)[N],
                           unsigned char (*R)[N], double sigma)
{
    srand(42);
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x) {
            double u1 = aleatoire01(), u2 = aleatoire01();
            double g = sqrt(-2.0 * log(u1)) * cos(2.0 * TI_PI * u2);
            R[y][x] = ti__borner(A[y][x] + sigma * g);
        }
}

static void bruit_periodique(int M, int N, unsigned char (*A)[N],
                             unsigned char (*R)[N], double amplitude,
                             double periode, double angleDeg)
{
    double a = angleDeg * TI_PI / 180.0, c = cos(a), s = sin(a);
    if (periode < 2.0) periode = 2.0;
    for (int y = 0; y < M; ++y)
        for (int x = 0; x < N; ++x)
            R[y][x] = ti__borner(A[y][x] + amplitude *
                                 sin(2.0 * TI_PI * (x * c + y * s) / periode));
}

/* ===================================================================
 *  Aiguillage des operations
 * =================================================================== */

#define OP(nom) (strcmp(op, nom) == 0)
#define ECHEC(...) do { snprintf(err, terr, __VA_ARGS__); return 0; } while (0)

static int traiter_op(const char *op, const char *q, int M, int N,
                      unsigned char (*A)[N], unsigned char (*B)[N],
                      unsigned char (*T1)[N], unsigned char (*T2)[N],
                      Sortie *s, char *err, size_t terr)
{
    unsigned char (*R)[N] = (unsigned char (*)[N])sortie_image(s, M, N);
    if (!R) ECHEC("memoire insuffisante");
    const size_t taille = (size_t)M * (size_t)N;
    int bord = param_entier(q, "bord", TI_BORD_REPLICATION);
    int seuilBin = param_entier(q, "seuil_bin", 128);
    int inverser = param_entier(q, "inverser", 0);
    int connexite = param_entier(q, "connexite", 8) == 4 ? 4 : 8;
    int operateur = param_entier(q, "operateur", TI_SOBEL);
    if (operateur < 0 || operateur > 3) operateur = TI_SOBEL;
    if (bord < 0 || bord > 3) bord = TI_BORD_REPLICATION;

    /* ---------------- Outils ---------------- */
    if (OP("original")) {
        memcpy(R, A, taille);
        return 1;
    }
    if (OP("bruit_impulsionnel")) {
        bruit_impulsionnel(M, N, A, R, param_reel(q, "proportion", 0.05));
        return 1;
    }
    if (OP("bruit_gaussien")) {
        bruit_gaussien(M, N, A, R, param_reel(q, "sigma", 20.0));
        return 1;
    }
    if (OP("bruit_periodique")) {
        bruit_periodique(M, N, A, R, param_reel(q, "amplitude", 40.0),
                         param_reel(q, "periode", 8.0), param_reel(q, "angle", 0.0));
        return 1;
    }

    /* ---------------- Chapitres 1 et 2 ---------------- */
    if (OP("mesures")) {
        memcpy(R, A, taille);
        info_nombre(s, "luminance", ti_luminance(M, N, A));
        info_nombre(s, "contraste_ecart_type", ti_contraste_ecart_type(M, N, A));
        info_nombre(s, "contraste_min_max", ti_contraste_min_max(M, N, A));
        return 1;
    }
    if (OP("lineaire")) {
        ti_transformation_lineaire(M, N, A, R);
        return 1;
    }
    if (OP("saturation")) {
        int smin = param_entier(q, "smin", 50), smax = param_entier(q, "smax", 200);
        if (smin < 0 || smax > 255 || smin >= smax)
            ECHEC("Il faut 0 <= Smin < Smax <= 255");
        ti_transformation_saturation(M, N, A, R, smin, smax);
        return 1;
    }
    if (OP("morceaux")) {
        int r1 = param_entier(q, "r1", 70), s1 = param_entier(q, "s1", 30);
        int r2 = param_entier(q, "r2", 180), s2 = param_entier(q, "s2", 220);
        if (ti_transformation_lineaire_par_morceaux(0, r1, s1, r2, s2) < 0)
            ECHEC("Il faut 0 < r1 < r2 < 255 et s1, s2 dans [0,255]");
        ti_transformation_par_morceaux_image(M, N, A, R, r1, s1, r2, s2);
        return 1;
    }
    if (OP("gamma")) {
        double g = param_reel(q, "gamma", 1.0);
        if (g <= 0.0) ECHEC("gamma doit etre > 0");
        ti_transformation_gamma(M, N, A, R, g);
        return 1;
    }
    if (OP("egalisation_globale")) {
        ti_egalisation_globale(M, N, A, R);
        return 1;
    }
    if (OP("egalisation_locale")) {
        int t = param_entier(q, "taille", 15);
        if (t < 3 || t > 61 || t % 2 == 0) ECHEC("La fenetre doit etre impaire, entre 3 et 61");
        ti_egalisation_locale(M, N, A, R, t);
        return 1;
    }
    if (OP("et") || OP("ou") || OP("xou") || OP("non")) {
        ti_binariser(M, N, A, T1, seuilBin, 0);
        if (OP("non")) {
            ti_image_not(M, N, T1, R);
            return 1;
        }
        if (!B) ECHEC("Cette operation demande une seconde image");
        ti_binariser(M, N, B, T2, seuilBin, 0);
        if (OP("et")) ti_image_and(M, N, T1, T2, R);
        else if (OP("ou")) ti_image_or(M, N, T1, T2, R);
        else ti_image_xor(M, N, T1, T2, R);
        return 1;
    }
    if (OP("addition") || OP("soustraction") || OP("fusion")) {
        if (!B) ECHEC("Cette operation demande une seconde image");
        if (OP("addition")) ti_addition_images(M, N, A, B, R);
        else if (OP("soustraction")) ti_soustraction_images(M, N, A, B, R);
        else {
            double alpha = param_reel(q, "alpha", 0.5);
            if (alpha < 0.0 || alpha > 1.0) ECHEC("alpha doit etre dans [0,1]");
            ti_fusion_images(M, N, A, B, alpha, R);
        }
        return 1;
    }
    if (OP("multiplication")) {
        double ratio = param_reel(q, "ratio", 1.5);
        if (ratio < 0.0) ECHEC("Le ratio doit etre positif");
        ti_multiplication_image(M, N, A, ratio, R);
        return 1;
    }
    if (OP("zoom_ppv") || OP("zoom_bilineaire") || OP("zoom_cubique")) {
        int f = OP("zoom_cubique") ? 2 : param_entier(q, "facteur", 2);
        if (f < 1 || f > 4) ECHEC("Le facteur doit etre entre 1 et 4");
        if (M * f > TAILLE_MAX || N * f > TAILLE_MAX)
            ECHEC("Image agrandie trop grande (max %d px)", TAILLE_MAX);
        int Mf = M * f, Nf = N * f;
        unsigned char (*Z)[Nf] = (unsigned char (*)[Nf])sortie_image(s, Mf, Nf);
        if (!Z) ECHEC("memoire insuffisante");
        if (OP("zoom_ppv")) ti_interpolation_plus_proche_voisin(M, N, f, A, Z);
        else if (OP("zoom_bilineaire")) ti_interpolation_bilineaire(M, N, f, A, Z);
        else ti_interpolation_cubique_x2(M, N, A, Z);
        info_nombre(s, "facteur", f);
        return 1;
    }
    if (OP("convolution")) {
        int K = param_entier(q, "taille", 3);
        if (K != 3 && K != 5 && K != 7) ECHEC("Taille de noyau : 3, 5 ou 7");
        char texte[2048];
        double v[49];
        param_texte(q, "noyau", texte, sizeof texte);
        int n = lire_liste(texte, v, 49);
        if (n != K * K) ECHEC("Le noyau doit contenir %d coefficients (%d lus)", K * K, n);
        double noyau[K][K], somme = 0.0;
        for (int i = 0; i < K; ++i)
            for (int j = 0; j < K; ++j) {
                noyau[i][j] = v[i * K + j];
                somme += noyau[i][j];
            }
        double norm = param_reel(q, "normalisation", 0.0);
        if (norm == 0.0) norm = (fabs(somme) > 1e-12) ? somme : 1.0;
        double biais = param_reel(q, "biais", 0.0);
        ti_convolution_2D_bord(M, N, A, R, K, noyau, norm, biais, bord);
        info_nombre(s, "somme_coefficients", somme);
        info_nombre(s, "normalisation", norm);
        return 1;
    }

    /* ---------------- Chapitre 3 : filtrage ---------------- */
    if (OP("moyenneur")) {
        int K = param_entier(q, "taille", 3);
        if (K < 3 || K > 31 || K % 2 == 0) ECHEC("Taille impaire entre 3 et 31");
        ti_filtre_moyenneur(M, N, A, R, K, bord);
        return 1;
    }
    if (OP("gaussien_5x5")) {
        ti_filtre_gaussien_5x5(M, N, A, R, bord);
        return 1;
    }
    if (OP("gaussien")) {
        double sigma = param_reel(q, "sigma", 1.5);
        if (sigma <= 0.0 || sigma > 5.0) ECHEC("sigma doit etre dans ]0, 5]");
        ti_filtre_gaussien(M, N, A, R, sigma, bord);
        info_nombre(s, "taille_noyau", 2 * ((int)ceil(3 * sigma) > 15 ? 15 : (int)ceil(3 * sigma)) + 1);
        return 1;
    }
    if (OP("median") || OP("min") || OP("max")) {
        int K = param_entier(q, "taille", 3);
        if (K < 3 || K > 15 || K % 2 == 0) ECHEC("Taille impaire entre 3 et 15");
        if (OP("median")) ti_filtre_median(M, N, A, R, K);
        else if (OP("min")) ti_filtre_min(M, N, A, R, K);
        else ti_filtre_max(M, N, A, R, K);
        return 1;
    }
    if (OP("rehausseur")) {
        ti_filtre_rehausseur(M, N, A, R);
        return 1;
    }

    /* ---------------- Chapitre 4 : Fourier ---------------- */
    if (OP("spectre") || OP("fft_passe_bas") || OP("fft_passe_haut") ||
        OP("fft_notch") || OP("fft_rehaussement")) {
        int P = ti_puissance2_superieure(M), Q = ti_puissance2_superieure(N);
        if (P > 2048 || Q > 2048) ECHEC("Image trop grande pour la FFT (max 2048)");
        info_nombre(s, "P", P);
        info_nombre(s, "Q", Q);
        if (OP("spectre")) {
            unsigned char (*S)[Q] = (unsigned char (*)[Q])sortie_image(s, P, Q);
            if (!S || ti_fourier_spectre(M, N, A, P, Q, S) != 0) ECHEC("Echec de la FFT");
            return 1;
        }
        unsigned char (*S)[Q] = (unsigned char (*)[Q])sortie_image2(s, P, Q, "Spectre filtre");
        if (!S) ECHEC("memoire insuffisante");
        int type = TI_FFT_PASSE_BAS;
        if (OP("fft_passe_haut")) type = TI_FFT_PASSE_HAUT;
        else if (OP("fft_notch")) type = TI_FFT_NOTCH;
        else if (OP("fft_rehaussement")) type = TI_FFT_REHAUSSEMENT;
        double D0 = param_reel(q, type == TI_FFT_NOTCH ? "rayon" : "d0",
                               type == TI_FFT_NOTCH ? 4.0 : 30.0);
        double u0 = param_reel(q, "u0", 0.0), v0 = param_reel(q, "v0", 16.0);
        double k = param_reel(q, "k", 1.0);
        if (ti_fourier_filtrage(M, N, A, R, type, D0, u0, v0, k, P, Q, S) != 0)
            ECHEC("Echec du filtrage frequentiel");
        if (type == TI_FFT_REHAUSSEMENT && param_entier(q, "egaliser", 0)) {
            memcpy(T1, R, taille);
            ti_egalisation_globale(M, N, T1, R);
        }
        return 1;
    }

    /* ---------------- Chapitre 5 : contours ---------------- */
    if (OP("derivee")) {
        ti_derivee_simple(M, N, A, R, param_entier(q, "centree", 0),
                          param_entier(q, "axe", 0));
        return 1;
    }
    if (OP("gradient")) {
        int c = param_entier(q, "composante", TI_GRAD_NORME);
        if (c < 0 || c > 3) c = TI_GRAD_NORME;
        if (ti_contours_gradient(M, N, A, R, operateur, c) != 0) ECHEC("memoire insuffisante");
        return 1;
    }
    if (OP("direction")) {
        if (ti_direction_gradient(M, N, A, R, operateur, param_reel(q, "seuil", 30.0)) != 0)
            ECHEC("memoire insuffisante");
        s->palette = "direction";
        return 1;
    }
    if (OP("seuil_gradient")) {
        if (ti_seuillage_gradient(M, N, A, R, operateur, param_reel(q, "seuil", 60.0)) != 0)
            ECHEC("memoire insuffisante");
        return 1;
    }
    if (OP("laplacien")) {
        if (ti_laplacien(M, N, A, R, param_entier(q, "voisinage", 4)) != 0)
            ECHEC("memoire insuffisante");
        return 1;
    }
    if (OP("rehaussement_laplacien")) {
        if (ti_rehaussement_laplacien(M, N, A, R, param_entier(q, "voisinage", 4),
                                      param_reel(q, "k", 1.0)) != 0)
            ECHEC("memoire insuffisante");
        return 1;
    }
    if (OP("passages_zero")) {
        double sigma = param_reel(q, "sigma", 2.0);
        if (sigma > 0.0) ti_filtre_gaussien(M, N, A, T1, sigma, TI_BORD_REPLICATION);
        else memcpy(T1, A, taille);
        if (ti_passages_par_zero(M, N, T1, R, param_entier(q, "voisinage", 4),
                                 param_reel(q, "seuil", 10.0)) != 0)
            ECHEC("memoire insuffisante");
        return 1;
    }
    if (OP("nms")) {
        if (ti_suppression_non_maxima(M, N, A, R, operateur) != 0) ECHEC("memoire insuffisante");
        return 1;
    }
    if (OP("canny")) {
        if (ti_canny(M, N, A, R, param_reel(q, "sigma", 1.4), param_entier(q, "bas", 20),
                     param_entier(q, "haut", 60)) != 0)
            ECHEC("memoire insuffisante");
        return 1;
    }
    if (OP("hough")) {
        int nb = param_entier(q, "nb", 6);
        if (nb < 1 || nb > 50) ECHEC("Nombre de droites entre 1 et 50");
        int D = ti_hough_diagonale(M, N), nRho = 2 * D + 1, nTheta = 180;
        unsigned char (*Acc)[nTheta] =
            (unsigned char (*)[nTheta])sortie_image2(s, nRho, nTheta, "Accumulateur de Hough (rho x theta)");
        if (!Acc) ECHEC("memoire insuffisante");
        int rhos[50];
        double thetas[50];
        unsigned int votes[50];
        int n = ti_hough_droites(M, N, A, R, param_reel(q, "seuil", 80.0), nb,
                                 rhos, thetas, votes, nRho, nTheta, Acc);
        if (n < 0) ECHEC("memoire insuffisante");
        Tampon j = {0};
        tp_texte(&j, "[");
        for (int i = 0; i < n; ++i)
            tp_format(&j, "%s{\"rho\":%d,\"theta\":%.1f,\"votes\":%u}",
                      i ? "," : "", rhos[i], thetas[i], votes[i]);
        tp_texte(&j, "]");
        info_nombre(s, "droites_trouvees", n);
        info_json(s, "droites", j.d);
        tp_liberer(&j);
        return 1;
    }

    /* ---------------- Chapitre 6 : segmentation ---------------- */
    if (OP("seuillage")) {
        ti_seuillage(M, N, A, R, param_entier(q, "seuil", 128));
        return 1;
    }
    if (OP("seuillage_multiple")) {
        char texte[512];
        double v[16];
        int seuils[16];
        param_texte(q, "seuils", texte, sizeof texte);
        int n = lire_liste(texte, v, 16);
        if (n < 1) ECHEC("Donnez au moins un seuil (ex. 85,170)");
        for (int i = 0; i < n; ++i) seuils[i] = (int)v[i];
        for (int i = 1; i < n; ++i)           /* tri par insertion */
            for (int j = i; j > 0 && seuils[j - 1] > seuils[j]; --j) {
                int t = seuils[j]; seuils[j] = seuils[j - 1]; seuils[j - 1] = t;
            }
        ti_seuillage_multiple(M, N, A, R, n, seuils);
        info_nombre(s, "classes", n + 1);
        return 1;
    }
    if (OP("seuil_auto")) {
        int methode = param_entier(q, "methode", 2), T;
        if (methode == 0) T = ti_seuil_moyenne(M, N, A);
        else if (methode == 1) T = ti_seuil_milieu(M, N, A);
        else T = ti_seuil_otsu(M, N, A);
        ti_seuillage(M, N, A, R, T);
        info_nombre(s, "seuil", T);
        info_texte(s, "methode", methode == 0 ? "moyenne" : methode == 1 ? "(max+min)/2" : "Otsu");
        return 1;
    }
    if (OP("seuillage_local")) {
        int bloc = param_entier(q, "bloc", 32);
        if (bloc < 4 || bloc > 512) ECHEC("Taille de bloc entre 4 et 512");
        int Tg = ti_seuillage_local(M, N, A, R, bloc, param_reel(q, "variance_min", 100.0));
        info_nombre(s, "seuil_global_otsu", Tg);
        return 1;
    }
    if (OP("kmeans")) {
        int k = param_entier(q, "k", 3);
        if (k < 2 || k > 16) ECHEC("k doit etre entre 2 et 16");
        double c[16];
        int it = ti_kmeans(M, N, A, R, k, param_entier(q, "iterations", 50), c);
        Tampon j = {0};
        tp_texte(&j, "[");
        for (int i = 0; i < k; ++i) tp_format(&j, "%s%.1f", i ? "," : "", c[i]);
        tp_texte(&j, "]");
        info_nombre(s, "iterations", it);
        info_json(s, "centres", j.d);
        tp_liberer(&j);
        return 1;
    }
    if (OP("split_merge")) {
        int n = ti_split_and_merge(M, N, A, R, param_entier(q, "seuil", 30));
        if (n < 0) ECHEC("memoire insuffisante");
        info_nombre(s, "regions", n);
        return 1;
    }
    if (OP("croissance")) {
        char texte[4096];
        double v[400];
        int gy[200], gx[200];
        param_texte(q, "germes", texte, sizeof texte);
        int n = lire_liste(texte, v, 400) / 2;
        for (int i = 0; i < n; ++i) {
            gy[i] = (int)v[2 * i];
            gx[i] = (int)v[2 * i + 1];
        }
        if (n == 0) {                    /* germe par defaut : le centre */
            gy[0] = M / 2;
            gx[0] = N / 2;
            n = 1;
        }
        int px = ti_croissance_region(M, N, A, R, n, gy, gx, param_reel(q, "seuil", 20.0));
        if (px < 0) ECHEC("memoire insuffisante");
        info_nombre(s, "germes", n);
        info_nombre(s, "pixels_affectes", px);
        info_nombre(s, "pourcentage", 100.0 * px / (double)taille);
        if (n > 1) s->palette = "etiquettes";
        return 1;
    }

    /* ---------------- Chapitre 7 : images binaires ---------------- */
    if (OP("binariser")) {
        ti_binariser(M, N, A, R, seuilBin, inverser);
        return 1;
    }
    if (OP("etiquetage")) {
        ti_binariser(M, N, A, T1, seuilBin, inverser);
        int n = ti_etiquetage_image(M, N, T1, R, connexite);
        if (n < 0) ECHEC("memoire insuffisante");
        info_nombre(s, "composantes", n);
        s->palette = "etiquettes";
        return 1;
    }
    if (OP("erosion") || OP("dilatation") || OP("ouverture") || OP("fermeture") ||
        OP("gradient_interne") || OP("gradient_externe") || OP("gradient_morpho")) {
        int it = param_entier(q, "iterations", 1);
        if (it < 1 || it > 20) ECHEC("Iterations entre 1 et 20");
        if (param_entier(q, "binaire", 1)) ti_binariser(M, N, A, T1, seuilBin, inverser);
        else memcpy(T1, A, taille);

        if (OP("gradient_interne") || OP("gradient_externe") || OP("gradient_morpho")) {
            int r = OP("gradient_interne") ? ti_gradient_interne(M, N, T1, R, connexite)
                  : OP("gradient_externe") ? ti_gradient_externe(M, N, T1, R, connexite)
                  : ti_gradient_morphologique(M, N, T1, R, connexite);
            if (r != 0) ECHEC("memoire insuffisante");
            return 1;
        }
        /* sequence d'operations elementaires (e = erosion, d = dilatation) */
        int ordre[2] = {0, 0}, etapes = 1;
        if (OP("dilatation")) ordre[0] = 1;
        if (OP("ouverture")) { ordre[0] = 0; ordre[1] = 1; etapes = 2; }
        if (OP("fermeture")) { ordre[0] = 1; ordre[1] = 0; etapes = 2; }
        for (int e = 0; e < etapes; ++e)
            for (int i = 0; i < it; ++i) {
                if (ordre[e]) ti_dilatation(M, N, T1, R, connexite);
                else ti_erosion(M, N, T1, R, connexite);
                memcpy(T1, R, taille);
            }
        return 1;
    }
    if (OP("distance")) {
        ti_binariser(M, N, A, T1, seuilBin, inverser);
        int (*D)[N] = TI_ALLOUER(int, M, N);
        if (!D) ECHEC("memoire insuffisante");
        int type = param_entier(q, "type", 4) == 8 ? 8 : 4;
        int maxd = ti_carte_distance(M, N, T1, D, type);
        ti_normaliser_entiers(M, N, D, R);
        free(D);
        info_nombre(s, "distance_max", maxd);
        info_texte(s, "distance", type == 4 ? "D4 = |dx|+|dy|" : "D8 = max(|dx|,|dy|)");
        return 1;
    }
    if (OP("hysteresis")) {
        int bas = param_entier(q, "bas", 30), haut = param_entier(q, "haut", 80);
        if (bas > haut) ECHEC("Le seuil bas doit etre <= au seuil haut");
        if (param_entier(q, "source", 0) == 0) {
            if (ti_contours_gradient(M, N, A, T1, TI_SOBEL, TI_GRAD_NORME) != 0)
                ECHEC("memoire insuffisante");
        } else {
            memcpy(T1, A, taille);
        }
        if (ti_seuillage_hysteresis(M, N, T1, R, bas, haut) != 0) ECHEC("memoire insuffisante");
        return 1;
    }
    if (OP("freeman")) {
        ti_binariser(M, N, A, T1, seuilBin, inverser);
        int capacite = (int)(2 * taille + 8);
        int *code = (int *)malloc(sizeof(int) * (size_t)capacite);
        if (!code) ECHEC("memoire insuffisante");
        int y0, x0;
        int n = ti_code_freeman(M, N, T1, capacite, code, &y0, &x0);
        for (size_t i = 0; i < taille; ++i)
            ((unsigned char *)R)[i] = ((unsigned char *)T1)[i] ? 70 : 0;
        if (y0 >= 0) ti_dessiner_freeman(M, N, R, y0, x0, n, code, 255);

        int compte[8] = {0};
        double perimetre = 0.0;
        Tampon c = {0};
        tp_texte(&c, "\"");
        for (int i = 0; i < n; ++i) {
            compte[code[i]]++;
            perimetre += (code[i] % 2) ? sqrt(2.0) : 1.0;
            if (i < 3000) {
                char ch = (char)('0' + code[i]);
                tp_ajouter(&c, &ch, 1);
            }
        }
        tp_texte(&c, "\"");
        Tampon d = {0};
        tp_format(&d, "[%d,%d,%d,%d,%d,%d,%d,%d]", compte[0], compte[1], compte[2],
                  compte[3], compte[4], compte[5], compte[6], compte[7]);
        info_nombre(s, "longueur", n);
        info_nombre(s, "depart_y", y0);
        info_nombre(s, "depart_x", x0);
        info_nombre(s, "perimetre", perimetre);
        info_json(s, "code", c.d);
        info_nombre(s, "code_tronque", n > 3000);
        info_json(s, "directions", d.d);
        tp_liberer(&c);
        tp_liberer(&d);
        free(code);
        return 1;
    }
    if (OP("squelette")) {
        ti_binariser(M, N, A, T1, seuilBin, inverser);
        int it = ti_squelette(M, N, T1, R);
        if (it < 0) ECHEC("memoire insuffisante");
        info_nombre(s, "iterations", it);
        return 1;
    }

    ECHEC("Operation inconnue : %s", op);
}

static int traiter(const char *op, const char *q, int M, int N,
                   unsigned char *a, unsigned char *b,
                   Sortie *s, char *err, size_t terr)
{
    unsigned char (*T1)[N] = TI_ALLOUER(unsigned char, M, N);
    unsigned char (*T2)[N] = TI_ALLOUER(unsigned char, M, N);
    int ok = 0;
    if (!T1 || !T2) snprintf(err, terr, "memoire insuffisante");
    else ok = traiter_op(op, q, M, N, (unsigned char (*)[N])a,
                         b ? (unsigned char (*)[N])b : NULL, T1, T2, s, err, terr);
    free(T1);
    free(T2);
    return ok;
}

/* ===================================================================
 *  HTTP
 * =================================================================== */

typedef struct {
    char methode[8];
    char chemin[1024];
    char query[16384];
    unsigned char *corps;
    size_t taille_corps;
} Requete;

static void envoyer_tout(socket_t s, const char *d, size_t n)
{
    while (n > 0) {
        int morceau = (int)(n > (1u << 20) ? (1u << 20) : n);
        int k = (int)send(s, d, morceau, 0);
        if (k <= 0) return;
        d += k;
        n -= (size_t)k;
    }
}

static void repondre(socket_t s, int code, const char *statut,
                     const char *type, const char *corps, size_t n)
{
    char ent[512];
    int k = snprintf(ent, sizeof ent,
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %lu\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
        "Access-Control-Allow-Headers: Content-Type\r\n"
        "Cache-Control: no-store\r\n"
        "Connection: close\r\n\r\n",
        code, statut, type, (unsigned long)n);
    envoyer_tout(s, ent, (size_t)k);
    if (n) envoyer_tout(s, corps, n);
}

static void repondre_erreur(socket_t s, int code, const char *statut, const char *msg)
{
    Tampon t = {0};
    tp_format(&t, "{\"ok\":false,\"erreur\":\"%s\"}", msg);
    repondre(s, code, statut, "application/json; charset=utf-8", t.d, t.n);
    tp_liberer(&t);
}

/* Lit la requete complete (entetes + corps). 0 si succes. */
static int recevoir_requete(socket_t s, Requete *rq)
{
    size_t cap = 32768, n = 0;
    char *buf = (char *)malloc(cap + 1);
    if (!buf) return -1;
    char *fin = NULL;
    while (!fin) {
        if (n >= cap) { free(buf); return -1; }
        int r = (int)recv(s, buf + n, (int)(cap - n), 0);
        if (r <= 0) { free(buf); return -1; }
        n += (size_t)r;
        buf[n] = '\0';
        fin = strstr(buf, "\r\n\r\n");
    }
    size_t lgEntetes = (size_t)(fin - buf) + 4;

    char cible[17408];
    if (sscanf(buf, "%7s %17407s", rq->methode, cible) != 2) { free(buf); return -1; }
    char *pq = strchr(cible, '?');
    if (pq) {
        *pq = '\0';
        snprintf(rq->query, sizeof rq->query, "%s", pq + 1);
    } else {
        rq->query[0] = '\0';
    }
    snprintf(rq->chemin, sizeof rq->chemin, "%s", cible);

    /* Content-Length (recherche insensible a la casse) */
    size_t longueur = 0;
    for (size_t i = 0; i + 15 < lgEntetes; ++i) {
        const char *cl = "content-length:";
        size_t j = 0;
        while (j < 15) {
            char c = buf[i + j];
            if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
            if (c != cl[j]) break;
            j++;
        }
        if (j == 15) {
            longueur = (size_t)strtoul(buf + i + 15, NULL, 10);
            break;
        }
    }
    if (longueur > CORPS_MAX) { free(buf); return -2; }

    rq->taille_corps = longueur;
    rq->corps = NULL;
    if (longueur > 0) {
        rq->corps = (unsigned char *)malloc(longueur);
        if (!rq->corps) { free(buf); return -1; }
        size_t deja = n - lgEntetes;
        if (deja > longueur) deja = longueur;
        memcpy(rq->corps, buf + lgEntetes, deja);
        while (deja < longueur) {
            size_t reste = longueur - deja;
            int r = (int)recv(s, (char *)rq->corps + deja,
                              (int)(reste > (1u << 20) ? (1u << 20) : reste), 0);
            if (r <= 0) { free(buf); return -1; }
            deja += (size_t)r;
        }
    }
    free(buf);
    return 0;
}

static int nom_operation_valide(const char *op)
{
    if (!op[0]) return 0;
    for (const char *p = op; *p; ++p)
        if (!((*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9') || *p == '_'))
            return 0;
    return 1;
}

static void ajouter_histo(Tampon *t, const unsigned char *p, int h, int w)
{
    unsigned int H[256];
    ti_calcul_histogramme(h, w, (const unsigned char (*)[w])p, H);
    tp_texte(t, "[");
    for (int i = 0; i < 256; ++i) tp_format(t, i ? ",%u" : "%u", H[i]);
    tp_texte(t, "]");
}

static void ajouter_stats(Tampon *t, const unsigned char *p, int h, int w)
{
    const unsigned char (*I)[w] = (const unsigned char (*)[w])p;
    tp_format(t, "{\"luminance\":%.3f,\"contraste\":%.3f,\"contraste_minmax\":%.4f}",
              ti_luminance(h, w, I), ti_contraste_ecart_type(h, w, I),
              ti_contraste_min_max(h, w, I));
}

static void gerer_traitement(socket_t sock, Requete *rq)
{
    const char *q = rq->query;
    char op[64];
    param_texte(q, "op", op, sizeof op);
    if (!nom_operation_valide(op)) {
        repondre_erreur(sock, 400, "Bad Request", "Parametre op manquant ou invalide");
        return;
    }
    int N = param_entier(q, "largeur", 0), M = param_entier(q, "hauteur", 0);
    int avecB = param_entier(q, "image_b", 0) != 0;
    if (M < 1 || N < 1 || M > TAILLE_MAX || N > TAILLE_MAX) {
        repondre_erreur(sock, 400, "Bad Request", "Dimensions invalides (1 a 4096 pixels)");
        return;
    }
    size_t attendu = (size_t)M * (size_t)N * (avecB ? 2u : 1u);
    if (rq->taille_corps != attendu) {
        repondre_erreur(sock, 400, "Bad Request",
                        "Taille du corps differente de largeur x hauteur");
        return;
    }

    Sortie s;
    memset(&s, 0, sizeof s);
    s.palette = "gris";
    char err[256] = "";
    clock_t t0 = clock();
    int ok = traiter(op, q, M, N, rq->corps,
                     avecB ? rq->corps + (size_t)M * N : NULL, &s, err, sizeof err);
    double ms = 1000.0 * (double)(clock() - t0) / CLOCKS_PER_SEC;

    if (!ok) {
        printf("  %-22s ERREUR : %s\n", op, err);
        repondre_erreur(sock, 422, "Unprocessable Entity", err);
    } else {
        Tampon j = {0};
        tp_format(&j, "{\"ok\":true,\"op\":\"%s\",\"duree_ms\":%.2f,", op, ms);
        tp_format(&j, "\"largeur\":%d,\"hauteur\":%d,\"palette\":\"%s\",\"image\":\"",
                  s.largeur, s.hauteur, s.palette);
        tp_base64(&j, s.img, (size_t)s.largeur * s.hauteur);
        tp_texte(&j, "\",\"secondaire\":");
        if (s.img2) {
            tp_format(&j, "{\"titre\":\"%s\",\"largeur\":%d,\"hauteur\":%d,\"image\":\"",
                      s.titre2, s.largeur2, s.hauteur2);
            tp_base64(&j, s.img2, (size_t)s.largeur2 * s.hauteur2);
            tp_texte(&j, "\"}");
        } else {
            tp_texte(&j, "null");
        }
        tp_texte(&j, ",\"histo_entree\":");
        ajouter_histo(&j, rq->corps, M, N);
        tp_texte(&j, ",\"histo_sortie\":");
        ajouter_histo(&j, s.img, s.hauteur, s.largeur);
        tp_texte(&j, ",\"stats_entree\":");
        ajouter_stats(&j, rq->corps, M, N);
        tp_texte(&j, ",\"stats_sortie\":");
        ajouter_stats(&j, s.img, s.hauteur, s.largeur);
        tp_texte(&j, ",\"infos\":{");
        if (s.infos.d) tp_texte(&j, s.infos.d);
        tp_texte(&j, "}}");
        repondre(sock, 200, "OK", "application/json; charset=utf-8", j.d, j.n);
        printf("  %-22s %4dx%-4d -> %4dx%-4d  %8.1f ms\n",
               op, N, M, s.largeur, s.hauteur, ms);
        tp_liberer(&j);
    }
    fflush(stdout);
    free(s.img);
    free(s.img2);
    tp_liberer(&s.infos);
}

static const char *type_mime(const char *chemin)
{
    const char *e = strrchr(chemin, '.');
    if (!e) return "application/octet-stream";
    if (!strcmp(e, ".html")) return "text/html; charset=utf-8";
    if (!strcmp(e, ".js")) return "text/javascript; charset=utf-8";
    if (!strcmp(e, ".css")) return "text/css; charset=utf-8";
    if (!strcmp(e, ".svg")) return "image/svg+xml";
    if (!strcmp(e, ".png")) return "image/png";
    if (!strcmp(e, ".jpg") || !strcmp(e, ".jpeg")) return "image/jpeg";
    if (!strcmp(e, ".ico")) return "image/x-icon";
    if (!strcmp(e, ".json")) return "application/json";
    if (!strcmp(e, ".woff2")) return "font/woff2";
    return "application/octet-stream";
}

static void servir_fichier(socket_t sock, const char *racine, const char *chemin)
{
    if (strstr(chemin, "..") || strchr(chemin, '\\')) {
        repondre_erreur(sock, 403, "Forbidden", "Chemin interdit");
        return;
    }
    if (!strcmp(chemin, "/")) chemin = "/index.html";
    char p[2048];
    snprintf(p, sizeof p, "%s%s", racine, chemin);
    FILE *f = fopen(p, "rb");
    if (!f) {                                   /* application monopage */
        snprintf(p, sizeof p, "%s/index.html", racine);
        f = fopen(p, "rb");
    }
    if (!f) {
        const char *msg =
            "<!doctype html><meta charset=utf-8><body style='font-family:sans-serif;padding:2rem'>"
            "<h1>Serveur C actif</h1><p>Le front n'est pas construit. Lancez "
            "<code>npm run dev</code> dans <code>frontend/</code> (puis ouvrez "
            "http://localhost:5173) ou <code>npm run build</code>.</p>";
        repondre(sock, 200, "OK", "text/html; charset=utf-8", msg, strlen(msg));
        return;
    }
    Tampon t = {0};
    char bloc[65536];
    size_t k;
    while ((k = fread(bloc, 1, sizeof bloc, f)) > 0) tp_ajouter(&t, bloc, k);
    fclose(f);
    repondre(sock, 200, "OK", type_mime(p), t.d ? t.d : "", t.n);
    tp_liberer(&t);
}

int main(int argc, char **argv)
{
    int port = argc > 1 ? atoi(argv[1]) : 8080;
    const char *racine = argc > 2 ? argv[2] : "../frontend/dist";

#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        fprintf(stderr, "WSAStartup a echoue\n");
        return 1;
    }
#else
    signal(SIGPIPE, SIG_IGN);
#endif

    socket_t srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv == INVALID_SOCKET) {
        fprintf(stderr, "Impossible de creer la socket\n");
        return 1;
    }
    int un = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, (const char *)&un, sizeof un);

    struct sockaddr_in adr;
    memset(&adr, 0, sizeof adr);
    adr.sin_family = AF_INET;
    adr.sin_port = htons((unsigned short)port);
    adr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(srv, (struct sockaddr *)&adr, sizeof adr) != 0) {
        fprintf(stderr, "Port %d deja utilise ou inaccessible\n", port);
        return 1;
    }
    if (listen(srv, 16) != 0) {
        fprintf(stderr, "listen a echoue\n");
        return 1;
    }

    printf("==============================================\n");
    printf("  Serveur de traitement d'images (C)\n");
    printf("  API   : http://127.0.0.1:%d/api/traiter\n", port);
    printf("  Front : http://127.0.0.1:%d/  (dossier %s)\n", port, racine);
    printf("==============================================\n");
    fflush(stdout);

    for (;;) {
        socket_t c = accept(srv, NULL, NULL);
        if (c == INVALID_SOCKET) continue;

#ifdef _WIN32
        DWORD delai = 15000;
        setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, (const char *)&delai, sizeof delai);
#else
        struct timeval delai = {15, 0};
        setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, &delai, sizeof delai);
#endif

        static Requete rq;   /* statique : evite une grosse structure sur la pile */
        memset(&rq, 0, sizeof rq);
        int r = recevoir_requete(c, &rq);
        if (r == -2) {
            repondre_erreur(c, 413, "Payload Too Large", "Corps trop volumineux");
        } else if (r == 0) {
            if (!strcmp(rq.methode, "OPTIONS")) {
                repondre(c, 204, "No Content", "text/plain", "", 0);
            } else if (!strcmp(rq.chemin, "/api/sante")) {
                const char *m = "{\"ok\":true,\"bibliotheque\":\"traitement_image.h\"}";
                repondre(c, 200, "OK", "application/json", m, strlen(m));
            } else if (!strcmp(rq.chemin, "/api/traiter")) {
                if (strcmp(rq.methode, "POST"))
                    repondre_erreur(c, 405, "Method Not Allowed", "Utilisez POST");
                else
                    gerer_traitement(c, &rq);
            } else if (!strcmp(rq.methode, "GET")) {
                servir_fichier(c, racine, rq.chemin);
            } else {
                repondre_erreur(c, 404, "Not Found", "Ressource inconnue");
            }
        }
        free(rq.corps);
        shutdown(c, 1);
        FERMER_SOCKET(c);
    }
    return 0;
}
