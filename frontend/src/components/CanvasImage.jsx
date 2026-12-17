import { useEffect, useRef, useState } from 'react'
import { dessiner } from '../image.js'

/**
 * Affiche une image en niveaux de gris (ou avec palette) dans un canvas.
 * - onPixelClick({x, y}) : clic converti en coordonnees pixel
 * - marqueurs : [{x, y}] dessines par-dessus (germes, notch...)
 * - affiche au survol la position et la valeur du pixel
 */
export default function CanvasImage({ image, palette = 'gris', onPixelClick, marqueurs = [], hauteurMax, sansInfo = false }) {
  const ref = useRef(null)
  const [survol, setSurvol] = useState(null)

  useEffect(() => {
    dessiner(ref.current, image, palette)
  }, [image, palette])

  const position = (e) => {
    const r = ref.current.getBoundingClientRect()
    const x = Math.min(image.largeur - 1, Math.max(0, Math.floor(((e.clientX - r.left) / r.width) * image.largeur)))
    const y = Math.min(image.hauteur - 1, Math.max(0, Math.floor(((e.clientY - r.top) / r.height) * image.hauteur)))
    return { x, y }
  }

  const petit = image && Math.max(image.largeur, image.hauteur) < 300

  return (
    <div className="canvas-cadre">
      <div className={`canvas-wrap ${onPixelClick ? 'cliquable' : ''}`}>
        <canvas
          ref={ref}
          style={{ maxHeight: hauteurMax, imageRendering: petit ? 'pixelated' : 'auto' }}
          onClick={(e) => onPixelClick && onPixelClick(position(e))}
          onMouseMove={(e) => {
            const p = position(e)
            setSurvol({ ...p, v: image.pixels[p.y * image.largeur + p.x] })
          }}
          onMouseLeave={() => setSurvol(null)}
        />
        {marqueurs.map((m, i) => (
          <span
            key={i}
            className="marqueur"
            style={{
              left: `${((m.x + 0.5) / image.largeur) * 100}%`,
              top: `${((m.y + 0.5) / image.hauteur) * 100}%`,
            }}
          >
            {m.label ?? i + 1}
          </span>
        ))}
      </div>
      {!sansInfo && <div className="pixel-info">
        {survol ? (
          <>
            <span>x {survol.x}</span>
            <span>y {survol.y}</span>
            <span className="pastille" style={{ background: `rgb(${survol.v},${survol.v},${survol.v})` }} />
            <strong>{survol.v}</strong>
          </>
        ) : (
          <span className="discret">{image.largeur} × {image.hauteur} px</span>
        )}
      </div>}
    </div>
  )
}
