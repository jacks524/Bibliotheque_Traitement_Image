// Communication avec le serveur C (serveur/serveur_ti.c).
import { base64VersOctets } from './image.js'

export async function verifierServeur() {
  try {
    const r = await fetch('/api/sante', { cache: 'no-store' })
    return r.ok
  } catch {
    return false
  }
}

/**
 * Envoie l'image A (et eventuellement B) au serveur C et renvoie le resultat.
 * Le corps HTTP contient les octets bruts : largeur x hauteur niveaux de gris.
 */
export async function traiter(op, params, imageA, imageB) {
  const qs = new URLSearchParams({ op, largeur: imageA.largeur, hauteur: imageA.hauteur })
  for (const [k, v] of Object.entries(params)) qs.set(k, String(v))

  let corps = imageA.pixels
  if (imageB) {
    qs.set('image_b', '1')
    corps = new Uint8Array(imageA.pixels.length * 2)
    corps.set(imageA.pixels, 0)
    corps.set(imageB.pixels, imageA.pixels.length)
  }

  let reponse
  try {
    reponse = await fetch(`/api/traiter?${qs}`, {
      method: 'POST',
      headers: { 'Content-Type': 'application/octet-stream' },
      body: corps,
    })
  } catch {
    throw new Error('Serveur C injoignable. Lancez serveur_ti dans le dossier serveur/.')
  }

  let json
  try {
    json = await reponse.json()
  } catch {
    throw new Error(`Réponse invalide du serveur (HTTP ${reponse.status}). Le serveur C est-il lancé ?`)
  }
  if (!json.ok) throw new Error(json.erreur || 'Erreur inconnue')

  return {
    ...json,
    image: { largeur: json.largeur, hauteur: json.hauteur, pixels: base64VersOctets(json.image) },
    secondaire: json.secondaire && {
      titre: json.secondaire.titre,
      image: {
        largeur: json.secondaire.largeur,
        hauteur: json.secondaire.hauteur,
        pixels: base64VersOctets(json.secondaire.image),
      },
    },
  }
}
