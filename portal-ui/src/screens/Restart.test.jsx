import { act, cleanup, fireEvent, render, screen, within } from '@testing-library/preact'
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest'
import { App } from '../App.jsx'

const STATUS = {
  device: 'partida-01', departure: true, network: 'Tirolesa-Base', ip: '192.168.0.42',
  apName: 'partida-01-setup', restartNeeded: true, cuts: [], signal: null, events: [],
  time: '2026-12-19T14:32:00-03:00', queue: 0, tagged: 0, untagged: 0, lastTripMs: null,
  reader: true, tags: [], absences: [],
}

let board // 'up', 'down' ou 'restarted' (voltou e esqueceu o acesso)
let sent

const answer = (code, body) => new Response(JSON.stringify(body), { status: code })

beforeEach(() => {
  vi.useFakeTimers()
  board = 'up'
  sent = []
  vi.stubGlobal('fetch', async (path, { method }) => {
    if (method === 'POST') sent.push(`${method} ${path}`)
    if (board === 'down') throw new TypeError('fetch failed')
    if (board === 'restarted') return answer(401, { device: 'partida-01' })
    if (path === '/api/status') return answer(200, STATUS)
    if (path === '/api/config') return answer(200, { restartNeeded: true, values: {} })
    return answer(200, {})
  })
})

afterEach(() => {
  cleanup()
  vi.unstubAllGlobals()
  vi.useRealTimers()
})

const wait = ms => act(() => vi.advanceTimersByTimeAsync(ms))
const dialog = () => document.querySelector('dialog')

async function open() {
  render(<App />)
  await wait(0)
  fireEvent.click(screen.getByRole('button', { name: 'Configurações' }))
  await wait(0)
}

async function press(name, inside = document.body) {
  fireEvent.click(within(inside).getByRole('button', { name }))
  await wait(0)
}

describe('Restart', () => {
  it('ui28 both restart buttons ask before restarting', async () => {
    await open()
    for (const name of ['Reiniciar a placa', 'Reiniciar']) {
      await press(name)
      expect(dialog().open).toBe(true)
      expect(dialog().querySelector('h2').textContent).toBe('Reiniciar a placa?')
      expect(dialog().querySelector('p').textContent.replace(/\s+/g, ' ')).toBe(
        'A contagem para por alguns segundos. Uma viagem em andamento é perdida; as que estão ' +
        'na fila ficam guardadas.')
      expect(sent).toEqual([])
      await press('Cancelar', dialog())
    }
  })

  it('ui29 shows the login once the board answers again', async () => {
    await open()
    await press('Reiniciar a placa')
    await press('Reiniciar', dialog())
    expect(sent).toEqual(['POST /api/reboot'])
    expect(dialog()).toBeNull()
    expect(screen.getByText('Reiniciando a placa')).toBeTruthy()
    board = 'down'
    await wait(6000)
    expect(screen.queryByRole('button', { name: 'Entrar' })).toBeNull()
    board = 'restarted'
    await wait(2000)
    expect(screen.getByRole('button', { name: 'Entrar' })).toBeTruthy()
  })

  it('ui30 cancel sends nothing', async () => {
    await open()
    await press('Reiniciar a placa')
    await press('Cancelar', dialog())
    expect(dialog()).toBeNull()
    await wait(2000)
    expect(sent).toEqual([])
    expect(screen.getByRole('button', { name: 'Reiniciar a placa' })).toBeTruthy()
  })
})
