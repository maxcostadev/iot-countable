// @vitest-environment node
import { gunzipSync } from 'node:zlib'
import { describe, expect, it } from 'vitest'
import { buildPage, compress } from './build.mjs'

describe('build', () => {
  it('ui40 the page fits in 40960 bytes', async () => {
    const page = await buildPage()
    const packed = compress(page)
    expect(packed.length).toBeLessThanOrEqual(40960)
    expect(gunzipSync(packed).toString()).toBe(page)
  })

  it('ui39 the page names no other address', async () => {
    const page = await buildPage()
    // o único endereço é o espaço de nomes do SVG, que o navegador não busca
    const addresses = page.match(/(https?:)?\/\/[a-z0-9-]+\.[a-z]{2,}[^"'`\s)]*/gi) ?? []
    expect(addresses.filter(url => !url.startsWith('http://www.w3.org/'))).toEqual([])
    expect(page).not.toMatch(/<(script|img|link)[^>]+(src|href)="(?!data:)/)
  })
})
