import { cleanup, render, screen } from '@testing-library/preact'
import { afterEach, describe, expect, it } from 'vitest'
import { Measures } from './Measures.jsx'

afterEach(cleanup)

const DEPARTURE = {
  departure: true, debounceMs: 80, lastTripMs: 31400, reader: true,
  signal: { dbm: -87, ageS: 8 },
  cuts: [{ ms: 200, counted: true }, { ms: 50, counted: false }, { ms: 400, counted: true }],
  tags: [{ epc: 'E28011700000020F1A2B3C4D', ageS: 4 }, { epc: 'E2801170<b>', ageS: 312 }],
}

const show = changes => render(<Measures status={{ ...DEPARTURE, ...changes }} />)
const titles = () => [...document.querySelectorAll('.card h2')].map(e => e.textContent)
const card = title => screen.getByRole('heading', { name: title }).parentElement
const texts = selector => [...document.querySelectorAll(selector)].map(e => e.textContent)

describe('Measures', () => {
  it('ui19 shows the departure cards with one bar per cut', () => {
    show({})
    expect(titles()).toEqual(
      ['Última viagem', 'Leitor', 'Sinal do rádio', 'Cortes do feixe', 'Tags lidas'])
    expect(card('Cortes do feixe').querySelector('small').textContent)
      .toBe('Do mais recente para o mais antigo. Menos de 80 ms não conta.')
    expect([...document.querySelectorAll('.cut i')].map(bar => bar.style.width))
      .toEqual(['50%', '12.5%', '100%'])
  })

  it('ui20 keeps the CAL texts', () => {
    show({})
    expect(card('Última viagem').textContent).toBe('Última viagem31,4s')
    expect(card('Leitor').textContent).toBe('Leitorrespondendo')
    expect(card('Sinal do rádio').textContent).toBe('Sinal do rádio-87dBmÚltima mensagem há 8 s')
    expect(texts('.cut')).toEqual(['200 mscontou', '50 msnão contou', '400 mscontou'])
    expect(texts('.epc')).toEqual(['E28011700000020F1A2B3C4D', 'E2801170<b>'])
    expect(card('Tags lidas').textContent).toContain('há 312 s')
    cleanup()
    show({ reader: false })
    expect(card('Leitor').textContent).toBe('Leitorsem resposta')
  })

  it('ui20 reads sem medição for what does not exist yet', () => {
    show({ lastTripMs: null, signal: null, cuts: [], tags: [] })
    for (const title of ['Última viagem', 'Sinal do rádio', 'Tags lidas']) {
      expect(card(title).textContent).toBe(`${title}sem medição`)
    }
    expect(card('Cortes do feixe').querySelector('p').textContent).toBe('sem medição')
  })

  it('ui20 the arrival shows only the signal and the cuts', () => {
    render(<Measures status={{ departure: false, debounceMs: 50, signal: null, cuts: [] }} />)
    expect(titles()).toEqual(['Sinal do rádio', 'Cortes do feixe'])
  })
})
