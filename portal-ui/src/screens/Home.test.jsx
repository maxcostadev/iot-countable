import { cleanup, render, screen } from '@testing-library/preact'
import { afterEach, describe, expect, it } from 'vitest'
import { Home } from './Home.jsx'

afterEach(cleanup)

const DEPARTURE = {
  device: 'partida-01', departure: true, network: 'Tirolesa-Base', ip: '192.168.0.42',
  apName: 'partida-01-setup', restartNeeded: false, cuts: [{ ms: 412, counted: true }],
  signal: { dbm: -87, ageS: 8 }, events: [], time: '2026-12-19T14:32:00-03:00', queue: 0,
  tagged: 42, untagged: 3, lastTripMs: 31400, reader: true, tags: [], absences: [],
}
const ARRIVAL = {
  device: 'chegada-01', departure: false, network: 'Tirolesa-Base', ip: '192.168.0.43',
  apName: 'chegada-01-setup', restartNeeded: false, cuts: [{ ms: 412, counted: true }],
  signal: { dbm: -87, ageS: 8 }, events: [],
}
const OPEN = {
  start: '2026-12-19 14:26:00', end: 'em andamento', duration: '6 min 12 s',
  reason: 'sem Wi-Fi', open: true,
}
const CLOSED = {
  start: '2026-12-19 09:12:00', end: '2026-12-19 09:31:04', duration: '19 min 4 s',
  reason: 'sem resposta da API', open: false,
}

const show = (changes, base = DEPARTURE) => render(<Home status={{ ...base, ...changes }} />)
const hero = () => [...document.querySelectorAll('.hero h1, .hero p')].map(e => e.textContent)
const cards = () => [...document.querySelectorAll('.card')].map(card =>
  [...card.children].map(e => e.textContent))

describe('Home', () => {
  it('ui09 shows the connection and the six departure cards', () => {
    show({})
    expect(hero()).toEqual(['Conectada', 'Rede Tirolesa-Base', '192.168.0.42, 14:32'])
    expect(cards()).toEqual([
      ['Na fila', '0', 'tudo enviado'],
      ['Última viagem', '31,4s', 'da saída à chegada'],
      ['Com tag', '42', 'viagens desde que ligou'],
      ['Sem tag', '3', 'viagens desde que ligou'],
      ['Leitor de capacetes', 'respondendo'],
      ['Sinal do rádio', '-87dBm', 'Última mensagem há 8 s'],
    ])
  })

  it('ui09 shows what has not been measured yet', () => {
    show({ time: '', lastTripMs: null, signal: null, reader: false })
    expect(hero()[2]).toBe('192.168.0.42, sem hora')
    expect(cards()[1]).toEqual(['Última viagem', 'sem medição', 'da saída à chegada'])
    expect(cards()[4]).toEqual(['Leitor de capacetes', 'sem resposta'])
    expect(cards()[5]).toEqual(['Sinal do rádio', 'sem medição'])
  })

  it('ui10 the arrival shows only the signal and the last cut', () => {
    show({}, ARRIVAL)
    expect(hero()).toEqual(['Conectada', 'Rede Tirolesa-Base', '192.168.0.43'])
    expect(cards()).toEqual([
      ['Sinal do rádio', '-87dBm', 'Última mensagem há 8 s'],
      ['Último corte do feixe', '412ms', 'contou'],
    ])
  })

  it('ui10 the arrival without cuts reads sem medição', () => {
    show({ cuts: [] }, ARRIVAL)
    expect(cards()[1]).toEqual(['Último corte do feixe', 'sem medição'])
  })

  it('ui11 without network shows the board own network', () => {
    show({ network: '', ip: '192.168.4.1' })
    expect(hero()).toEqual(['Sem conexão', 'Rede própria partida-01-setup', '192.168.4.1, 14:32'])
  })

  it('ui12 an open absence shows the API notice', () => {
    show({ absences: [OPEN, CLOSED] })
    expect(document.querySelector('.note').textContent).toBe(
      'Sem contato com a APIDesde 14:26, sem Wi-Fi. As viagens ficam guardadas na placa.')
    cleanup()
    show({ absences: [CLOSED] })
    expect(screen.queryByText('Sem contato com a API')).toBeNull()
  })

  it('ui13 an empty queue reads tudo enviado', () => {
    show({ queue: 0 })
    expect(screen.getByText('tudo enviado')).toBeTruthy()
    cleanup()
    show({ queue: 3 })
    expect(screen.queryByText('tudo enviado')).toBeNull()
    expect(cards()[0]).toEqual(['Na fila', '3', 'viagens aguardando envio'])
    cleanup()
    show({ queue: 1 })
    expect(cards()[0]).toEqual(['Na fila', '1', 'viagem aguardando envio'])
  })
})
