import { defineConfig } from 'vite'
import react from '@vitejs/plugin-react'

// Les appels /api sont relayes vers le serveur C (serveur/serveur_ti.c).
// 127.0.0.1 et non "localhost" : Node peut resoudre localhost en IPv6 (::1)
// alors que le serveur C n'ecoute qu'en IPv4.
export default defineConfig({
  plugins: [react()],
  server: {
    port: 5173,
    proxy: {
      '/api': { target: 'http://127.0.0.1:8080', changeOrigin: true },
    },
  },
})
