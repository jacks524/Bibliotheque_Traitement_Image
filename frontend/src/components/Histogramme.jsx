import { useMemo, useState } from 'react'

const L = 560, H = 190
const M = { g: 46, d: 12, h: 14, b: 26 }
const LP = L - M.g - M.d
const HP = H - M.h - M.b

const nf = new Intl.NumberFormat('fr-FR')

/**
 * Histogramme des 256 niveaux de gris (une seule serie, pas de legende :
 * le titre l'identifie). Survol : reticule + info-bulle. Echelle log en option.
 */
export default function Histogramme({ titre, donnees, couleur, moyenne }) {
  const [log, setLog] = useState(false)
  const [survol, setSurvol] = useState(null)
  const [tableau, setTableau] = useState(false)

  const total = useMemo(() => donnees.reduce((a, b) => a + b, 0), [donnees])
  const max = useMemo(() => Math.max(1, ...donnees), [donnees])
  const f = (v) => (log ? Math.log10(1 + v) / Math.log10(1 + max) : v / max)
  const lb = LP / 256

  const chemin = useMemo(() => {
    let d = `M${M.g},${M.h + HP}`
    for (let i = 0; i < 256; i++) {
      const y = M.h + HP - f(donnees[i]) * HP
      d += `L${M.g + i * lb},${y}L${M.g + (i + 1) * lb},${y}`
    }
    return d + `L${M.g + LP},${M.h + HP}Z`
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [donnees, log])

  const survoler = (e) => {
    const r = e.currentTarget.getBoundingClientRect()
    const x = ((e.clientX - r.left) / r.width) * L
    const i = Math.floor((x - M.g) / lb)
    setSurvol(i >= 0 && i < 256 ? i : null)
  }

  return (
    <figure className="histo">
      <figcaption>
        <span className="histo-titre">
          <span className="puce" style={{ background: couleur }} />
          {titre}
        </span>
        <span className="histo-actions">
          <button className={`mini ${log ? 'actif' : ''}`} onClick={() => setLog(!log)} title="Échelle logarithmique">
            log
          </button>
          <button className={`mini ${tableau ? 'actif' : ''}`} onClick={() => setTableau(!tableau)} title="Voir les valeurs">
            valeurs
          </button>
        </span>
      </figcaption>

      <div className="histo-zone">
        <svg viewBox={`0 0 ${L} ${H}`} onMouseMove={survoler} onMouseLeave={() => setSurvol(null)} role="img"
          aria-label={`${titre} : histogramme des niveaux de gris`}>
          {[0, 0.5, 1].map((t) => (
            <g key={t}>
              <line x1={M.g} x2={M.g + LP} y1={M.h + HP - t * HP} y2={M.h + HP - t * HP} className="grille" />
              <text x={M.g - 6} y={M.h + HP - t * HP + 4} className="axe" textAnchor="end">
                {t === 0 ? '0' : log ? (t === 1 ? nf.format(max) : '') : nf.format(Math.round(max * t))}
              </text>
            </g>
          ))}
          <path d={chemin} fill={couleur} opacity="0.9" />
          <line x1={M.g} x2={M.g + LP} y1={M.h + HP} y2={M.h + HP} className="base" />
          {[0, 64, 128, 192, 255].map((v) => (
            <text key={v} x={M.g + (v + 0.5) * lb} y={H - 8} className="axe" textAnchor="middle">{v}</text>
          ))}
          {moyenne != null && (
            <g>
              <line x1={M.g + (moyenne + 0.5) * lb} x2={M.g + (moyenne + 0.5) * lb} y1={M.h} y2={M.h + HP}
                className="ligne-moyenne" />
              <text x={M.g + (moyenne + 0.5) * lb + 4} y={M.h + 10} className="axe-fort">μ {moyenne.toFixed(1)}</text>
            </g>
          )}
          {survol != null && (
            <line x1={M.g + (survol + 0.5) * lb} x2={M.g + (survol + 0.5) * lb} y1={M.h} y2={M.h + HP} className="reticule" />
          )}
        </svg>
        {survol != null && (
          <div className="bulle" style={{ left: `${((M.g + (survol + 0.5) * lb) / L) * 100}%` }}>
            <div className="bulle-titre">Niveau {survol}</div>
            <div><strong>{nf.format(donnees[survol])}</strong> pixels</div>
            <div className="discret">{total ? ((100 * donnees[survol]) / total).toFixed(2) : 0} %</div>
          </div>
        )}
      </div>

      {tableau && (
        <div className="histo-tableau">
          <table>
            <thead><tr><th>Niveau</th><th>Pixels</th><th>%</th></tr></thead>
            <tbody>
              {donnees.map((v, i) => v > 0 && (
                <tr key={i}><td>{i}</td><td>{nf.format(v)}</td><td>{((100 * v) / total).toFixed(2)}</td></tr>
              ))}
            </tbody>
          </table>
        </div>
      )}
    </figure>
  )
}
