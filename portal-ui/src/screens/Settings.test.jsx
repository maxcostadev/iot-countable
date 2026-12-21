import { act, cleanup, fireEvent, render, screen } from '@testing-library/preact'
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest'
import { App } from '../App.jsx'

const STATUS = {
  device: 'partida-01', departure: true, network: 'Tirolesa-Base', ip: '192.168.0.42',
  apName: 'partida-01-setup', restartNeeded: false, cuts: [], signal: null, events: [],
  time: '2026-12-19T14:32:00-03:00', queue: 0, tagged: 0, untagged: 0, lastTripMs: null,
  reader: true, tags: [], absences: [],
}
const VALUES = {
  ssid: 'Tirolesa-Base', device_id: 'partida-01', network_id: '1', trip_timeout_ms: '45000',
  group_window_ms: '3000', beam_debounce_ms: '50', rfid_tx_power_dbm: '26',
  rfid_window_ms: '2000', portal_user: 'admin',
}

let status
let values
let saving // a resposta dos salvamentos
let sent
let configReads

const answer = (code, body) => new Response(JSON.stringify(body), { status: code })

beforeEach(() => {
  vi.useFakeTimers()
  status = STATUS
  values = VALUES
  saving = () => answer(200, {})
  sent = []
  configReads = 0
  vi.stubGlobal('fetch', async (path, { method, body }) => {
    if (path === '/api/status') return answer(200, status)
    if (path === '/api/config') {
      configReads++
      return answer(200, { restartNeeded: false, values })
    }
    sent.push([`${method} ${path}`, Object.fromEntries(body ?? [])])
    return saving()
  })
})

afterEach(() => {
  cleanup()
  vi.unstubAllGlobals()
  vi.useRealTimers()
})

const wait = ms => act(() => vi.advanceTimersByTimeAsync(ms))
const input = label => screen.getByLabelText(label)
const type = (label, value) => fireEvent.input(input(label), { target: { value } })
const toast = () => document.getElementById('toast')?.textContent

async function open() {
  render(<App />)
  await wait(0)
  fireEvent.click(screen.getByRole('button', { name: 'Configurações' }))
  await wait(0)
}

async function press(name) {
  fireEvent.click(screen.getByRole('button', { name }))
  await wait(0)
}

const headings = () => [...document.querySelectorAll('h2')].map(e => e.textContent)

