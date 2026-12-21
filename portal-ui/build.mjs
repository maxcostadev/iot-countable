// Gera a página única do portal (HTML, CSS e JavaScript juntos).
// `node build.mjs` escreve dist/portal.html e copia a versão compactada para as duas placas.
// `node build.mjs --dist-only` escreve só em dist/, para os testes no navegador.
import { mkdir, writeFile } from 'node:fs/promises'
import { fileURLToPath, pathToFileURL } from 'node:url'
import { gzipSync } from 'node:zlib'
import { build } from 'esbuild'

const here = path => fileURLToPath(new URL(path, import.meta.url))

export const BOARD_COPIES = ['departure-ta7670e', 'arrival-devkit']
  .map(board => here(`../firmware/${board}/src/portal.html.gz`))

export async function buildPage() {
  const result = await build({
    absWorkingDir: here('.'),
    entryPoints: ['src/main.jsx'],
    bundle: true,
    minify: true,
    write: false,
    outdir: 'dist',
    format: 'iife',
    jsx: 'automatic',
    jsxImportSource: 'preact',
    legalComments: 'none',
    charset: 'utf8',
  })
  const output = extension => result.outputFiles.find(file => file.path.endsWith(extension)).text
  // o ícone vazio evita que o navegador peça /favicon.ico
  return '<!DOCTYPE html><html lang="pt-BR"><head><meta charset="utf-8">' +
    '<meta name="viewport" content="width=device-width,initial-scale=1">' +
    '<title>Portal da tirolesa</title><link rel="icon" href="data:,">' +
    `<style>${output('.css')}</style></head><body><div id="root"></div>` +
    `<script>${output('.js').replaceAll('</script', '<\\/script')}</script></body></html>`
}

export const compress = page => gzipSync(page, { level: 9 })

if (import.meta.url === pathToFileURL(process.argv[1] ?? '').href) {
  const page = await buildPage()
  const packed = compress(page)
  await mkdir(here('dist'), { recursive: true })
  await writeFile(here('dist/portal.html'), page)
  if (!process.argv.includes('--dist-only')) {
    for (const path of BOARD_COPIES) await writeFile(path, packed)
  }
  console.log(`portal.html: ${Buffer.byteLength(page)} bytes, compactado: ${packed.length} bytes`)
}
