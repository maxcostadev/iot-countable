import { defineConfig } from 'vitest/config'

export default defineConfig({
  esbuild: { jsx: 'automatic', jsxImportSource: 'preact' },
  test: {
    environment: 'jsdom',
    include: ['src/**/*.test.{js,jsx}', 'mock/**/*.test.js', '*.test.js'],
  },
})
