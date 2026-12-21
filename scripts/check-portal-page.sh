#!/usr/bin/env bash
# A página embutida nas placas é a que portal-ui/ gera hoje (UI-39, UI-40). Compara o
# conteúdo descompactado, sem escrever nada. Precisa de `npm ci` em portal-ui/.
set -u
cd "$(dirname "$0")/../portal-ui" || exit 1

node --input-type=module - <<'JS'
import { readFile } from 'node:fs/promises'
import { gunzipSync } from 'node:zlib'
import { BOARD_COPIES, buildPage } from './build.mjs'

const page = await buildPage()
for (const path of BOARD_COPIES) {
  const embedded = await readFile(path).then(gunzipSync).then(String).catch(() => null)
  if (embedded === page) continue
  console.error(`desatualizada ou ausente: ${path}`)
  console.error('gere de novo com: cd portal-ui && npm run build')
  process.exitCode = 1
}
if (!process.exitCode) console.log(`página em dia nas ${BOARD_COPIES.length} placas`)
JS
