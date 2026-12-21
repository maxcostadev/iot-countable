import { defineConfig, devices } from '@playwright/test'

const PORT = 4173

export default defineConfig({
  testDir: 'e2e',
  // a placa simulada tem um estado só: um teste por vez
  workers: 1,
  use: { baseURL: `http://127.0.0.1:${PORT}`, ...devices['Desktop Chrome'] },
  webServer: {
    // só em dist/: os testes não podem atualizar a página embutida nas placas
    command: `node build.mjs --dist-only && node mock/server.mjs --port ${PORT}`,
    url: `http://127.0.0.1:${PORT}/`,
    reuseExistingServer: false,
  },
})
