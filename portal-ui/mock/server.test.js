// @vitest-environment node
// Confere a placa simulada contra o contrato do design (rotas, códigos e campos).
import { afterEach, describe, expect, it } from 'vitest'
import { createBoard, LOGIN } from './server.mjs'

let board
let base

async function start(state) {
  board = createBoard(state)
  await new Promise(done => board.server.listen(0, '127.0.0.1', done))
  base = `http://127.0.0.1:${board.server.address().port}`
}

afterEach(() => new Promise(done => {
  board.server.close(done)
  board.server.closeAllConnections()
}))

async function call(method, path, { cookie, form } = {}) {
  const res = await fetch(base + path, {
    method,
    headers: cookie ? { Cookie: cookie } : {},
    body: form ? new URLSearchParams(form) : undefined,
  })
  const text = await res.text()
  return {
    status: res.status,
    cookie: res.headers.get('set-cookie'),
    body: res.headers.get('content-type') === 'application/json' ? JSON.parse(text) : text,
  }
}

async function login(credentials = LOGIN) {
  const res = await call('POST', '/api/login', { form: credentials })
  expect(res.status).toBe(200)
  return res.cookie.split(';')[0]
}

const PROTECTED = [
  ['GET', '/api/status'], ['GET', '/api/config'], ['POST', '/api/logout'],
  ['POST', '/api/wifi'], ['POST', '/api/params'], ['POST', '/api/reboot'],
]
const SHARED = ['apName', 'cuts', 'debounceMs', 'departure', 'device', 'events', 'ip', 'network',
  'restartNeeded', 'signal']
const DEPARTURE = ['absences', 'lastTripMs', 'queue', 'reader', 'tagged', 'tags', 'time', 'untagged']

