import { useCallback, useEffect, useMemo, useRef, useState } from 'react'
import { CHAPITRES, TOUTES_OPERATIONS, parametresParDefaut } from './catalogue.js'
import { chargerFichier, versGris, grisDeTaille, miroir, telechargerPNG, EXEMPLES } from './image.js'
import { traiter, verifierServeur } from './api.js'
import CanvasImage from './components/CanvasImage.jsx'
import Histogramme from './components/Histogramme.jsx'
import Parametres from './components/Parametres.jsx'
import Infos from './components/Infos.jsx'

const COULEUR_ENTREE = '#338ced'
const COULEUR_SORTIE = '#e76624'
const HAUTEUR_IMAGE = '46vh'

function moyenneHisto(h) {
  let n = 0, s = 0
  h.forEach((v, i) => { n += v; s += v * i })
  return n ? s / n : 0
}

export default function App() {
  const [source, setSource] = useState(null)
  const [nomSource, setNomSource] = useState('')
  const [tailleMax, setTailleMax] = useState(512)
  const [original, setOriginal] = useState(null)
  const [entree, setEntree] = useState(null)
  const [chaine, setChaine] = useState(0)
  const [sourceB, setSourceB] = useState(null)

  const [opId, setOpId] = useState('original')
  const [paramsParOp, setParamsParOp] = useState({})
  const [germes, setGermes] = useState([])
  const [auto, setAuto] = useState(true)

  const [resultat, setResultat] = useState(null)
  const [erreur, setErreur] = useState('')
  const [enCours, setEnCours] = useState(false)
  const [serveur, setServeur] = useState(null)
  const [mode, setMode] = useState('cote')
  const [curseur, setCurseur] = useState(50)
  const [recherche, setRecherche] = useState('')
  const [survolDepot, setSurvolDepot] = useState(false)

  const fichierRef = useRef(null)
  const fichierBRef = useRef(null)
  const requete = useRef(0)

  const operation = TOUTES_OPERATIONS.find((o) => o.op === opId)
  // memorise : un nouvel objet a chaque rendu relancerait le calcul en boucle
  const params = useMemo(
    () => paramsParOp[opId] ?? parametresParDefaut(operation),
    [paramsParOp, opId, operation]
  )

  // --- etat du serveur C ---
  useEffect(() => {
    let vivant = true
    const ping = async () => { const ok = await verifierServeur(); if (vivant) setServeur(ok) }
    ping()
    const t = setInterval(ping, 5000)
    return () => { vivant = false; clearInterval(t) }
  }, [])

  // --- conversion de la source en niveaux de gris ---
  useEffect(() => {
    if (!source) return
    const g = versGris(source, tailleMax)
    setOriginal(g)
    setEntree(g)
    setChaine(0)
    setGermes([])
    setResultat(null)
  }, [source, tailleMax])

  const imageB = useMemo(() => {
    if (!entree || !operation.imageB) return null
    return sourceB ? grisDeTaille(sourceB, entree.largeur, entree.hauteur) : miroir(entree)
  }, [entree, sourceB, operation.imageB])

  // --- appel du serveur C ---
  const executer = useCallback(async () => {
    if (!entree) return
    const id = ++requete.current
    setEnCours(true)
    const p = { ...params }
    if (operation.clic === 'germes') p.germes = germes.map((g) => `${g.y},${g.x}`).join(';')
    try {
      const r = await traiter(operation.op, p, entree, imageB)
      if (id !== requete.current) return
      setResultat({ ...r, opNom: operation.nom })
      setErreur('')
    } catch (e) {
      if (id !== requete.current) return
      setErreur(e.message)
    } finally {
      if (id === requete.current) setEnCours(false)
    }
  }, [entree, imageB, operation, params, germes])

  useEffect(() => {
    if (!auto || !entree) return
    const t = setTimeout(executer, 220)
    return () => clearTimeout(t)
  }, [executer, auto, entree])

  // --- actions ---
  const ouvrirFichier = async (f, estB = false) => {
    if (!f) return
    try {
      const img = await chargerFichier(f)
      if (estB) setSourceB(img)
      else { setSource(img); setNomSource(f.name) }
    } catch (e) {
      setErreur(e.message)
    }
  }

  const choisirExemple = (ex) => { setSource(ex.creer()); setNomSource(`Exemple · ${ex.nom}`) }

  const choisirOp = (o) => { setOpId(o.op); setErreur('') }

  const majParams = (p) => setParamsParOp((a) => ({ ...a, [opId]: p }))

  const resultatCommeEntree = () => {
    if (!resultat) return
    setEntree(resultat.image)
    setChaine((c) => c + 1)
    setGermes([])
  }

  const reinitialiser = () => { setEntree(original); setChaine(0); setGermes([]) }

  const clicSpectre = ({ x, y }) => {
    if (operation.clic !== 'notch' || !resultat?.secondaire) return
    const { largeur: Q, hauteur: P } = resultat.secondaire.image
    majParams({ ...params, u0: y - P / 2, v0: x - Q / 2 })
  }

  const marqueursNotch = useMemo(() => {
    if (operation.clic !== 'notch' || !resultat?.secondaire) return []
    const { largeur: Q, hauteur: P } = resultat.secondaire.image
    const u0 = Number(params.u0), v0 = Number(params.v0)
    return [
      { x: Q / 2 + v0, y: P / 2 + u0, label: '×' },
      { x: Q / 2 - v0, y: P / 2 - u0, label: '×' },
    ]
  }, [operation, resultat, params])

  const deposer = (e) => {
    e.preventDefault()
    setSurvolDepot(false)
    const f = e.dataTransfer.files?.[0]
    if (f) ouvrirFichier(f)
  }

  const q = recherche.trim().toLowerCase()
  const chapitresFiltres = CHAPITRES.map((c) => ({
    ...c,
    operations: c.operations.filter((o) =>
      !q || `${o.nom} ${o.fonction} ${o.resume}`.toLowerCase().includes(q)),
  })).filter((c) => c.operations.length)

  const memeTaille = resultat && entree &&
    resultat.image.largeur === entree.largeur && resultat.image.hauteur === entree.hauteur
  const chap = operation.chapitre

  return (
    <div className={`app ${survolDepot ? 'depot' : ''}`}
      onDragOver={(e) => { e.preventDefault(); setSurvolDepot(true) }}
      onDragLeave={(e) => { if (e.currentTarget === e.target) setSurvolDepot(false) }}
      onDrop={deposer}>

      {/* ------------------------------ En-tete ------------------------------ */}
      <header className="entete">
        <div className="marque">
          <div className="logo"><span /><span /><span /><span /></div>
          <div>
            <h1>Atelier de traitement d'images</h1>
            <p>Front React · back-end C <code>traitement_image.h</code></p>
          </div>
        </div>
        <div className="entete-actions">
          <span className={`statut ${serveur ? 'ok' : serveur === false ? 'ko' : ''}`}
            title={serveur ? 'Le serveur C répond' : 'Lancez serveur_ti (voir README)'}>
            <span className="point" />
            {serveur ? 'Serveur C connecté' : serveur === false ? 'Serveur C hors ligne' : 'Connexion…'}
          </span>
          <label className="select-taille" title="Plus grand côté de l'image de travail">
            Taille
            <select value={tailleMax} onChange={(e) => setTailleMax(Number(e.target.value))}>
              {[128, 256, 512, 768, 1024].map((t) => <option key={t} value={t}>{t} px</option>)}
            </select>
          </label>
          <button className="bouton primaire" onClick={() => fichierRef.current.click()}>
            <IconeImage /> Charger une image
          </button>
          <input ref={fichierRef} type="file" accept="image/*" hidden
            onChange={(e) => { ouvrirFichier(e.target.files[0]); e.target.value = '' }} />
        </div>
      </header>

      <div className="corps">
        {/* ------------------------------ Navigation ------------------------------ */}
        <aside className="nav">
          <div className="recherche">
            <input placeholder="Rechercher une opération…" value={recherche} onChange={(e) => setRecherche(e.target.value)} />
          </div>
          <nav>
            {chapitresFiltres.map((c) => (
              <div key={c.id} className="chapitre" style={{ '--accent': c.couleur }}>
                <div className="chapitre-titre">
                  <span className="num">{c.numero}</span>
                  {c.titre}
                </div>
                {c.operations.map((o) => (
                  <button key={o.op} className={`op ${o.op === opId ? 'actif' : ''}`} onClick={() => choisirOp(o)}>
                    {o.nom}
                    {o.imageB && <span className="tag">A+B</span>}
                    {o.clic && <span className="tag">clic</span>}
                  </button>
                ))}
              </div>
            ))}
          </nav>
        </aside>

        {/* ------------------------------ Contenu ------------------------------ */}
        <main className="contenu">
          {!entree ? (
            <Accueil onCharger={() => fichierRef.current.click()} onExemple={choisirExemple} />
          ) : (
            <>
              <section className="carte op-carte" style={{ '--accent': chap.couleur }}>
                <div className="op-entete">
                  <span className="badge">{typeof chap.numero === 'number' ? `Chapitre ${chap.numero}` : 'Outil'} · {chap.titre}</span>
                  <code className="fonction">{operation.fonction}</code>
                </div>
                <h2>{operation.nom}</h2>
                <p className="resume">{operation.resume}</p>
                <div className="op-details">
                  <div className="formule">{operation.formule}</div>
                  <p className="explication">{operation.explication}</p>
                </div>
              </section>

              <section className="carte">
                <div className="carte-entete">
                  <h3>Paramètres</h3>
                  <div className="carte-actions">
                    <label className="param-inter compact">
                      <span>Calcul automatique</span>
                      <button className={`interrupteur ${auto ? 'on' : ''}`} onClick={() => setAuto(!auto)}><span /></button>
                    </label>
                    <button className="bouton primaire" onClick={executer} disabled={enCours}>
                      {enCours ? 'Calcul…' : 'Appliquer'}
                    </button>
                  </div>
                </div>
                <Parametres definitions={operation.params} valeurs={params} onChange={majParams} />

                {operation.clic === 'germes' && (
                  <div className="aide-clic">
                    <span>🎯 Cliquez sur l'image d'entrée pour ajouter des germes.</span>
                    <span className="discret">{germes.length ? `${germes.length} germe(s)` : 'Aucun germe : centre de l\'image utilisé'}</span>
                    {germes.length > 0 && <button className="mini" onClick={() => setGermes([])}>Effacer les germes</button>}
                  </div>
                )}
                {operation.clic === 'reference' && (
                  <div className="aide-clic">
                    <span>🎯 Cliquez sur l'image d'entrée pour choisir la texture de référence.</span>
                    <span className="discret">{params.refy >= 0 ? `Référence : (x ${params.refx}, y ${params.refy})` : 'Par défaut : centre de l\'image'}</span>
                  </div>
                )}
                {operation.clic === 'notch' && (
                  <div className="aide-clic">🎯 Cliquez sur un pic lumineux du spectre filtré pour placer le filtre.</div>
                )}
                {operation.imageB && (
                  <div className="aide-clic">
                    <span>Image B : <strong>{sourceB ? 'image chargée' : 'image A retournée (par défaut)'}</strong></span>
                    <button className="mini" onClick={() => fichierBRef.current.click()}>Charger une image B</button>
                    {sourceB && <button className="mini" onClick={() => setSourceB(null)}>Utiliser A retournée</button>}
                    <input ref={fichierBRef} type="file" accept="image/*" hidden
                      onChange={(e) => { ouvrirFichier(e.target.files[0], true); e.target.value = '' }} />
                  </div>
                )}
              </section>

              {erreur && (
                <div className="alerte">
                  <strong>Erreur :</strong> {erreur}
                </div>
              )}

              <section className="carte visionneuse">
                <div className="carte-entete">
                  <div className="fil">
                    <span className="discret">{nomSource}</span>
                    {chaine > 0 && <span className="tag">{chaine} traitement(s) enchaîné(s)</span>}
                  </div>
                  <div className="carte-actions">
                    <div className="segments petit">
                      <button className={mode === 'cote' ? 'actif' : ''} onClick={() => setMode('cote')}>Côte à côte</button>
                      <button className={mode === 'curseur' ? 'actif' : ''} disabled={!memeTaille} onClick={() => setMode('curseur')}>Comparer</button>
                    </div>
                    <button className="mini" disabled={!resultat} onClick={resultatCommeEntree} title="Enchaîner un autre traitement sur ce résultat">
                      Résultat → entrée
                    </button>
                    <button className="mini" disabled={chaine === 0} onClick={reinitialiser}>Revenir à l'original</button>
                    <button className="mini" disabled={!resultat}
                      onClick={() => telechargerPNG(resultat.image, resultat.palette, `${operation.op}.png`)}>
                      Télécharger
                    </button>
                  </div>
                </div>

                {mode === 'curseur' && memeTaille ? (
                  <div className="comparateur-zone">
                    <div className="comparateur">
                      <CanvasImage image={entree} hauteurMax="62vh" sansInfo />
                      <div className="comparateur-haut" style={{ clipPath: `inset(0 0 0 ${curseur}%)` }}>
                        <CanvasImage image={resultat.image} palette={resultat.palette} hauteurMax="62vh" sansInfo />
                      </div>
                      <div className="comparateur-ligne" style={{ left: `${curseur}%` }} />
                      <input type="range" min="0" max="100" value={curseur} onChange={(e) => setCurseur(Number(e.target.value))} />
                    </div>
                    <div className="legende-comparateur"><span>◀ Entrée</span><span>Résultat ▶</span></div>
                  </div>
                ) : (
                  <div className={`panneaux ${resultat?.secondaire ? 'trois' : ''}`}>
                    <div className="panneau">
                      <div className="panneau-titre"><span className="puce" style={{ background: COULEUR_ENTREE }} />Entrée</div>
                      <CanvasImage image={entree} hauteurMax={HAUTEUR_IMAGE}
                        onPixelClick={operation.clic === 'germes' ? (p) => setGermes((g) => [...g, p])
                          : operation.clic === 'reference' ? (p) => majParams({ ...params, refy: p.y, refx: p.x })
                          : undefined}
                        marqueurs={operation.clic === 'germes' ? germes
                          : operation.clic === 'reference' && params.refy >= 0 ? [{ x: Number(params.refx), y: Number(params.refy), label: '★' }]
                          : []} />
                    </div>
                    <div className="panneau">
                      <div className="panneau-titre">
                        <span className="puce" style={{ background: COULEUR_SORTIE }} />Résultat
                        {resultat && <span className="discret duree">{resultat.duree_ms.toFixed(1)} ms en C</span>}
                      </div>
                      {resultat ? (
                        <div className={`resultat ${enCours ? 'charge' : ''}`}>
                          <CanvasImage image={resultat.image} palette={resultat.palette} hauteurMax={HAUTEUR_IMAGE} />
                          {resultat.palette !== 'gris' && (
                            <p className="discret note-palette">
                              {resultat.palette === 'etiquettes' ? 'Fausses couleurs : une couleur par région.' : 'Teinte = direction θ du gradient.'}
                            </p>
                          )}
                        </div>
                      ) : (
                        <div className="vide">{enCours ? <span className="spinner" /> : 'Le résultat apparaîtra ici'}</div>
                      )}
                    </div>
                    {resultat?.secondaire && (
                      <div className="panneau">
                        <div className="panneau-titre"><span className="puce" style={{ background: chap.couleur }} />{resultat.secondaire.titre}</div>
                        <CanvasImage image={resultat.secondaire.image} hauteurMax={HAUTEUR_IMAGE}
                          onPixelClick={operation.clic === 'notch' ? clicSpectre : undefined}
                          marqueurs={marqueursNotch} />
                      </div>
                    )}
                  </div>
                )}
              </section>

              {resultat && (
                <section className="grille-bas">
                  <div className="carte">
                    <div className="carte-entete"><h3>Histogrammes</h3></div>
                    <Histogramme titre="Entrée" donnees={resultat.histo_entree} couleur={COULEUR_ENTREE}
                      moyenne={moyenneHisto(resultat.histo_entree)} />
                    <Histogramme titre={`Sortie · ${resultat.opNom}`} donnees={resultat.histo_sortie} couleur={COULEUR_SORTIE}
                      moyenne={moyenneHisto(resultat.histo_sortie)} />
                  </div>
                  <div className="carte">
                    <Infos resultat={resultat} />
                  </div>
                </section>
              )}
            </>
          )}
        </main>
      </div>

      {survolDepot && <div className="voile-depot">Déposez votre image ici</div>}
    </div>
  )
}

