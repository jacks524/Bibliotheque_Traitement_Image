// Utilitaires image cote navigateur : chargement, conversion en niveaux
// de gris, affichage avec palette, images d'exemple.

/** Charge un fichier image et renvoie un HTMLImageElement decode. */
export function chargerFichier(fichier) {
  return new Promise((resoudre, rejeter) => {
    const url = URL.createObjectURL(fichier)
    const img = new Image()
    img.onload = () => resoudre(img)
    img.onerror = () => rejeter(new Error('Format d\'image non reconnu'))
    img.src = url
  })
}

function dimensionsSource(source) {
  return {
    w: source.naturalWidth || source.width,
    h: source.naturalHeight || source.height,
  }
}

/** Convertit une source (image, canvas) en niveaux de gris de taille (w, h). */
export function grisDeTaille(source, w, h) {
  const c = document.createElement('canvas')
  c.width = w
  c.height = h
  const ctx = c.getContext('2d', { willReadFrequently: true })
  ctx.imageSmoothingQuality = 'high'
  ctx.drawImage(source, 0, 0, w, h)
  const d = ctx.getImageData(0, 0, w, h).data
  const pixels = new Uint8Array(w * h)
  for (let i = 0; i < w * h; i++) {
    pixels[i] = Math.round(0.299 * d[4 * i] + 0.587 * d[4 * i + 1] + 0.114 * d[4 * i + 2])
  }
  return { largeur: w, hauteur: h, pixels }
}

/** Convertit en gris en limitant le plus grand cote a tailleMax. */
export function versGris(source, tailleMax) {
  const { w, h } = dimensionsSource(source)
  const e = Math.min(1, tailleMax / Math.max(w, h))
  return grisDeTaille(source, Math.max(1, Math.round(w * e)), Math.max(1, Math.round(h * e)))
}

/** Image retournee horizontalement (image B par defaut). */
export function miroir(img) {
  const { largeur: w, hauteur: h } = img
  const p = new Uint8Array(w * h)
  for (let y = 0; y < h; y++)
    for (let x = 0; x < w; x++) p[y * w + x] = img.pixels[y * w + (w - 1 - x)]
  return { largeur: w, hauteur: h, pixels: p }
}

export function base64VersOctets(b64) {
  const s = atob(b64)
  const o = new Uint8Array(s.length)
  for (let i = 0; i < s.length; i++) o[i] = s.charCodeAt(i)
  return o
}

// ---------- Palettes d'affichage ----------

function hsl(h, s, l) {
  s /= 100
  l /= 100
  const k = (n) => (n + h / 30) % 12
  const a = s * Math.min(l, 1 - l)
  const f = (n) => l - a * Math.max(-1, Math.min(k(n) - 3, Math.min(9 - k(n), 1)))
  return [Math.round(255 * f(0)), Math.round(255 * f(8)), Math.round(255 * f(4))]
}

const PALETTES = {}
function palette(nom) {
  if (PALETTES[nom]) return PALETTES[nom]
  const lut = new Uint8ClampedArray(256 * 3)
  for (let v = 0; v < 256; v++) {
    let c
    if (nom === 'etiquettes') c = v === 0 ? [12, 14, 18] : hsl((v * 137.508) % 360, 72, 60)
    else if (nom === 'direction') c = v === 0 ? [0, 0, 0] : hsl(((v - 1) / 254) * 360, 80, 56)
    else c = [v, v, v]
    lut.set(c, v * 3)
  }
  PALETTES[nom] = lut
  return lut
}

/** Dessine une image en niveaux de gris dans un canvas. */
export function dessiner(canvas, img, nomPalette = 'gris') {
  if (!canvas || !img) return
  const { largeur: w, hauteur: h, pixels } = img
  canvas.width = w
  canvas.height = h
  const ctx = canvas.getContext('2d')
  const data = ctx.createImageData(w, h)
  const lut = palette(nomPalette)
  for (let i = 0; i < w * h; i++) {
    const v = pixels[i] * 3
    data.data[4 * i] = lut[v]
    data.data[4 * i + 1] = lut[v + 1]
    data.data[4 * i + 2] = lut[v + 2]
    data.data[4 * i + 3] = 255
  }
  ctx.putImageData(data, 0, 0)
}

export function telechargerPNG(img, nomPalette, nomFichier) {
  const c = document.createElement('canvas')
  dessiner(c, img, nomPalette)
  const a = document.createElement('a')
  a.href = c.toDataURL('image/png')
  a.download = nomFichier
  a.click()
}

