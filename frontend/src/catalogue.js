// Catalogue des operations exposees par le serveur C.
// Chaque operation : op (nom cote serveur), fonction C appelee, textes
// pedagogiques et parametres (cle = nom du parametre dans l'URL).

const P = {
  bord: {
    cle: 'bord', label: 'Gestion des bords', type: 'choix', defaut: 1,
    options: [[0, 'Zéro'], [1, 'Réplication'], [2, 'Miroir'], [3, 'Partiel']],
  },
  taille: (defaut = 3, max = 15) => ({
    cle: 'taille', label: 'Taille de la fenêtre', type: 'curseur', min: 3, max, pas: 2, defaut, unite: 'px',
  }),
  operateur: {
    cle: 'operateur', label: 'Opérateur', type: 'choix', defaut: 2,
    options: [[0, 'Roberts'], [1, 'Prewitt'], [2, 'Sobel'], [3, 'Isotrope']],
  },
  seuilBin: { cle: 'seuil_bin', label: 'Seuil de binarisation', type: 'curseur', min: 1, max: 255, pas: 1, defaut: 128 },
  inverser: { cle: 'inverser', label: 'Objets sombres sur fond clair', type: 'interrupteur', defaut: 0 },
  connexite: {
    cle: 'connexite', label: 'Connexité / élément structurant', type: 'choix', defaut: 8,
    options: [[4, 'V4 (croix)'], [8, 'V8 (carré)']],
  },
  voisinage: {
    cle: 'voisinage', label: 'Masque du Laplacien', type: 'choix', defaut: 4,
    options: [[4, '4 voisins'], [8, '8 voisins']],
  },
  binaire: { cle: 'binaire', label: 'Binariser avant', type: 'interrupteur', defaut: 1 },
}

const morpho = (op, nom, fonction, resume, explication, formule, avecIterations = true) => ({
  op, nom, fonction, resume, explication, formule,
  params: [
    P.connexite,
    ...(avecIterations ? [{ cle: 'iterations', label: 'Itérations', type: 'curseur', min: 1, max: 10, pas: 1, defaut: 1 }] : []),
    P.binaire, P.seuilBin, P.inverser,
  ],
})

