// Placa simulada: responde o contrato de /api do design, com os dados de exemplo do protótipo.
// Uso: node mock/server.mjs [--port 4173] [--arrival] [--offline] [--down] [--fail-save]
// POST /__mock com JSON troca o estado durante um teste: {"offline":true}.
import { randomBytes } from 'node:crypto'
import { readFile } from 'node:fs/promises'
import { createServer } from 'node:http'
import { pathToFileURL } from 'node:url'

export const LOGIN = { user: 'admin', password: 'senha-exemplo' }

const PAGE = new URL('../dist/portal.html', import.meta.url)

// faixas e tamanhos aceitos por applyParams e applyWifi (device_config.cpp)
const NUMBERS = {
  network_id: [1, 65535],
  trip_timeout_ms: [5000, 600000],
  group_window_ms: [500, 10000],
  beam_debounce_ms: [5, 500],
  rfid_tx_power_dbm: [15, 26],
  rfid_window_ms: [500, 5000],
}
const READER_FIELDS = ['rfid_tx_power_dbm', 'rfid_window_ms']
const PASSWORDS = ['portal_password', 'ap_password']

const length = (value, min, max) => value.length >= min && value.length <= max
const validParam = {
  device_id: v => /^[a-z0-9-]{1,24}$/.test(v),
  portal_user: v => !v.includes(':') && length(v, 1, 32),
  portal_password: v => v === '' || length(v, 8, 63),
  ap_password: v => v === '' || length(v, 8, 63),
  ...Object.fromEntries(Object.entries(NUMBERS).map(([name, [min, max]]) =>
    [name, v => /^\d+$/.test(v) && Number(v) >= min && Number(v) <= max])),
}

function defaultValues(arrival) {
  return {
    ssid: 'Tirolesa-Base',
    device_id: arrival ? 'chegada-01' : 'partida-01',
    network_id: '1',
    trip_timeout_ms: '45000',
    group_window_ms: '3000',
    beam_debounce_ms: '50',
    ...(arrival ? {} : { rfid_tx_power_dbm: '26', rfid_window_ms: '2000' }),
    portal_user: LOGIN.user,
  }
}

function status(board) {
  const { arrival, offline } = board.state
  const device = board.inUse.device_id
  const events = [
    'trip stored', 'lora rx ARRIVED', 'lora tx DEPART', 'beam', 'trip stored',
    'trip without tag', 'rfid: channels set', 'lora: begin ok', 'wifi: ap on',
    'boot: reason=power on',
  ]
  const body = {
    device,
    departure: !arrival,
    network: offline ? '' : board.saved.ssid,
    ip: offline ? '192.168.4.1' : arrival ? '192.168.0.43' : '192.168.0.42',
    apName: `${device}-setup`,
    restartNeeded: restartNeeded(board),
    debounceMs: Number(board.inUse.beam_debounce_ms),
    cuts: [[412, true], [38, false], [365, true], [527, true], [21, false]]
      .map(([ms, counted]) => ({ ms, counted })),
    signal: { dbm: -87, ageS: 8 },
    events: arrival ? events.filter(e => !/trip|rfid/.test(e)) : events,
  }
  if (arrival) return body

  const absences = [
    ['2026-12-19 09:12:00', '2026-12-19 09:31:04', '19 min 4 s', 'sem Wi-Fi'],
    ['2026-12-18 15:40:00', '2026-12-18 15:52:10', '12 min 10 s', 'sem resposta da API'],
  ]
  if (offline) absences.unshift(['2026-12-19 14:26:00', 'em andamento', '6 min 12 s', 'sem Wi-Fi'])
  return {
    ...body,
    time: '2026-12-19T14:32:00-03:00',
    queue: offline ? 3 : 0,
    tagged: 42,
    untagged: 3,
    lastTripMs: 31400,
    reader: true,
    tags: [
      ['E28011700000020F1A2B3C4D', 4],
      ['E28011700000020F1A2B3C91', 6],
      ['E28011700000020F1A2B4D07', 312],
    ].map(([epc, ageS]) => ({ epc, ageS })),
    absences: absences.map(([start, end, duration, reason]) =>
      ({ start, end, duration, reason, open: end === 'em andamento' })),
  }
}

function restartNeeded({ saved, inUse, passwordsChanged }) {
  return passwordsChanged ||
    Object.keys(saved).some(name => name !== 'ssid' && saved[name] !== inUse[name])
}

