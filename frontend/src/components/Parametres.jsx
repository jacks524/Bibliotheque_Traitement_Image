import { NOYAUX } from '../catalogue.js'

function identite(K) {
  const v = new Array(K * K).fill(0)
  v[Math.floor((K * K) / 2)] = 1
  return v.join(',')
}

function EditeurNoyau({ valeur, K, onChange }) {
  const v = String(valeur).split(',').map(Number)
  const coefs = v.length === K * K ? v : identite(K).split(',').map(Number)
  const changer = (i, x) => {
    const c = [...coefs]
    c[i] = x
    onChange(c.join(','))
  }
  return (
    <div className="noyau">
      <div className="noyau-grille" style={{ gridTemplateColumns: `repeat(${K}, 1fr)` }}>
        {coefs.map((c, i) => (
          <input key={i} type="number" step="any" value={Number.isFinite(c) ? c : 0}
            className={i === Math.floor((K * K) / 2) ? 'centre' : ''}
            onChange={(e) => changer(i, e.target.value === '' ? 0 : Number(e.target.value))} />
        ))}
      </div>
      {K === 3 && (
        <div className="noyau-presets">
          {Object.entries(NOYAUX).map(([nom, c]) => (
            <button key={nom} className="mini" onClick={() => onChange(c.join(','))}>{nom}</button>
          ))}
        </div>
      )}
    </div>
  )
}

/** Panneau de controles genere a partir des definitions du catalogue. */
export default function Parametres({ definitions, valeurs, onChange }) {
  if (!definitions.length)
    return <p className="discret aucun-param">Cette opération n'a pas de paramètre : le résultat est calculé directement.</p>

  const maj = (cle, v) => {
    const suivant = { ...valeurs, [cle]: v }
    // La convolution libre : changer la taille remet un noyau identite.
    if (cle === 'taille' && 'noyau' in valeurs) suivant.noyau = identite(Number(v))
    onChange(suivant)
  }

  return (
    <div className="params">
      {definitions.map((d) => {
        const v = valeurs[d.cle] ?? d.defaut
        if (d.type === 'cache') return null   // valeur reglee par clic sur l'image
        if (d.type === 'curseur')
          return (
            <label key={d.cle} className="param">
              <span className="param-tete">
                <span>{d.label}</span>
                <span className="valeur">
                  <input type="number" value={v} min={d.min} max={d.max} step={d.pas}
                    onChange={(e) => maj(d.cle, e.target.value === '' ? d.min : Number(e.target.value))} />
                  {d.unite && <em>{d.unite}</em>}
                </span>
              </span>
              <input type="range" min={d.min} max={d.max} step={d.pas} value={v}
                style={{ '--pct': `${((v - d.min) / (d.max - d.min)) * 100}%` }}
                onChange={(e) => maj(d.cle, Number(e.target.value))} />
            </label>
          )
        if (d.type === 'choix')
          return (
            <div key={d.cle} className="param">
              <span className="param-tete"><span>{d.label}</span></span>
              <div className="segments">
                {d.options.map(([val, lib]) => (
                  <button key={val} className={Number(v) === val ? 'actif' : ''} onClick={() => maj(d.cle, val)}>{lib}</button>
                ))}
              </div>
            </div>
          )
        if (d.type === 'interrupteur')
          return (
            <label key={d.cle} className="param param-inter">
              <span>{d.label}</span>
              <button className={`interrupteur ${v ? 'on' : ''}`} role="switch" aria-checked={!!v}
                onClick={(e) => { e.preventDefault(); maj(d.cle, v ? 0 : 1) }}>
                <span />
              </button>
            </label>
          )
        if (d.type === 'noyau')
          return (
            <div key={d.cle} className="param param-large">
              <span className="param-tete"><span>{d.label}</span></span>
              <EditeurNoyau valeur={v} K={Number(valeurs.taille ?? 3)} onChange={(x) => maj(d.cle, x)} />
            </div>
          )
        return (
          <label key={d.cle} className="param">
            <span className="param-tete"><span>{d.label}</span></span>
            <input className="champ" type={d.type === 'nombre' ? 'number' : 'text'} value={v} step="any"
              onChange={(e) => maj(d.cle, d.type === 'nombre' ? Number(e.target.value) : e.target.value)} />
          </label>
        )
      })}
    </div>
  )
}
