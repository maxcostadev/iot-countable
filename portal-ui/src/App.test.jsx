import { act, cleanup, fireEvent, render, screen } from '@testing-library/preact'
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest'
import { App } from './App.jsx'

const STATUS = {
  device: 'partida-01', departure: true, network: 'Tirolesa-Base', ip: '192.168.0.42',
  apName: 'partida-01-setup', restartNeeded: false, cuts: [], signal: null, events: [],
  time: '2026-12-19T14:32:00-03:00', queue: 0, tagged: 0, untagged: 0, lastTripMs: null,
  reader: true, tags: [], absences: [],
}

let board // o que a placa faz no próximo request

const answer = (status, body) => new Response(JSON.stringify(body), { status })
const up = () => answer(200, STATUS)
const lost = () => { throw new TypeError('fetch failed') }
const denied = () => answer(401, { device: 'partida-01' })

beforeEach(() => {
  vi.useFakeTimers()
  board = up
  vi.stubGlobal('fetch', async (path, options) => board(path, options))
})

afterEach(() => {
  cleanup()
  vi.unstubAllGlobals()
  vi.useRealTimers()
})

const wait = ms => act(() => vi.advanceTimersByTimeAsync(ms))
const tab = name => screen.getByRole('button', { name })

describe('App', () => {
  it('ui47 shows Carregando before the first answer', async () => {
    let deliver
    board = () => new Promise(resolve => { deliver = resolve })
    render(<App />)
    await wait(0)
    expect(screen.getByText('Carregando')).toBeTruthy()
    await act(async () => deliver(up()))
    await wait(0)
    expect(screen.queryByText('Carregando')).toBeNull()
    expect(screen.getByText('partida-01')).toBeTruthy()
  })

  it('switches between the four tabs', async () => {
    render(<App />)
    await wait(0)
    for (const name of ['Medições', 'Configurações', 'Histórico', 'Início']) {
      fireEvent.click(tab(name))
      expect(tab(name).getAttribute('aria-current')).toBe('page')
      expect(document.querySelectorAll('[aria-current]')).toHaveLength(1)
      if (name !== 'Início') expect(screen.getByRole('heading', { level: 1 }).textContent).toBe(name)
    }
  })

  it('ui17 ui18 shows the notice after three failures and drops it on an answer', async () => {
    render(<App />)
    await wait(0)
    board = lost
    await wait(4000)
    expect(screen.queryByRole('alert')).toBeNull()
    await wait(2000)
    expect(screen.getByRole('alert').textContent).toBe(
      'A placa não está respondendoOs dados abaixo são de antes. Tentando de novo.')
    expect(screen.queryByText('Carregando')).toBeNull()
    board = up
    await wait(2000)
    expect(screen.queryByRole('alert')).toBeNull()
  })

  it('ui08 a 401 shows the login', async () => {
    render(<App />)
    await wait(0)
    board = denied
    await wait(2000)
    expect(screen.queryByRole('navigation')).toBeNull()
    expect(screen.getByRole('button', { name: 'Entrar' })).toBeTruthy()
    expect(screen.getByRole('heading', { level: 1 }).textContent).toBe('partida-01')
  })

  it('ui05 Sair shows the login', async () => {
    const requests = []
    board = (path, { method }) => {
      requests.push(`${method} ${path}`)
      return up()
    }
    render(<App />)
    await wait(0)
    fireEvent.click(tab('Sair'))
    await wait(0)
    expect(requests).toContain('POST /api/logout')
    expect(screen.getByRole('button', { name: 'Entrar' })).toBeTruthy()
    expect(screen.getByRole('heading', { level: 1 }).textContent).toBe('partida-01')
    const after = requests.length
    await wait(10000)
    expect(requests).toHaveLength(after) // o login não busca dados
  })

  it('ui05 Sair without an answer keeps the portal open', async () => {
    board = path => (path === '/api/logout' ? lost() : up())
    render(<App />)
    await wait(0)
    fireEvent.click(tab('Sair'))
    await wait(0)
    expect(screen.getByRole('navigation')).toBeTruthy()
    expect(screen.queryByRole('button', { name: 'Entrar' })).toBeNull()
  })
})
