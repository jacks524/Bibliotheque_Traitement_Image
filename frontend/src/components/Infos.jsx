const nf = new Intl.NumberFormat('fr-FR', { maximumFractionDigits: 3 })
const FLECHES = ['→', '↗', '↑', '↖', '←', '↙', '↓', '↘']

const LIBELLES = {
  luminance: 'Luminance',
  contraste: 'Contraste (écart-type)',
  contraste_minmax: 'Contraste (max−min)/(max+min)',
}

function joli(cle) {
  const t = cle.replace(/_/g, ' ')
  return t.charAt(0).toUpperCase() + t.slice(1)
}

function Stats({ entree, sortie }) {
  return (
    <table className="stats">
      <thead>
        <tr><th /><th>Entrée</th><th>Sortie</th><th>Δ</th></tr>
      </thead>
      <tbody>
        {Object.keys(LIBELLES).map((k) => {
          const d = sortie[k] - entree[k]
          return (
            <tr key={k}>
              <td>{LIBELLES[k]}</td>
              <td>{nf.format(entree[k])}</td>
              <td>{nf.format(sortie[k])}</td>
              <td className={d > 0 ? 'plus' : d < 0 ? 'moins' : ''}>
                {d > 0 ? '▲ +' : d < 0 ? '▼ ' : ''}{nf.format(d)}
              </td>
            </tr>
          )
        })}
      </tbody>
    </table>
  )
}

function Valeur({ cle, v }) {
  if (cle === 'droites' && Array.isArray(v))
    return (
      <table className="stats compact">
        <thead><tr><th>#</th><th>ρ</th><th>θ</th><th>votes</th></tr></thead>
        <tbody>
          {v.map((d, i) => (
            <tr key={i}><td>{i + 1}</td><td>{d.rho}</td><td>{d.theta}°</td><td>{d.votes}</td></tr>
          ))}
        </tbody>
      </table>
    )
  if (cle === 'directions' && Array.isArray(v)) {
    const m = Math.max(1, ...v)
    return (
      <div className="directions">
        {v.map((n, i) => (
          <div key={i} className="direction" title={`Direction ${i} : ${n} pas`}>
            <span className="dir-code">{i} {FLECHES[i]}</span>
            <span className="dir-barre"><span style={{ width: `${(100 * n) / m}%` }} /></span>
            <span className="dir-n">{n}</span>
          </div>
        ))}
      </div>
    )
  }
  if (cle === 'code') return <code className="freeman">{v || '(aucun contour)'}</code>
  if (Array.isArray(v) && Array.isArray(v[0])) {
    // matrice (co-occurrence) : intensite de la case proportionnelle a la valeur
    const m = Math.max(1, ...v.flat())
    return (
      <div className="matrice-defile">
        <table className="matrice">
          <thead><tr><th>i \ j</th>{v[0].map((_, j) => <th key={j}>{j}</th>)}</tr></thead>
          <tbody>
            {v.map((ligne, i) => (
              <tr key={i}>
                <th>{i}</th>
                {ligne.map((n, j) => (
                  <td key={j} title={`P(${i}, ${j}) = ${n}`}
                    style={{ background: n ? `rgba(213, 81, 129, ${0.12 + (0.75 * n) / m})` : undefined }}>
                    {n}
                  </td>
                ))}
              </tr>
            ))}
          </tbody>
        </table>
      </div>
    )
  }
  if (Array.isArray(v) && v.length && typeof v[0] === 'object') {
    const cols = Object.keys(v[0])
    return (
      <div className="matrice-defile">
        <table className="stats compact">
          <thead><tr>{cols.map((c) => <th key={c}>{joli(c)}</th>)}</tr></thead>
          <tbody>
            {v.map((o, i) => (
              <tr key={i}>
                {cols.map((c) => <td key={c}>{typeof o[c] === 'number' ? nf.format(o[c]) : o[c]}</td>)}
              </tr>
            ))}
          </tbody>
        </table>
      </div>
    )
  }
  if (Array.isArray(v) && v.length === 0) return <span className="discret">aucun</span>
  if (Array.isArray(v)) return <span className="liste">{v.map((x) => nf.format(x)).join(' · ')}</span>
  if (typeof v === 'number') return <strong>{nf.format(v)}</strong>
  return <strong>{String(v)}</strong>
}

export default function Infos({ resultat }) {
  const infos = Object.entries(resultat.infos || {})
  return (
    <div className="infos">
      <h3>Mesures</h3>
      <Stats entree={resultat.stats_entree} sortie={resultat.stats_sortie} />
      {infos.length > 0 && (
        <>
          <h3>Résultats de l'algorithme</h3>
          <dl className="kv">
            {infos.map(([k, v]) => (
              <div key={k} className={['code', 'droites', 'directions'].includes(k) || (Array.isArray(v) && v.length && typeof v[0] === 'object') ? 'large' : ''}>
                <dt>{joli(k)}</dt>
                <dd><Valeur cle={k} v={v} /></dd>
              </div>
            ))}
          </dl>
        </>
      )}
    </div>
  )
}