// ---------- Images d'exemple generees ----------

function canvasExemple(dessin, w = 512, h = 512) {
  const c = document.createElement('canvas')
  c.width = w
  c.height = h
  dessin(c.getContext('2d'), w, h)
  return c
}

export const EXEMPLES = [
  {
    nom: 'Formes',
    conseil: 'binaire, Hough, Freeman, étiquetage',
    creer: () => canvasExemple((g, w, h) => {
      g.fillStyle = '#1c1c1c'; g.fillRect(0, 0, w, h)
      g.fillStyle = '#e8e8e8'
      g.fillRect(60, 70, 150, 110)
      g.beginPath(); g.arc(360, 140, 75, 0, 2 * Math.PI); g.fill()
      g.beginPath(); g.moveTo(90, 450); g.lineTo(210, 260); g.lineTo(300, 440); g.closePath(); g.fill()
      g.fillStyle = '#9a9a9a'
      g.fillRect(330, 300, 130, 150)
      g.fillStyle = '#1c1c1c'
      g.beginPath(); g.arc(395, 375, 30, 0, 2 * Math.PI); g.fill()
      g.fillStyle = '#e8e8e8'
      for (let i = 0; i < 14; i++) g.fillRect(240 + (i * 37) % 70, 220 + (i * 53) % 40, 5, 5)
      g.strokeStyle = '#d0d0d0'; g.lineWidth = 3
      g.beginPath(); g.moveTo(20, 230); g.lineTo(492, 200); g.stroke()
    }),
  },
  {
    nom: 'Dégradés',
    conseil: 'histogramme, gamma, égalisation',
    creer: () => canvasExemple((g, w, h) => {
      const d = g.createLinearGradient(0, 0, w, h)
      d.addColorStop(0, '#202020'); d.addColorStop(1, '#707070')
      g.fillStyle = d; g.fillRect(0, 0, w, h)
      const r = g.createRadialGradient(330, 200, 10, 330, 200, 160)
      r.addColorStop(0, '#9a9a9a'); r.addColorStop(1, 'rgba(90,90,90,0)')
      g.fillStyle = r; g.fillRect(0, 0, w, h)
      g.fillStyle = '#555'; g.font = 'bold 64px system-ui, sans-serif'
      g.fillText('Contraste', 70, 420)
      g.fillStyle = '#3a3a3a'
      g.beginPath(); g.arc(130, 150, 70, 0, 2 * Math.PI); g.fill()
    }),
  },
  {
    nom: 'Mire',
    conseil: 'Fourier, filtres, contours',
    creer: () => canvasExemple((g, w, h) => {
      g.fillStyle = '#808080'; g.fillRect(0, 0, w, h)
      for (let y = 0; y < 256; y += 32)
        for (let x = 0; x < 256; x += 32) {
          g.fillStyle = ((x + y) / 32) % 2 ? '#202020' : '#e0e0e0'
          g.fillRect(x, y, 32, 32)
        }
      for (let x = 256; x < 512; x += 8) { g.fillStyle = (x / 8) % 2 ? '#303030' : '#d0d0d0'; g.fillRect(x, 0, 8, 256) }
      for (let r = 120; r > 0; r -= 12) {
        g.fillStyle = (r / 12) % 2 ? '#e0e0e0' : '#303030'
        g.beginPath(); g.arc(128, 384, r, 0, 2 * Math.PI); g.fill()
      }
      const d = g.createLinearGradient(256, 0, 512, 0)
      d.addColorStop(0, '#000'); d.addColorStop(1, '#fff')
      g.fillStyle = d; g.fillRect(256, 256, 256, 256)
    }),
  },
  {
    nom: 'Texte',
    conseil: 'morphologie, squelette, seuillage',
    creer: () => canvasExemple((g, w, h) => {
      const d = g.createLinearGradient(0, 0, w, 0)
      d.addColorStop(0, '#f0f0f0'); d.addColorStop(1, '#a0a0a0')
      g.fillStyle = d; g.fillRect(0, 0, w, h)
      g.fillStyle = '#202020'
      g.font = 'bold 92px Georgia, serif'
      g.fillText('Image', 120, 180)
      g.font = 'bold 70px system-ui, sans-serif'
      g.fillText('binaire', 135, 300)
      g.font = '28px system-ui, sans-serif'
      g.fillText('érosion · dilatation', 120, 400)
      for (let i = 0; i < 300; i++) g.fillRect((i * 97) % w, (i * 61) % h, 2, 2)
    }),
  },
]