export const CHAPITRES = [
  {
    id: 'outils', numero: '★', titre: 'Outils de test', couleur: '#eb6263',
    operations: [
      {
        op: 'original', nom: 'Image d\'entrée', fonction: '—',
        resume: 'Affiche simplement l\'image en niveaux de gris envoyée au serveur C.',
        explication: 'Votre image est convertie en niveaux de gris (0,299 R + 0,587 G + 0,114 B) dans le navigateur, puis envoyée octet par octet au serveur C.',
        formule: 'I(x, y) ∈ [0, 255]', params: [],
      },
      {
        op: 'bruit_impulsionnel', nom: 'Bruit poivre et sel', fonction: 'générateur du serveur',
        resume: 'Ajoute des pixels noirs et blancs aléatoires : idéal pour tester le filtre médian.',
        explication: 'Une proportion p des pixels est remplacée par 0 ou 255. Utilisez « Résultat → entrée » puis appliquez un filtre médian ou moyenneur pour comparer.',
        formule: 'P(I = 0) = P(I = 255) = p / 2',
        params: [{ cle: 'proportion', label: 'Proportion de pixels bruités', type: 'curseur', min: 0, max: 0.5, pas: 0.01, defaut: 0.05 }],
      },
      {
        op: 'bruit_gaussien', nom: 'Bruit gaussien', fonction: 'générateur du serveur',
        resume: 'Ajoute un bruit additif gaussien centré.',
        explication: 'Chaque pixel reçoit un bruit tiré selon une loi normale d\'écart-type σ. Les filtres moyenneur et gaussien l\'atténuent bien.',
        formule: 'J = I + σ · N(0, 1)',
        params: [{ cle: 'sigma', label: 'Écart-type σ', type: 'curseur', min: 1, max: 60, pas: 1, defaut: 20 }],
      },
      {
        op: 'bruit_periodique', nom: 'Bruit périodique', fonction: 'générateur du serveur',
        resume: 'Superpose une sinusoïde : elle apparaît comme deux pics dans le spectre de Fourier.',
        explication: 'Passez ensuite le résultat en entrée et utilisez le filtre « Notch » du chapitre 4 en cliquant sur les pics du spectre.',
        formule: 'J = I + A · sin(2π (x cos α + y sin α) / T)',
        params: [
          { cle: 'amplitude', label: 'Amplitude A', type: 'curseur', min: 5, max: 100, pas: 1, defaut: 40 },
          { cle: 'periode', label: 'Période T', type: 'curseur', min: 2, max: 64, pas: 1, defaut: 8, unite: 'px' },
          { cle: 'angle', label: 'Orientation α', type: 'curseur', min: 0, max: 180, pas: 5, defaut: 0, unite: '°' },
        ],
      },
    ],
  },
  {
    id: 'ch1', numero: 1, titre: 'Introduction & mesures', couleur: '#338ced',
    operations: [
      {
        op: 'mesures', nom: 'Luminance et contraste', fonction: 'ti_luminance · ti_contraste_ecart_type · ti_contraste_min_max',
        resume: 'Mesures globales d\'une image : brillance moyenne et contraste.',
        explication: 'La luminance est la moyenne des niveaux de gris. Le contraste peut se mesurer par l\'écart-type des niveaux, ou par le rapport (max − min) / (max + min).',
        formule: 'L = (1/MN) Σ I(x,y)    C = √[(1/MN) Σ (I − L)²]    C′ = (max − min)/(max + min)',
        params: [],
      },
    ],
  },
  {
    id: 'ch2', numero: 2, titre: 'Traitements de base', couleur: '#e76624',
    operations: [
      {
        op: 'lineaire', nom: 'Étirement linéaire', fonction: 'ti_transformation_lineaire',
        resume: 'Étale la dynamique [min, max] de l\'image sur [0, 255].',
        explication: 'Une transformation affine qui envoie le plus petit niveau sur 0 et le plus grand sur 255. Observez l\'histogramme s\'étaler.',
        formule: 'J = 255 · (I − min) / (max − min)', params: [],
      },
      {
        op: 'saturation', nom: 'Linéaire avec saturation', fonction: 'ti_transformation_saturation',
        resume: 'Étirement entre Smin et Smax ; en dehors, saturation à 0 ou 255.',
        explication: 'Les niveaux ≤ Smin deviennent noirs, ceux ≥ Smax blancs. Entre les deux, l\'étirement est linéaire : le contraste augmente dans cette plage.',
        formule: 'J = 255 · (I − Smin) / (Smax − Smin), borné à [0, 255]',
        params: [
          { cle: 'smin', label: 'Smin', type: 'curseur', min: 0, max: 254, pas: 1, defaut: 50 },
          { cle: 'smax', label: 'Smax', type: 'curseur', min: 1, max: 255, pas: 1, defaut: 200 },
        ],
      },
      {
        op: 'morceaux', nom: 'Linéaire par morceaux', fonction: 'ti_transformation_lineaire_par_morceaux',
        resume: 'Trois segments passant par (r1, s1) et (r2, s2).',
        explication: 'Permet de renforcer le contraste d\'une plage de niveaux (pente > 1) en le réduisant ailleurs (pente < 1). Il faut 0 < r1 < r2 < 255.',
        formule: '(0,0) → (r1,s1) → (r2,s2) → (255,255)',
        params: [
          { cle: 'r1', label: 'r1', type: 'curseur', min: 1, max: 253, pas: 1, defaut: 70 },
          { cle: 's1', label: 's1', type: 'curseur', min: 0, max: 255, pas: 1, defaut: 30 },
          { cle: 'r2', label: 'r2', type: 'curseur', min: 2, max: 254, pas: 1, defaut: 180 },
          { cle: 's2', label: 's2', type: 'curseur', min: 0, max: 255, pas: 1, defaut: 220 },
        ],
      },
      {
        op: 'gamma', nom: 'Correction gamma', fonction: 'ti_transformation_gamma',
        resume: 'Transformation non linéaire : γ > 1 éclaircit les tons sombres, γ < 1 les assombrit.',
        explication: 'Le niveau est normalisé sur [0, 1] puis élevé à la puissance 1/γ. Les extrémités 0 et 255 restent fixes.',
        formule: 'J = 255 · (I / 255)^(1/γ)',
        params: [{ cle: 'gamma', label: 'γ', type: 'curseur', min: 0.1, max: 5, pas: 0.05, defaut: 1.8 }],
      },
      {
        op: 'egalisation_globale', nom: 'Égalisation d\'histogramme', fonction: 'ti_egalisation_globale',
        resume: 'Rend l\'histogramme le plus uniforme possible grâce à l\'histogramme cumulé.',
        explication: 'Chaque niveau est remplacé par la proportion de pixels qui lui sont inférieurs ou égaux. Le contraste global est maximisé.',
        formule: 'J = 255 · C(I),   C(i) = Σ_{k ≤ i} h(k) / MN', params: [],
      },
      {
        op: 'egalisation_locale', nom: 'Égalisation locale', fonction: 'ti_egalisation_locale',
        resume: 'Égalisation calculée dans une fenêtre glissante autour de chaque pixel.',
        explication: 'Fait ressortir les détails locaux, même dans des zones très sombres ou très claires. Plus la fenêtre est petite, plus l\'effet est fort (et bruité).',
        formule: 'J(x,y) = 255 · C_fenêtre(I(x,y))',
        params: [{ cle: 'taille', label: 'Taille de la fenêtre', type: 'curseur', min: 3, max: 61, pas: 2, defaut: 15, unite: 'px' }],
      },
      {
        op: 'multiplication', nom: 'Multiplication par un ratio', fonction: 'ti_multiplication_image',
        resume: 'Multiplie chaque pixel par un coefficient (avec saturation à 255).',
        explication: 'Un ratio > 1 éclaircit, < 1 assombrit. Les valeurs dépassant 255 sont saturées.',
        formule: 'J = min(255, r · I)',
        params: [{ cle: 'ratio', label: 'Ratio r', type: 'curseur', min: 0, max: 4, pas: 0.05, defaut: 1.5 }],
      },
      {
        op: 'addition', nom: 'Addition A + B', fonction: 'ti_addition_images', imageB: true,
        resume: 'Somme pixel à pixel de deux images, saturée à 255.',
        explication: 'Nécessite une seconde image (B). Sans image B chargée, l\'image A retournée horizontalement est utilisée.',
        formule: 'J = min(255, A + B)', params: [],
      },
      {
        op: 'soustraction', nom: 'Soustraction A − B', fonction: 'ti_soustraction_images', imageB: true,
        resume: 'Différence pixel à pixel, bornée à 0. Utile pour détecter des changements.',
        explication: 'Les zones identiques dans A et B deviennent noires.',
        formule: 'J = max(0, A − B)', params: [],
      },
      {
        op: 'fusion', nom: 'Fusion (fondu)', fonction: 'ti_fusion_images', imageB: true,
        resume: 'Mélange pondéré de deux images.',
        explication: 'α = 1 donne A, α = 0 donne B.',
        formule: 'J = α · A + (1 − α) · B',
        params: [{ cle: 'alpha', label: 'α', type: 'curseur', min: 0, max: 1, pas: 0.01, defaut: 0.5 }],
      },
      {
        op: 'et', nom: 'ET logique', fonction: 'ti_image_and', imageB: true,
        resume: 'Intersection de deux images binaires.',
        explication: 'Les deux images sont binarisées avec le seuil choisi, puis un pixel est blanc s\'il est blanc dans A ET dans B.',
        formule: 'J = A ∧ B', params: [P.seuilBin],
      },
      {
        op: 'ou', nom: 'OU logique', fonction: 'ti_image_or', imageB: true,
        resume: 'Union de deux images binaires.',
        explication: 'Un pixel est blanc s\'il est blanc dans A OU dans B (après binarisation).',
        formule: 'J = A ∨ B', params: [P.seuilBin],
      },
      {
        op: 'xou', nom: 'OU exclusif', fonction: 'ti_image_xor', imageB: true,
        resume: 'Pixels blancs dans une seule des deux images.',
        explication: 'Met en évidence les différences entre deux images binaires.',
        formule: 'J = A ⊕ B', params: [P.seuilBin],
      },
      {
        op: 'non', nom: 'NON logique', fonction: 'ti_image_not',
        resume: 'Inverse une image binaire.',
        explication: 'L\'image est binarisée puis inversée : objet ↔ fond.',
        formule: 'J = ¬A', params: [P.seuilBin],
      },
      {
        op: 'zoom_ppv', nom: 'Zoom plus proche voisin', fonction: 'ti_interpolation_plus_proche_voisin',
        resume: 'Agrandissement par répétition des pixels : effet « pixelisé ».',
        explication: 'Chaque pixel de sortie prend la valeur du pixel source le plus proche.',
        formule: 'J(x, y) = I(⌊x/f⌋, ⌊y/f⌋)',
        params: [{ cle: 'facteur', label: 'Facteur f', type: 'curseur', min: 1, max: 4, pas: 1, defaut: 2, unite: '×' }],
      },
      {
        op: 'zoom_bilineaire', nom: 'Zoom bilinéaire', fonction: 'ti_interpolation_bilineaire',
        resume: 'Interpolation linéaire selon x puis selon y : résultat plus doux.',
        explication: 'La valeur est une moyenne des 4 voisins pondérée par la distance.',
        formule: 'J = (1−a)(1−b) I₀₀ + a(1−b) I₀₁ + (1−a) b I₁₀ + a b I₁₁',
        params: [{ cle: 'facteur', label: 'Facteur f', type: 'curseur', min: 1, max: 4, pas: 1, defaut: 2, unite: '×' }],
      },
      {
        op: 'zoom_cubique', nom: 'Zoom cubique ×2', fonction: 'ti_interpolation_cubique_x2',
        resume: 'Demi-pixels calculés avec la formule cubique du cours, sur 4 voisins.',
        explication: 'La formule 1D est appliquée sur les lignes, puis sur les colonnes. Les contours restent plus nets qu\'en bilinéaire.',
        formule: 'I(½) = (−I₋₁ + 9 I₀ + 9 I₁ − I₂) / 16', params: [],
      },
      {
        op: 'convolution', nom: 'Convolution libre', fonction: 'ti_convolution_2D_bord',
        resume: 'Saisissez votre propre noyau et observez son effet.',
        explication: 'Le noyau est retourné (convolution mathématique), puis la somme est divisée par la normalisation (0 = somme des coefficients) et le biais est ajouté.',
        formule: 'J(x,y) = (1/n) Σ h(i,j) · I(x−i, y−j) + biais',
        params: [
          { cle: 'taille', label: 'Taille du noyau', type: 'choix', defaut: 3, options: [[3, '3 × 3'], [5, '5 × 5'], [7, '7 × 7']] },
          { cle: 'noyau', label: 'Coefficients', type: 'noyau', defaut: '0,0,0,0,1,0,0,0,0' },
          { cle: 'normalisation', label: 'Normalisation (0 = auto)', type: 'nombre', defaut: 0 },
          { cle: 'biais', label: 'Biais', type: 'curseur', min: -128, max: 128, pas: 1, defaut: 0 },
          P.bord,
        ],
      },
    ],
  },
  {
    id: 'ch3', numero: 3, titre: 'Convolution & filtrage', couleur: '#00a888',
    operations: [
      {
        op: 'moyenneur', nom: 'Filtre moyenneur', fonction: 'ti_filtre_moyenneur',
        resume: 'Passe-bas : remplace chaque pixel par la moyenne de son voisinage.',
        explication: 'Réduit le bruit mais rend les contours flous. Le choix du traitement des bords se voit sur le pourtour de l\'image.',
        formule: 'h = (1/K²) · 1_{K×K}', params: [P.taille(3, 31), P.bord],
      },
      {
        op: 'gaussien_5x5', nom: 'Gaussien 5 × 5 du cours', fonction: 'ti_filtre_gaussien_5x5',
        resume: 'Le noyau gaussien entier du cours, de somme 98.',
        explication: 'Les pixels proches du centre ont plus de poids : le flou est plus naturel qu\'avec la moyenne.',
        formule: '[1 2 3 2 1; 2 6 8 6 2; 3 8 10 8 3; 2 6 8 6 2; 1 2 3 2 1] / 98', params: [P.bord],
      },
      {
        op: 'gaussien', nom: 'Gaussien (σ réglable)', fonction: 'ti_filtre_gaussien',
        resume: 'Noyau gaussien calculé, de taille 2⌈3σ⌉ + 1.',
        explication: 'σ contrôle la force du lissage. Le noyau est normalisé par la somme de ses coefficients.',
        formule: 'h(x, y) = exp(−(x² + y²) / 2σ²)',
        params: [{ cle: 'sigma', label: 'σ', type: 'curseur', min: 0.3, max: 5, pas: 0.1, defaut: 1.5 }, P.bord],
      },
      {
        op: 'median', nom: 'Filtre médian', fonction: 'ti_filtre_median',
        resume: 'Filtre non linéaire : la médiane des voisins. Supprime le bruit poivre et sel.',
        explication: 'Exemple du cours : 30 10 20 / 10 250 20 / 25 10 30 → médiane 20 (la moyenne donnerait 45). Les contours sont préservés.',
        formule: 'J(x, y) = médiane{ I(v), v ∈ V(x, y) }', params: [P.taille(3)],
      },
      {
        op: 'min', nom: 'Filtre minimum', fonction: 'ti_filtre_min',
        resume: 'Plus petite valeur du voisinage : élimine les points blancs isolés.',
        explication: 'Avec K = 3, c\'est le minimum sur le voisinage V8. Les zones sombres s\'étendent.',
        formule: 'J(x, y) = min{ I(v), v ∈ V(x, y) }', params: [P.taille(3)],
      },
      {
        op: 'max', nom: 'Filtre maximum', fonction: 'ti_filtre_max',
        resume: 'Plus grande valeur du voisinage : élimine les points noirs isolés.',
        explication: 'Avec K = 3, c\'est le maximum sur le voisinage V8. Les zones claires s\'étendent.',
        formule: 'J(x, y) = max{ I(v), v ∈ V(x, y) }', params: [P.taille(3)],
      },
      {
        op: 'rehausseur', nom: 'Rehausseur (passe-haut)', fonction: 'ti_filtre_rehausseur',
        resume: 'Accentue les détails : image + contours.',
        explication: 'Ce noyau vaut identité − Laplacien : les hautes fréquences sont amplifiées.',
        formule: 'h = [0 −1 0; −1 5 −1; 0 −1 0]', params: [],
      },
    ],
  },
  {
    id: 'ch4', numero: 4, titre: 'Transformée de Fourier', couleur: '#d28e05',
    operations: [
      {
        op: 'spectre', nom: 'Spectre d\'amplitude', fonction: 'ti_fourier_spectre',
        resume: 'FFT 2D de l\'image complétée par des zéros jusqu\'à une puissance de 2.',
        explication: 'Le résultat affiche log(1 + |F|) après permutation des quadrants : la composante continue est au centre, les hautes fréquences sur les bords.',
        formule: 'F(u,v) = Σ I(x,y) e^{−2iπ(ux/P + vy/Q)}    |F| = √(Re² + Im²)', params: [],
      },
      {
        op: 'fft_passe_bas', nom: 'Passe-bas idéal', fonction: 'ti_fourier_filtrage (TI_FFT_PASSE_BAS)',
        resume: 'On ne garde que les fréquences à une distance ≤ D0 du centre.',
        explication: 'Lisse l\'image. Le filtre idéal crée des oscillations (effet Gibbs) autour des contours. Le spectre filtré est affiché à droite.',
        formule: 'H(u,v) = 1 si D(u,v) ≤ D0, 0 sinon',
        params: [{ cle: 'd0', label: 'Rayon de coupure D0', type: 'curseur', min: 1, max: 256, pas: 1, defaut: 30 }],
      },
      {
        op: 'fft_passe_haut', nom: 'Passe-haut idéal', fonction: 'ti_fourier_filtrage (TI_FFT_PASSE_HAUT)',
        resume: 'On supprime les basses fréquences : seuls les détails et contours restent.',
        explication: 'Le résultat est signé : il est normalisé entre min et max pour l\'affichage.',
        formule: 'H(u,v) = 0 si D(u,v) ≤ D0, 1 sinon',
        params: [{ cle: 'd0', label: 'Rayon de coupure D0', type: 'curseur', min: 1, max: 256, pas: 1, defaut: 15 }],
      },
      {
        op: 'fft_rehaussement', nom: 'Rehaussement de contraste', fonction: 'ti_fourier_filtrage (TI_FFT_REHAUSSEMENT)',
        resume: 'Image originale + k × passe-haut, éventuellement suivi d\'une égalisation.',
        explication: 'Comme dans le cours : on renforce les hautes fréquences puis on peut égaliser l\'histogramme.',
        formule: 'J = I + k · PH_{D0}(I)',
        params: [
          { cle: 'd0', label: 'Rayon D0', type: 'curseur', min: 1, max: 256, pas: 1, defaut: 15 },
          { cle: 'k', label: 'Gain k', type: 'curseur', min: 0, max: 4, pas: 0.1, defaut: 1 },
          { cle: 'egaliser', label: 'Égaliser ensuite', type: 'interrupteur', defaut: 0 },
        ],
      },
      {
        op: 'fft_notch', nom: 'Filtre Notch (bruit périodique)', fonction: 'ti_fourier_filtrage (TI_FFT_NOTCH)', clic: 'notch',
        resume: 'Supprime deux pics symétriques (u0, v0) et (−u0, −v0) du spectre.',
        explication: 'Cliquez directement sur un pic lumineux du spectre filtré (à droite) pour y placer le filtre. Pour essayer : ajoutez d\'abord un « Bruit périodique ».',
        formule: 'H = 0 si D((u,v), ±(u0,v0)) ≤ r',
        params: [
          { cle: 'u0', label: 'u0 (ligne / centre)', type: 'curseur', min: -512, max: 512, pas: 1, defaut: 0 },
          { cle: 'v0', label: 'v0 (colonne / centre)', type: 'curseur', min: -512, max: 512, pas: 1, defaut: 64 },
          { cle: 'rayon', label: 'Rayon r', type: 'curseur', min: 1, max: 30, pas: 1, defaut: 4 },
        ],
      },
    ],
  },
  {
    id: 'ch5', numero: 5, titre: 'Détection de contours', couleur: '#e24d8b',
    operations: [
      {
        op: 'derivee', nom: 'Dérivée simple', fonction: 'ti_derivee_simple',
        resume: 'Masques [−1 1] ou [−1 0 1] selon x ou y.',
        explication: 'Un contour est une variation brutale de niveau de gris : la dérivée y est grande. On affiche sa valeur absolue.',
        formule: '∂I/∂x ≈ I(x+1) − I(x)   ou   I(x+1) − I(x−1)',
        params: [
          { cle: 'axe', label: 'Direction', type: 'choix', defaut: 0, options: [[0, 'Selon x'], [1, 'Selon y']] },
          { cle: 'centree', label: 'Masque centré [−1 0 1]', type: 'interrupteur', defaut: 0 },
        ],
      },
      {
        op: 'gradient', nom: 'Gradient (Roberts, Prewitt, Sobel)', fonction: 'ti_contours_gradient',
        resume: 'Composantes Gx, Gy ou norme du gradient.',
        explication: 'Sobel pondère la ligne centrale par 2, l\'isotrope par √2. La norme L1 |Gx| + |Gy| est une approximation rapide.',
        formule: 'Sobel Gx = [−1 0 1; −2 0 2; −1 0 1]    |G| = √(Gx² + Gy²)',
        params: [
          P.operateur,
          { cle: 'composante', label: 'Affichage', type: 'choix', defaut: 2, options: [[0, '|Gx|'], [1, '|Gy|'], [2, '√(Gx²+Gy²)'], [3, '|Gx|+|Gy|']] },
        ],
      },
      {
        op: 'direction', nom: 'Direction du gradient', fonction: 'ti_direction_gradient',
        resume: 'Angle θ du gradient, représenté par une teinte de couleur.',
        explication: 'Chaque couleur correspond à une orientation. Les pixels dont la norme est sous le seuil restent noirs.',
        formule: 'θ = atan2(Gy, Gx)',
        params: [P.operateur, { cle: 'seuil', label: 'Norme minimale', type: 'curseur', min: 0, max: 255, pas: 1, defaut: 30 }],
      },
      {
        op: 'seuil_gradient', nom: 'Seuillage du gradient', fonction: 'ti_seuillage_gradient',
        resume: 'Contour si la norme du gradient dépasse S (cours : S = 25, S = 60).',
        explication: 'Un seuil bas donne des contours épais et du bruit. Un seuil haut fait perdre des contours faibles.',
        formule: 'C(x,y) = 1 si |G(x,y)| ≥ S',
        params: [P.operateur, { cle: 'seuil', label: 'Seuil S', type: 'curseur', min: 0, max: 255, pas: 1, defaut: 60 }],
      },
      {
        op: 'laplacien', nom: 'Laplacien', fonction: 'ti_laplacien',
        resume: 'Dérivée seconde : |∇²I| met en valeur les contours fins.',
        explication: 'Le Laplacien est très sensible au bruit. On affiche sa valeur absolue.',
        formule: '[0 1 0; 1 −4 1; 0 1 0]   ou   [1 1 1; 1 −8 1; 1 1 1]', params: [P.voisinage],
      },
      {
        op: 'rehaussement_laplacien', nom: 'Rehaussement par Laplacien', fonction: 'ti_rehaussement_laplacien',
        resume: 'On soustrait le Laplacien pour accentuer les contours.',
        explication: 'Avec k = 1 et 4 voisins, on retrouve le noyau rehausseur [0 −1 0; −1 5 −1; 0 −1 0].',
        formule: 'J = I − k · ∇²I',
        params: [P.voisinage, { cle: 'k', label: 'Gain k', type: 'curseur', min: 0, max: 3, pas: 0.1, defaut: 1 }],
      },
      {
        op: 'passages_zero', nom: 'Passages par zéro', fonction: 'ti_passages_par_zero',
        resume: 'Les contours sont là où le Laplacien change de signe.',
        explication: 'On lisse d\'abord avec une gaussienne (σ), ce qui revient au filtre LoG. Seuls les changements de signe d\'amplitude > seuil sont gardés.',
        formule: '∇²I(p) · ∇²I(q) < 0  et  |∇²I(p) − ∇²I(q)| > seuil',
        params: [
          P.voisinage,
          { cle: 'sigma', label: 'Lissage σ (0 = aucun)', type: 'curseur', min: 0, max: 4, pas: 0.1, defaut: 2 },
          { cle: 'seuil', label: 'Seuil', type: 'curseur', min: 0, max: 100, pas: 1, defaut: 10 },
        ],
      },
      {
        op: 'nms', nom: 'Suppression des non-maxima', fonction: 'ti_suppression_non_maxima',
        resume: 'Amincit les contours à 1 pixel d\'épaisseur.',
        explication: 'Un pixel n\'est gardé que si sa norme est maximale parmi ses deux voisins dans la direction du gradient.',
        formule: 'garder p si |G(p)| ≥ |G(p ± d_θ)|', params: [P.operateur],
      },
      {
        op: 'canny', nom: 'Chaîne complète (type Canny)', fonction: 'ti_canny',
        resume: 'Lissage gaussien → Sobel → non-maxima → hystérésis.',
        explication: 'Enchaîne les notions des chapitres 3, 5 et 7 pour obtenir des contours fins et continus.',
        formule: 'hystérésis(NMS(|∇(G_σ * I)|), bas, haut)',
        params: [
          { cle: 'sigma', label: 'σ', type: 'curseur', min: 0.5, max: 4, pas: 0.1, defaut: 1.4 },
          { cle: 'bas', label: 'Seuil bas', type: 'curseur', min: 0, max: 255, pas: 1, defaut: 20 },
          { cle: 'haut', label: 'Seuil haut', type: 'curseur', min: 0, max: 255, pas: 1, defaut: 60 },
        ],
      },
      {
        op: 'hough', nom: 'Transformée de Hough', fonction: 'ti_hough_droites',
        resume: 'Détection de droites dans l\'espace (ρ, θ).',
        explication: 'Chaque pixel de contour vote pour toutes les droites qui passent par lui. Les pics de l\'accumulateur (à droite) sont les droites détectées.',
        formule: 'ρ = x cos θ + y sin θ,   θ ∈ [−90°, 90°[',
        params: [
          { cle: 'seuil', label: 'Seuil de contour (Sobel)', type: 'curseur', min: 10, max: 255, pas: 1, defaut: 80 },
          { cle: 'nb', label: 'Nombre de droites', type: 'curseur', min: 1, max: 30, pas: 1, defaut: 6 },
        ],
      },
    ],
  },
  {
    id: 'ch6', numero: 6, titre: 'Segmentation', couleur: '#0aac23',
    operations: [
      {
        op: 'seuillage', nom: 'Seuillage simple', fonction: 'ti_seuillage',
        resume: 'Binarisation : blanc si I ≥ T.',
        explication: 'Le seuil idéal se situe souvent dans la vallée entre deux modes de l\'histogramme.',
        formule: 'g(x,y) = 1 si f(x,y) ≥ T, 0 sinon',
        params: [{ cle: 'seuil', label: 'Seuil T', type: 'curseur', min: 0, max: 255, pas: 1, defaut: 128 }],
      },
      {
        op: 'seuillage_multiple', nom: 'Multi-seuillage', fonction: 'ti_seuillage_multiple',
        resume: 'n seuils → n + 1 classes de niveaux.',
        explication: 'Saisissez des seuils séparés par des virgules. Chaque classe est affichée avec un niveau de gris régulièrement espacé.',
        formule: 'classe = nombre de seuils ≤ I',
        params: [{ cle: 'seuils', label: 'Seuils (séparés par des virgules)', type: 'texte', defaut: '85,170' }],
      },
      {
        op: 'seuil_auto', nom: 'Seuil automatique / Otsu', fonction: 'ti_seuil_moyenne · ti_seuil_milieu · ti_seuil_otsu',
        resume: 'Choix automatique de T : moyenne, (max + min)/2 ou méthode d\'Otsu.',
        explication: 'Otsu balaye tous les seuils et retient celui qui minimise la variance intra-classe. Le seuil trouvé s\'affiche dans les résultats.',
        formule: 'Otsu : T* = argmin_T [ P₁(T) σ₁²(T) + P₂(T) σ₂²(T) ]',
        params: [{ cle: 'methode', label: 'Méthode', type: 'choix', defaut: 2, options: [[0, 'Moyenne'], [1, '(max+min)/2'], [2, 'Otsu']] }],
      },
      {
        op: 'seuillage_local', nom: 'Seuillage local adaptatif', fonction: 'ti_seuillage_local',
        resume: 'Un seuil d\'Otsu par bloc : robuste aux éclairages non uniformes.',
        explication: 'Les blocs homogènes (variance < minimum) ne sont pas seuillés localement : ils sont classés entièrement d\'après le seuil global.',
        formule: 'T_bloc = Otsu(bloc) si σ²_bloc ≥ σ²_min',
        params: [
          { cle: 'bloc', label: 'Taille des blocs', type: 'curseur', min: 8, max: 256, pas: 8, defaut: 32, unite: 'px' },
          { cle: 'variance_min', label: 'Variance minimale', type: 'curseur', min: 0, max: 2000, pas: 10, defaut: 100 },
        ],
      },
      {
        op: 'kmeans', nom: 'K-moyennes', fonction: 'ti_kmeans',
        resume: 'Regroupe les niveaux de gris en k classes.',
        explication: 'Alternance : affectation de chaque niveau au centre le plus proche, puis recalcul des centres, jusqu\'à stabilité. Chaque pixel prend la valeur de son centre.',
        formule: 'c_j = moyenne{ I : |I − c_j| minimal }',
        params: [
          { cle: 'k', label: 'Nombre de classes k', type: 'curseur', min: 2, max: 8, pas: 1, defaut: 3 },
          { cle: 'iterations', label: 'Itérations max', type: 'curseur', min: 1, max: 100, pas: 1, defaut: 50 },
        ],
      },
      {
        op: 'split_merge', nom: 'Division-fusion', fonction: 'ti_split_and_merge',
        resume: 'Quadtree : on divise les blocs hétérogènes, puis on fusionne les voisins homogènes.',
        explication: 'Un bloc est homogène si max − min ≤ seuil. Chaque région finale est peinte avec sa moyenne.',
        formule: 'homogène(R) ⇔ max(R) − min(R) ≤ seuil',
        params: [{ cle: 'seuil', label: 'Seuil d\'homogénéité', type: 'curseur', min: 0, max: 128, pas: 1, defaut: 30 }],
      },
      {
        op: 'croissance', nom: 'Croissance de régions', fonction: 'ti_croissance_region', clic: 'germes',
        resume: 'Cliquez sur l\'image d\'entrée pour poser des germes.',
        explication: 'À partir de chaque germe, on ajoute les 4-voisins dont le niveau est proche de la moyenne de la région. Sans germe, le centre de l\'image est utilisé.',
        formule: 'ajouter q si |I(q) − μ_R| ≤ seuil',
        params: [{ cle: 'seuil', label: 'Tolérance', type: 'curseur', min: 1, max: 80, pas: 1, defaut: 20 }],
      },
    ],
  },
  {
    id: 'ch7', numero: 7, titre: 'Images binaires', couleur: '#9887ef',
    operations: [
      {
        op: 'binariser', nom: 'Binarisation', fonction: 'ti_binariser',
        resume: 'Point de départ des traitements binaires : objet = blanc.',
        explication: 'Si vos objets sont sombres sur fond clair, activez l\'inversion.',
        formule: 'B = 255 si I ≥ seuil (ou < seuil si inversé)', params: [P.seuilBin, P.inverser],
      },
      {
        op: 'etiquetage', nom: 'Étiquetage en composantes connexes', fonction: 'ti_etiquetage',
        resume: 'Chaque objet reçoit un numéro (et une couleur).',
        explication: 'Premier balayage avec table d\'équivalence, puis renumérotation. En 4-connexité, deux pixels en diagonale ne sont pas reliés.',
        formule: 'E(p) = E(q) si p et q sont connexes (V4 ou V8)',
        params: [P.connexite, P.seuilBin, P.inverser],
      },
      morpho('erosion', 'Érosion', 'ti_erosion',
        'Rétrécit les objets, supprime les petits éléments.',
        'Un pixel reste objet seulement si tout l\'élément structurant centré sur lui est dans l\'objet.',
        'A ⊖ B = { p : B_p ⊆ A }'),
      morpho('dilatation', 'Dilatation', 'ti_dilatation',
        'Grossit les objets, bouche les petits trous.',
        'Un pixel devient objet si l\'élément structurant centré sur lui touche l\'objet.',
        'A ⊕ B = { p : B_p ∩ A ≠ ∅ }'),
      morpho('ouverture', 'Ouverture', 'ti_ouverture',
        'Érosion puis dilatation : supprime les petits objets et lisse les contours.',
        'La forme des gros objets est conservée. Avec n itérations : n érosions puis n dilatations.',
        'A ∘ B = (A ⊖ B) ⊕ B'),
      morpho('fermeture', 'Fermeture', 'ti_fermeture',
        'Dilatation puis érosion : bouche les trous et relie les objets proches.',
        'Avec n itérations : n dilatations puis n érosions.',
        'A • B = (A ⊕ B) ⊖ B'),
      morpho('gradient_interne', 'Gradient interne', 'ti_gradient_interne',
        'Contour intérieur des objets.', 'Ce qui disparaît lors d\'une érosion.',
        'A − (A ⊖ B)', false),
      morpho('gradient_externe', 'Gradient externe', 'ti_gradient_externe',
        'Contour extérieur des objets.', 'Ce qui apparaît lors d\'une dilatation.',
        '(A ⊕ B) − A', false),
      morpho('gradient_morpho', 'Gradient morphologique', 'ti_gradient_morphologique',
        'Contour épais à cheval sur la frontière.', 'Différence entre la dilatation et l\'érosion.',
        '(A ⊕ B) − (A ⊖ B)', false),
      {
        op: 'distance', nom: 'Carte de distance D4 / D8', fonction: 'ti_carte_distance',
        resume: 'Distance de chaque pixel objet au fond le plus proche.',
        explication: 'Calcul par deux balayages (aller puis retour). Plus un pixel est clair, plus il est loin du bord de l\'objet.',
        formule: 'D4 = |dx| + |dy|    D8 = max(|dx|, |dy|)',
        params: [
          { cle: 'type', label: 'Distance', type: 'choix', defaut: 4, options: [[4, 'D4 (city-block)'], [8, 'D8 (échiquier)']] },
          P.seuilBin, P.inverser,
        ],
      },
      {
        op: 'hysteresis', nom: 'Seuillage par hystérésis', fonction: 'ti_seuillage_hysteresis',
        resume: 'Garde les pixels forts et les pixels moyens qui leur sont connectés.',
        explication: 'Appliqué par défaut à la norme du gradient de Sobel : les contours restent continus sans garder le bruit isolé.',
        formule: 'pixels ≥ haut  ∪  { p ≥ bas connexes à un pixel ≥ haut }',
        params: [
          { cle: 'bas', label: 'Seuil bas', type: 'curseur', min: 0, max: 255, pas: 1, defaut: 30 },
          { cle: 'haut', label: 'Seuil haut', type: 'curseur', min: 0, max: 255, pas: 1, defaut: 80 },
          { cle: 'source', label: 'Appliquer sur', type: 'choix', defaut: 0, options: [[0, 'Gradient Sobel'], [1, 'Image directe']] },
        ],
      },
      {
        op: 'freeman', nom: 'Code de Freeman', fonction: 'ti_code_freeman',
        resume: 'Code de chaîne du contour du premier objet (en haut à gauche).',
        explication: 'Le contour est parcouru dans le sens horaire. Chaque pas est codé par une direction de 0 à 7 (0 = E, 2 = N, 4 = O, 6 = S).',
        formule: '3 2 1 / 4 · 0 / 5 6 7',
        params: [P.seuilBin, P.inverser],
      },
      {
        op: 'squelette', nom: 'Squelettisation', fonction: 'ti_squelette',
        resume: 'Amincit les objets jusqu\'à une ligne de 1 pixel (Zhang-Suen).',
        explication: 'On retire itérativement les pixels de bord qui ne cassent pas la connexité de l\'objet.',
        formule: '2 ≤ B(p) ≤ 6,  A(p) = 1,  conditions sur P2, P4, P6, P8',
        params: [P.seuilBin, P.inverser],
      },
    ],
  },
  {
    id: 'ch8', numero: 8, titre: 'Texture', couleur: '#d55181',
    operations: [
      {
        op: 'stats_texture', nom: 'Statistiques du 1er ordre', fonction: 'ti_stats_premier_ordre',
        resume: 'Moyenne, variance, skewness, kurtosis, uniformité, entropie de l\'histogramme.',
        explication: 'Ces mesures décrivent la répartition des niveaux de gris sans tenir compte de leur position. Skewness < 0 : histogramme étalé vers le sombre. Kurtosis élevé : histogramme pointu. Entropie élevée : texture riche et désordonnée.',
        formule: 'μₙ = Σ (i − m)ⁿ p(i)    U = Σ p(i)²    e = −Σ p(i) log₂ p(i)',
        params: [],
      },
      {
        op: 'carte_texture', nom: 'Carte de texture locale', fonction: 'ti_carte_texture',
        resume: 'Calcule une mesure statistique dans une fenêtre autour de chaque pixel.',
        explication: 'Les zones de même texture prennent une teinte homogène : c\'est le principe de la détection de texture par blocs. La variance et l\'entropie séparent bien les zones lisses des zones granuleuses.',
        formule: 'C(x, y) = mesure(histogramme de la fenêtre centrée en (x, y))',
        params: [
          { cle: 'mesure', label: 'Mesure', type: 'choix', defaut: 1,
            options: [[0, 'Moyenne'], [1, 'Variance'], [2, 'Skewness'], [3, 'Kurtosis'], [4, 'Entropie'], [5, 'Uniformité']] },
          P.taille(15, 41),
        ],
      },
      {
        op: 'chi2_carte', nom: 'Similarité χ² à une référence', fonction: 'ti_carte_chi2', clic: 'reference',
        resume: 'Cliquez sur une texture : les zones qui lui ressemblent deviennent noires.',
        explication: 'On compare l\'histogramme local de chaque pixel à celui de la fenêtre de référence avec la distance du χ². 0 = histogrammes identiques, 1 = complètement différents.',
        formule: 'χ²(hᵢ, hⱼ) = ½ Σ (hᵢ(m) − hⱼ(m))² / (hᵢ(m) + hⱼ(m))',
        params: [
          P.taille(15, 61),
          { cle: 'classes', label: 'Classes de l\'histogramme', type: 'choix', defaut: 16, options: [[8, '8'], [16, '16'], [32, '32'], [64, '64']] },
          { cle: 'refy', type: 'cache', defaut: -1 },
          { cle: 'refx', type: 'cache', defaut: -1 },
        ],
      },
      {
        op: 'comparer_textures', nom: 'Comparer deux textures', fonction: 'ti_distance_chi2, ti_vecteur_texture', imageB: true,
        resume: 'Distance χ² entre histogrammes et distance euclidienne entre vecteurs de caractéristiques.',
        explication: 'Chaque image est résumée par un vecteur (moyenne, écart-type, skewness, kurtosis, entropie, énergie, inertie, MDI). Deux textures proches ont des vecteurs proches. Le résultat montre A à gauche et B à droite.',
        formule: 'd(A, B) = ‖v_A − v_B‖₂',
        params: [{ cle: 'classes', label: 'Classes de l\'histogramme', type: 'choix', defaut: 32, options: [[8, '8'], [16, '16'], [32, '32'], [64, '64'], [256, '256']] }],
      },
      {
        op: 'cooccurrence', nom: 'Matrice de co-occurrence', fonction: 'ti_cooccurrence, ti_haralick',
        resume: 'Compte les couples de niveaux (i, j) séparés d\'une distance d dans une direction θ.',
        explication: 'L\'image est d\'abord réduite à Ng niveaux. La matrice apparaît à droite (log). Diagonale chargée : texture lisse. Matrice étalée : texture contrastée. Les paramètres de Haralick résument la matrice.',
        formule: 'P(i, j) = #{ (p, q) : I(p) = i, I(q) = j, q = p + d·(cos θ, sin θ) }',
        params: [
          { cle: 'niveaux', label: 'Niveaux Ng', type: 'choix', defaut: 8, options: [[4, '4'], [8, '8'], [16, '16'], [32, '32'], [64, '64']] },
          { cle: 'distance', label: 'Distance d', type: 'curseur', min: 1, max: 10, pas: 1, defaut: 1, unite: 'px' },
          { cle: 'angle', label: 'Direction θ', type: 'choix', defaut: 0, options: [[0, '0° →'], [45, '45° ↘'], [90, '90° ↓'], [135, '135° ↙']] },
        ],
      },
      {
        op: 'carte_haralick', nom: 'Carte de Haralick', fonction: 'ti_carte_haralick',
        resume: 'Un paramètre de Haralick calculé localement autour de chaque pixel.',
        explication: 'Pour chaque fenêtre, on construit la matrice de co-occurrence puis on en tire une mesure. L\'inertie (contraste) met en évidence les textures à fortes variations.',
        formule: 'Énergie Σp²   Inertie Σ(i−j)²p   Entropie −Σp log p   MDI Σ p / (1 + (i−j)²)',
        params: [
          { cle: 'mesure', label: 'Mesure', type: 'choix', defaut: 1, options: [[0, 'Énergie'], [1, 'Inertie'], [2, 'Entropie'], [3, 'MDI']] },
          P.taille(11, 31),
          { cle: 'niveaux', label: 'Niveaux Ng', type: 'choix', defaut: 8, options: [[4, '4'], [8, '8'], [16, '16']] },
          { cle: 'distance', label: 'Distance d', type: 'curseur', min: 1, max: 5, pas: 1, defaut: 1, unite: 'px' },
          { cle: 'angle', label: 'Direction θ', type: 'choix', defaut: 0, options: [[0, '0°'], [45, '45°'], [90, '90°'], [135, '135°']] },
        ],
      },
      {
        op: 'gabor', nom: 'Filtre de Gabor', fonction: 'ti_filtre_gabor',
        resume: 'Répond fortement aux motifs d\'une fréquence et d\'une orientation données.',
        explication: 'Une sinusoïde modulée par une gaussienne. La partie réelle (cos) et imaginaire (sin) sont combinées en norme² = Re² + Im². Le noyau est affiché à droite. Moyenne et écart-type de la norme² forment les caractéristiques de texture.',
        formule: 'G = exp(−(x² + y²) / 2σ²) · e^{ i 2π (x cos θ + y sin θ) / λ }',
        params: [
          { cle: 'sigma', label: 'Écart-type σ', type: 'curseur', min: 0.5, max: 6.5, pas: 0.5, defaut: 3 },
          { cle: 'lambda', label: 'Longueur d\'onde λ', type: 'curseur', min: 2, max: 32, pas: 1, defaut: 8, unite: 'px' },
          { cle: 'theta', label: 'Orientation θ', type: 'curseur', min: 0, max: 165, pas: 15, defaut: 0, unite: '°' },
          { cle: 'affichage', label: 'Affichage', type: 'choix', defaut: 2, options: [[0, 'Réel (cos)'], [1, 'Imaginaire (sin)'], [2, 'Norme²']] },
        ],
      },
      {
        op: 'banque_gabor', nom: 'Banque de filtres de Gabor', fonction: 'ti_filtre_gabor (2 échelles × n orientations)',
        resume: 'Applique plusieurs filtres et donne le vecteur de caractéristiques de la texture.',
        explication: 'Deux échelles (λ et 2λ) et n orientations. L\'image montre l\'énergie cumulée ; le tableau donne moyenne et écart-type de la norme² pour chaque filtre.',
        formule: 'v = [ μ₁, σ₁, μ₂, σ₂, … ]',
        params: [
          { cle: 'orientations', label: 'Orientations', type: 'curseur', min: 1, max: 8, pas: 1, defaut: 4 },
          { cle: 'lambda', label: 'Longueur d\'onde de base λ', type: 'curseur', min: 2, max: 16, pas: 1, defaut: 6, unite: 'px' },
        ],
      },
      {
        op: 'pyramide', nom: 'Pyramide et aliasing', fonction: 'ti_reduction_moitie',
        resume: 'Réduit l\'image par 2 plusieurs fois, avec ou sans lissage préalable.',
        explication: 'Sans lissage, on garde un pixel sur deux : les fines rayures se replient et créent du moiré (aliasing). Avec le gaussien 5×5 avant chaque réduction, le moiré disparaît. Testez sur l\'exemple « Mire ».',
        formule: 'R(y, x) = (G ∗ I)(2y, 2x)',
        params: [
          { cle: 'niveaux', label: 'Niveaux de réduction', type: 'curseur', min: 1, max: 6, pas: 1, defaut: 2 },
          { cle: 'lisser', label: 'Lissage gaussien (anti-aliasing)', type: 'interrupteur', defaut: 1 },
          { cle: 'agrandir', label: 'Réafficher à la taille d\'origine', type: 'interrupteur', defaut: 1 },
        ],
      },
      {
        op: 'synthese_texture', nom: 'Synthèse de texture', fonction: 'ti_synthese_texture',
        resume: 'Crée une grande texture à partir d\'un petit échantillon.',
        explication: 'Répétition : on recopie l\'échantillon (motif visible). Blocs aléatoires : coutures visibles. Image quilting (Efros-Freeman) : chaque bloc chevauche ses voisins, on choisit le bloc qui colle le mieux et on coupe selon le chemin d\'erreur minimale.',
        formule: 'coupe = argmin Σ (B₁ − B₂)² dans la zone de recouvrement',
        params: [
          { cle: 'methode', label: 'Méthode', type: 'choix', defaut: 2, options: [[0, 'Répétition'], [1, 'Blocs aléatoires'], [2, 'Image quilting']] },
          { cle: 'bloc', label: 'Taille des blocs', type: 'curseur', min: 8, max: 96, pas: 4, defaut: 32, unite: 'px' },
          { cle: 'recouvrement', label: 'Recouvrement', type: 'curseur', min: 2, max: 24, pas: 1, defaut: 6, unite: 'px' },
          { cle: 'largeur_sortie', label: 'Largeur produite', type: 'curseur', min: 64, max: 768, pas: 32, defaut: 384, unite: 'px' },
          { cle: 'hauteur_sortie', label: 'Hauteur produite', type: 'curseur', min: 64, max: 768, pas: 32, defaut: 384, unite: 'px' },
          { cle: 'graine', label: 'Graine aléatoire', type: 'curseur', min: 1, max: 50, pas: 1, defaut: 1 },
        ],
      },
    ],
  },
  {
    id: 'ch8b', numero: '8b', titre: 'Chaîne complète', couleur: '#5c9e95',
    operations: [
      {
        op: 'chaine_complete', nom: 'Chaîne de traitement complète', fonction: 'ti_chaine_complete, ti_analyse_objets',
        resume: 'Prétraitement → segmentation → post-traitement → analyse des objets.',
        explication: '1) Débruitage puis contraste. 2) Seuillage. 3) Ouverture, fermeture, remplissage des trous, suppression des petits objets. 4) Étiquetage et mesures (aire, périmètre, centre, compacité). Choisissez l\'étape à afficher ; les boîtes englobantes apparaissent à droite.',
        formule: 'acquisition → prétraitement → segmentation → post-traitement → analyse',
        params: [
          { cle: 'etape', label: 'Étape affichée', type: 'choix', defaut: 4,
            options: [[0, '1. Prétraitée'], [1, '2. Segmentée'], [2, '3. Nettoyée'], [4, '4. Objets étiquetés']] },
          { cle: 'debruitage', label: 'Débruitage', type: 'choix', defaut: 1, options: [[0, 'Aucun'], [1, 'Médian 3×3'], [2, 'Gaussien σ = 1']] },
          { cle: 'contraste', label: 'Contraste', type: 'choix', defaut: 1, options: [[0, 'Aucun'], [1, 'Étirement linéaire'], [2, 'Égalisation']] },
          { cle: 'segmentation', label: 'Segmentation', type: 'choix', defaut: 0, options: [[0, 'Otsu'], [1, 'Seuil fixe'], [2, 'Otsu local']] },
          { cle: 'seuil', label: 'Seuil fixe', type: 'curseur', min: 1, max: 255, pas: 1, defaut: 128 },
          P.inverser,
          { cle: 'ouverture', label: 'Ouvertures', type: 'curseur', min: 0, max: 5, pas: 1, defaut: 1 },
          { cle: 'fermeture', label: 'Fermetures', type: 'curseur', min: 0, max: 5, pas: 1, defaut: 1 },
          { cle: 'remplir', label: 'Remplir les trous', type: 'interrupteur', defaut: 1 },
          { cle: 'aire_min', label: 'Aire minimale d\'un objet', type: 'curseur', min: 1, max: 2000, pas: 1, defaut: 30, unite: 'px' },
          P.connexite,
        ],
      },
      {
        op: 'remplir_trous', nom: 'Remplir les trous', fonction: 'ti_remplir_trous',
        resume: 'Post-traitement : bouche les zones de fond entourées par un objet.',
        explication: 'On propage le fond depuis le bord de l\'image ; tout fond non atteint est un trou et devient objet.',
        formule: 'trous = fond non connecté au bord',
        params: [P.seuilBin, P.inverser],
      },
      {
        op: 'petits_objets', nom: 'Supprimer les petits objets', fonction: 'ti_supprimer_petits_objets',
        resume: 'Post-traitement : élimine les composantes dont l\'aire est trop faible.',
        explication: 'Étiquetage puis comptage des pixels de chaque composante. Plus sélectif qu\'une ouverture, car la forme des objets gardés est intacte.',
        formule: 'garder Cₖ si |Cₖ| ≥ aire min',
        params: [
          { cle: 'aire_min', label: 'Aire minimale', type: 'curseur', min: 1, max: 2000, pas: 1, defaut: 50, unite: 'px' },
          P.connexite, P.seuilBin, P.inverser,
        ],
      },
    ],
  },
]

export const TOUTES_OPERATIONS = CHAPITRES.flatMap((c) =>
  c.operations.map((o) => ({ ...o, chapitre: c }))
)

export function parametresParDefaut(operation) {
  const p = {}
  for (const d of operation.params) p[d.cle] = d.defaut
  return p
}

// Noyaux predefinis pour la convolution libre (3x3).
export const NOYAUX = {
  'Identité': [0, 0, 0, 0, 1, 0, 0, 0, 0],
  'Moyenne': [1, 1, 1, 1, 1, 1, 1, 1, 1],
  'Gauss 3×3': [1, 2, 1, 2, 4, 2, 1, 2, 1],
  'Sobel x': [-1, 0, 1, -2, 0, 2, -1, 0, 1],
  'Laplacien': [0, 1, 0, 1, -4, 1, 0, 1, 0],
  'Netteté': [0, -1, 0, -1, 5, -1, 0, -1, 0],
  'Relief': [-2, -1, 0, -1, 1, 1, 0, 1, 2],
}