// { field } com o primeiro campo recusado, ou { commit } que grava quando tudo passa.
function check(board, path, form) {
  if (path === '/api/wifi') {
    const ssid = form.get('ssid') ?? ''
    const password = form.get('password') ?? ''
    if (!length(ssid, 1, 32)) return { field: 'ssid' }
    if (password !== '' && !length(password, 8, 63)) return { field: 'password' }
    return { commit: () => { board.saved.ssid = ssid } }
  }
  const names = Object.keys(validParam).filter(name =>
    form.has(name) && !(board.state.arrival && READER_FIELDS.includes(name)))
  const field = names.find(name => !validParam[name](form.get(name)))
  if (field) return { field }
  return {
    commit: () => {
      for (const name of names) {
        if (!PASSWORDS.includes(name)) board.saved[name] = form.get(name)
        else if (form.get(name) !== '') {
          board.passwordsChanged = true
          if (name === 'portal_password') board.savedPassword = form.get(name)
        }
      }
    },
  }
}

export function createBoard(initial = {}) {
  const board = { session: null }

  function reset(state) {
    board.state = { arrival: false, offline: false, down: false, failSave: false, ...state }
    board.saved = defaultValues(board.state.arrival)
    board.inUse = { ...board.saved }
    board.password = board.savedPassword = LOGIN.password
    board.passwordsChanged = false
    board.session = null
  }
  reset(initial)

  function setState(changes) {
    if ('arrival' in changes && changes.arrival !== board.state.arrival) {
      reset({ ...board.state, ...changes })
    } else {
      Object.assign(board.state, changes)
    }
  }

  function reboot() {
    board.inUse = { ...board.saved }
    board.password = board.savedPassword
    board.passwordsChanged = false
    board.session = null
  }

  async function handle(req, res) {
    const path = new URL(req.url, 'http://board').pathname
    const route = `${req.method} ${path}`
    let text = ''
    for await (const chunk of req) text += chunk

    const send = (code, body = {}, headers = {}) => {
      res.writeHead(code, { 'Content-Type': 'application/json', ...headers })
      res.end(JSON.stringify(body))
    }

    if (route === 'POST /__mock') {
      setState(JSON.parse(text))
      return send(200, board.state)
    }
    if (route === 'GET /') {
      const page = await readFile(PAGE).catch(() => '<!DOCTYPE html><title>placa simulada</title>')
      res.writeHead(200, { 'Content-Type': 'text/html; charset=utf-8' })
      return res.end(page)
    }
    // fora do ar: a conexão cai sem resposta
    if (board.state.down) return req.socket.destroy()

    const form = new URLSearchParams(text)
    const denied = () => send(401, { device: board.inUse.device_id })
    if (route === 'POST /api/login') {
      if (form.get('user') !== board.inUse.portal_user || form.get('password') !== board.password) {
        return denied()
      }
      board.session = randomBytes(16).toString('hex')
      return send(200, {}, {
        'Set-Cookie': `session=${board.session}; Path=/; HttpOnly; SameSite=Strict`,
      })
    }
    const known = ['GET /api/status', 'GET /api/config', 'POST /api/logout', 'POST /api/wifi',
      'POST /api/params', 'POST /api/reboot']
    if (!known.includes(route)) return send(404)

    const token = /(?:^|;)\s*session=([^;]*)/.exec(req.headers.cookie ?? '')?.[1]
    if (!board.session || token !== board.session) return denied()

    switch (route) {
      case 'GET /api/status':
        return send(200, status(board))
      case 'GET /api/config':
        return send(200, { restartNeeded: restartNeeded(board), values: board.saved })
      case 'POST /api/logout':
        board.session = null
        return send(200)
      case 'POST /api/reboot':
        send(200)
        return reboot()
      default: {
        const result = check(board, path, form)
        if (result.field) return send(400, { field: result.field })
        if (board.state.failSave) return send(500)
        result.commit()
        return send(200)
      }
    }
  }

  return { server: createServer(handle), setState }
}

if (import.meta.url === pathToFileURL(process.argv[1] ?? '').href) {
  const args = process.argv.slice(2)
  const port = Number(args[args.indexOf('--port') + 1]) || 4173
  const { server } = createBoard({
    arrival: args.includes('--arrival'),
    offline: args.includes('--offline'),
    down: args.includes('--down'),
    failSave: args.includes('--fail-save'),
  })
  server.listen(port, '127.0.0.1', () => console.log(`placa simulada em http://127.0.0.1:${port}`))
}