describe('simulated board', () => {
  it('answers 401 with only the device name without a session', async () => {
    await start()
    for (const [method, path] of PROTECTED) {
      const res = await call(method, path)
      expect([path, res.status, res.body]).toEqual([path, 401, { device: 'partida-01' }])
    }
  })

  it('opens one session with a strict cookie and ends it on a new login or on logout', async () => {
    await start()
    const wrong = await call('POST', '/api/login', { form: { user: 'admin', password: 'x' } })
    expect([wrong.status, wrong.body, wrong.cookie]).toEqual([401, { device: 'partida-01' }, null])
    const res = await call('POST', '/api/login', { form: LOGIN })
    expect(res.cookie).toMatch(/^session=[0-9a-f]{32}; Path=\/; HttpOnly; SameSite=Strict$/)
    const first = res.cookie.split(';')[0]
    const second = await login()
    expect((await call('GET', '/api/status', { cookie: first })).status).toBe(401)
    expect((await call('GET', '/api/status', { cookie: second })).status).toBe(200)
    expect((await call('POST', '/api/logout', { cookie: second })).status).toBe(200)
    expect((await call('GET', '/api/status', { cookie: second })).status).toBe(401)
  })

  it('answers 404 for unknown routes', async () => {
    await start()
    const cookie = await login()
    expect((await call('GET', '/api/nada', { cookie })).status).toBe(404)
    expect((await call('GET', '/api/login', { cookie })).status).toBe(404)
    expect((await call('GET', '/nada')).status).toBe(404)
  })

  it('reports the departure status with the fields of the design', async () => {
    await start()
    const { body } = await call('GET', '/api/status', { cookie: await login() })
    expect(Object.keys(body).sort()).toEqual([...SHARED, ...DEPARTURE].sort())
    expect(body).toMatchObject({ departure: true, network: 'Tirolesa-Base', queue: 0 })
    expect(body.cuts[0]).toEqual({ ms: 412, counted: true })
    expect(body.signal).toEqual({ dbm: -87, ageS: 8 })
    expect(body.tags[0]).toEqual({ epc: 'E28011700000020F1A2B3C4D', ageS: 4 })
    expect(Object.keys(body.absences[0]).sort())
      .toEqual(['duration', 'end', 'open', 'reason', 'start'])
    expect(body.absences.some(a => a.open)).toBe(false)
  })

  it('has a state without internet', async () => {
    await start({ offline: true })
    const { body } = await call('GET', '/api/status', { cookie: await login() })
    expect(body).toMatchObject({
      network: '', ip: '192.168.4.1', apName: 'partida-01-setup', queue: 3,
    })
    expect(body.absences[0]).toMatchObject({ end: 'em andamento', reason: 'sem Wi-Fi', open: true })
  })

  it('has an arrival state without departure fields', async () => {
    await start({ arrival: true })
    const cookie = await login()
    const { body } = await call('GET', '/api/status', { cookie })
    expect(Object.keys(body).sort()).toEqual([...SHARED].sort())
    expect(body).toMatchObject({ departure: false, device: 'chegada-01' })
    const config = (await call('GET', '/api/config', { cookie })).body
    expect(Object.keys(config.values)).not.toContain('rfid_window_ms')
  })

  it('has a state that does not answer', async () => {
    await start()
    const cookie = await login()
    board.setState({ down: true })
    await expect(call('GET', '/api/status', { cookie })).rejects.toThrow()
    board.setState({ down: false })
    expect((await call('GET', '/api/status', { cookie })).status).toBe(200)
  })

  it('has a state that fails to save and keeps the old values', async () => {
    await start({ failSave: true })
    const cookie = await login()
    expect((await call('POST', '/api/params', { cookie, form: { beam_debounce_ms: '80' } })).status)
      .toBe(500)
    expect((await call('POST', '/api/wifi', { cookie, form: { ssid: 'outra' } })).status).toBe(500)
    const { body } = await call('GET', '/api/config', { cookie })
    expect(body.values).toMatchObject({ beam_debounce_ms: '50', ssid: 'Tirolesa-Base' })
  })

  it('names the rejected field and saves nothing', async () => {
    await start()
    const cookie = await login()
    const res = await call('POST', '/api/params',
      { cookie, form: { device_id: 'partida-02', group_window_ms: '1' } })
    expect([res.status, res.body]).toEqual([400, { field: 'group_window_ms' }])
    const wifi = await call('POST', '/api/wifi', { cookie, form: { ssid: 'r', password: 'curta' } })
    expect([wifi.status, wifi.body]).toEqual([400, { field: 'password' }])
    const { body } = await call('GET', '/api/config', { cookie })
    expect(body.values).toMatchObject({ device_id: 'partida-01', ssid: 'Tirolesa-Base' })
  })

  it('serves the saved values without passwords and asks for a restart until rebooted', async () => {
    await start()
    const cookie = await login()
    await call('POST', '/api/wifi', { cookie, form: { ssid: 'outra', password: 'senha-do-local' } })
    expect((await call('GET', '/api/config', { cookie })).body.restartNeeded).toBe(false)
    await call('POST', '/api/params',
      { cookie, form: { beam_debounce_ms: '80', portal_password: 'senha-nova-1' } })
    const { body } = await call('GET', '/api/config', { cookie })
    expect(body.restartNeeded).toBe(true)
    expect(Object.keys(body.values).sort()).toEqual(['beam_debounce_ms', 'device_id',
      'group_window_ms', 'network_id', 'portal_user', 'rfid_tx_power_dbm', 'rfid_window_ms',
      'ssid', 'trip_timeout_ms'])
    expect(body.values.beam_debounce_ms).toBe('80')
    expect((await call('POST', '/api/reboot', { cookie })).status).toBe(200)
    expect((await call('GET', '/api/status', { cookie })).status).toBe(401)
    const again = await login({ user: 'admin', password: 'senha-nova-1' })
    expect((await call('GET', '/api/config', { cookie: again })).body.restartNeeded).toBe(false)
  })
})
