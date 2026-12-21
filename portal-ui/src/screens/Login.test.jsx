import { act, cleanup, fireEvent, render, screen } from '@testing-library/preact'
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest'
import { App } from '../App.jsx'

const STATUS = {
  device: 'partida-01', departure: true, network: 'Tirolesa-Base', ip: '192.168.0.42',
  apName: 'partida-01-setup', restartNeeded: false, cuts: [], signal: null, events: [],
  time: '2026-12-19T14:32:00-03:00', queue: 0, tagged: 0, untagged: 0, lastTripMs: null,
  reader: true, tags: [], absences: [],
}

let session
let silent

const answer = (status, body) => new Response(JSON.stringify(body), { status })

beforeEach(() => {
  vi.useFakeTimers()
  session = false
  silent = false
  vi.stubGlobal('fetch', async (path, { body }) => {
    if (path === '/api/login') {
      if (silent) throw new TypeError('fetch failed')
      session = body.get('user') === 'admin' && body.get('password') === 'senha-exemplo'
      return session ? answer(200, {}) : answer(401, { device: 'partida-01' })
    }
    return session ? answer(200, STATUS) : answer(401, { device: 'partida-01' })
  })
})

afterEach(() => {
  cleanup()
  vi.unstubAllGlobals()
  vi.useRealTimers()
})

const wait = ms => act(() => vi.advanceTimersByTimeAsync(ms))
const password = () => screen.getByLabelText('Senha')

async function enter(user, secret) {
  fireEvent.input(screen.getByLabelText('Usuário'), { target: { value: user } })
  fireEvent.input(password(), { target: { value: secret } })
  fireEvent.click(screen.getByRole('button', { name: 'Entrar' }))
  await wait(0)
}

async function open() {
  render(<App />)
  await wait(0)
}

describe('Login', () => {
  it('ui01 without access shows the login with the board name', async () => {
    await open()
    expect(screen.getByRole('heading', { level: 1 }).textContent).toBe('partida-01')
    expect(screen.getByText('Portal da tirolesa')).toBeTruthy()
    expect(password().type).toBe('password')
    expect(screen.queryByRole('navigation')).toBeNull()
  })

  it('ui02 a valid login opens Início', async () => {
    await open()
    await enter('admin', 'senha-exemplo')
    expect(screen.getByRole('button', { name: 'Início' }).getAttribute('aria-current'))
      .toBe('page')
    expect(screen.queryByRole('button', { name: 'Entrar' })).toBeNull()
  })

  it('ui02 a valid login opens Início after a lost session', async () => {
    await open()
    await enter('admin', 'senha-exemplo')
    fireEvent.click(screen.getByRole('button', { name: 'Histórico' }))
    session = false
    await wait(2000)
    await enter('admin', 'senha-exemplo')
    expect(screen.getByRole('button', { name: 'Início' }).getAttribute('aria-current'))
      .toBe('page')
  })

  it('ui03 a wrong login shows the message', async () => {
    await open()
    await enter('admin', 'errada')
    expect(screen.getByRole('alert').textContent).toBe('Usuário ou senha incorretos')
    expect(screen.getByRole('button', { name: 'Entrar' })).toBeTruthy()
    expect(screen.queryByRole('navigation')).toBeNull()
    expect(password().value).toBe('errada')
  })

  it('says the board did not answer instead of blaming the password', async () => {
    await open()
    silent = true
    await enter('admin', 'senha-exemplo')
    expect(screen.getByRole('alert').textContent).toBe('A placa não respondeu. Tente de novo')
  })

  it('ui33 Mostrar reveals the typed password', async () => {
    await open()
    fireEvent.input(password(), { target: { value: 'segredo' } })
    fireEvent.click(screen.getByRole('button', { name: 'Mostrar' }))
    expect([password().type, password().value]).toEqual(['text', 'segredo'])
    fireEvent.click(screen.getByRole('button', { name: 'Ocultar' }))
    expect(password().type).toBe('password')
  })
})