function Accueil({ onCharger, onExemple }) {
  const nbOps = TOUTES_OPERATIONS.length
  return (
    <div className="accueil">
      <div className="accueil-hero">
        <h2>Testez chaque fonction de votre bibliothèque C sur vos propres images</h2>
        <p>
          {nbOps} opérations réparties sur les 7 chapitres du cours. L'image est convertie en niveaux de gris
          dans le navigateur, puis traitée par <code>traitement_image.h</code> sur le serveur C.
        </p>
        <button className="zone-depot" onClick={onCharger}>
          <IconeImage grande />
          <strong>Glissez une image ici</strong>
          <span>ou cliquez pour choisir un fichier (PNG, JPG, BMP…)</span>
        </button>
      </div>
      <h3 className="accueil-sous">… ou partez d'une image d'exemple</h3>
      <div className="exemples">
        {EXEMPLES.map((ex) => <Exemple key={ex.nom} ex={ex} onClick={() => onExemple(ex)} />)}
      </div>
      <div className="etapes">
        <div><span>1</span>Chargez une image</div>
        <div><span>2</span>Choisissez une opération à gauche</div>
        <div><span>3</span>Réglez les paramètres et comparez</div>
        <div><span>4</span>Enchaînez avec « Résultat → entrée »</div>
      </div>
    </div>
  )
}

function Exemple({ ex, onClick }) {
  const ref = useRef(null)
  useEffect(() => {
    const c = ex.creer()
    const g = ref.current.getContext('2d')
    const tmp = versGris(c, 160)
    const d = g.createImageData(tmp.largeur, tmp.hauteur)
    ref.current.width = tmp.largeur
    ref.current.height = tmp.hauteur
    tmp.pixels.forEach((v, i) => d.data.set([v, v, v, 255], 4 * i))
    g.putImageData(d, 0, 0)
  }, [ex])
  return (
    <button className="exemple" onClick={onClick}>
      <canvas ref={ref} />
      <strong>{ex.nom}</strong>
      <span>{ex.conseil}</span>
    </button>
  )
}

function IconeImage({ grande }) {
  const t = grande ? 44 : 16
  return (
    <svg width={t} height={t} viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="1.8" strokeLinecap="round" strokeLinejoin="round">
      <rect x="3" y="3" width="18" height="18" rx="3" />
      <circle cx="8.5" cy="8.5" r="1.8" />
      <path d="M21 15l-5-5L5 21" />
    </svg>
  )
}