describe('Settings', () => {
  it('ui22 shows the saved values in the two forms', async () => {
    await open()
    expect(headings().slice(0, 4)).toEqual(
      ['Rede Wi-Fi do local', 'Contagem', 'Leitor de capacetes', 'Acesso'])
    expect(['Nome da rede', 'Nome da placa', 'Código do par de placas', 'Tempo máximo da viagem',
      'Janela de agrupamento', 'Menor corte que conta', 'Potência do leitor', 'Janela das tags',
      'Usuário do portal', 'Senha da rede', 'Nova senha do portal', 'Nova senha da rede própria']
      .map(label => input(label).value)).toEqual(['Tirolesa-Base', 'partida-01', '1', '45000',
      '3000', '50', '26', '2000', 'admin', '', '', ''])
  })

  it('ui22 sends every setting under the name the board knows', async () => {
    await open()
    type('Menor corte que conta', '80')
    type('Nova senha do portal', 'outra-senha')
    await press('Salvar ajustes')
    expect(sent).toEqual([['POST /api/params', {
      device_id: 'partida-01', network_id: '1', trip_timeout_ms: '45000', group_window_ms: '3000',
      beam_debounce_ms: '80', rfid_tx_power_dbm: '26', rfid_window_ms: '2000',
      portal_user: 'admin', portal_password: 'outra-senha', ap_password: '',
    }]])
    expect(toast()).toBe('Ajustes salvos')
    expect(input('Nova senha do portal').value).toBe('')
    expect(input('Menor corte que conta').value).toBe('80')
    await wait(3500)
    expect(toast()).toBeUndefined()
  })

  it('ui23 the arrival has no reader group', async () => {
    status = { ...STATUS, departure: false }
    const { rfid_tx_power_dbm, rfid_window_ms, ...arrival } = VALUES
    values = arrival
    await open()
    expect(headings()).not.toContain('Leitor de capacetes')
    expect(screen.queryByLabelText('Potência do leitor')).toBeNull()
    await press('Salvar ajustes')
    expect(Object.keys(sent[0][1])).not.toContain('rfid_window_ms')
  })

  it('ui24 a rejected field is marked and keeps the text', async () => {
    await open()
    saving = () => answer(400, { field: 'beam_debounce_ms' })
    type('Menor corte que conta', '900')
    await press('Salvar ajustes')
    const field = input('Menor corte que conta')
    expect(field.value).toBe('900')
    expect(field.getAttribute('aria-invalid')).toBe('true')
    expect(field.closest('.field').classList.contains('err')).toBe(true)
    expect(document.querySelectorAll('.err')).toHaveLength(1)
    expect(document.activeElement).toBe(field)
    expect(toast()).toBe('Nada foi salvo. Confira o campo marcado')
  })

  it('ui24 marks the Wi-Fi password the board refused', async () => {
    await open()
    saving = () => answer(400, { field: 'password' })
    type('Senha da rede', 'curta')
    await press('Salvar e conectar')
    expect(input('Senha da rede').getAttribute('aria-invalid')).toBe('true')
    expect(input('Senha da rede').value).toBe('curta')
    expect(document.querySelectorAll('.err')).toHaveLength(1)
  })

  it('ui25 a store failure shows the message', async () => {
    await open()
    saving = () => answer(500, {})
    await press('Salvar ajustes')
    expect(toast()).toBe('Falha ao gravar. Nada foi salvo')
  })

  it('ui26 no answer shows the message', async () => {
    await open()
    saving = () => { throw new TypeError('fetch failed') }
    await press('Salvar ajustes')
    expect(toast()).toBe('A placa não respondeu. Confira se o ajuste foi salvo')
    expect(sent).toHaveLength(1)
  })

  it('ui27 shows Falta reiniciar from the board answer', async () => {
    status = { ...STATUS, restartNeeded: true }
    await open()
    expect(screen.getByText('Falta reiniciar')).toBeTruthy()
    status = STATUS
    await wait(2000)
    expect(screen.queryByText('Falta reiniciar')).toBeNull()
  })

  it('ui31 saving the network shows the message', async () => {
    await open()
    type('Nome da rede', 'Outra-Rede')
    type('Senha da rede', 'senha-da-rede')
    await press('Salvar e conectar')
    expect(sent).toEqual(
      [['POST /api/wifi', { ssid: 'Outra-Rede', password: 'senha-da-rede' }]])
    expect(toast()).toBe('Rede salva. Conectando')
  })

  it('ui32 polling keeps what is being typed', async () => {
    await open()
    type('Nome da rede', 'Meio-dig')
    values = { ...VALUES, ssid: 'Trocada' }
    status = { ...STATUS, network: 'Trocada', restartNeeded: true }
    // busca a busca: cada act aplica os efeitos antes da próxima
    for (let poll = 0; poll < 3; poll++) {
      await wait(2000)
      await wait(0)
      expect(input('Nome da rede').value).toBe('Meio-dig')
    }
    expect(configReads).toBe(1)
  })

  it('ui33 Mostrar reveals the typed password', async () => {
    await open()
    type('Nova senha do portal', 'segredo-novo')
    const field = input('Nova senha do portal')
    const button = field.parentElement.querySelector('button')
    fireEvent.click(button)
    expect([field.type, field.value, button.textContent]).toEqual(
      ['text', 'segredo-novo', 'Ocultar'])
    fireEvent.click(button)
    expect([field.type, button.textContent]).toEqual(['password', 'Mostrar'])
  })

  it('ui08 a save answered with 401 shows the login', async () => {
    await open()
    saving = () => answer(401, { device: 'partida-01' })
    await press('Salvar ajustes')
    expect(screen.getByRole('button', { name: 'Entrar' })).toBeTruthy()
    expect(screen.getByRole('heading', { level: 1 }).textContent).toBe('partida-01')
  })
})
