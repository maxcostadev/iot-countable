import { afterEach, describe, expect, it, vi } from 'vitest'
import * as api from './api.js'

afterEach(() => {
  vi.unstubAllGlobals()
  vi.useRealTimers()
})

function answer(status, body) {
  const fetch = vi.fn(async () => new Response(JSON.stringify(body), { status }))
  vi.stubGlobal('fetch', fetch)
  return fetch
}

// uma placa que aceita a conexão e nunca responde
function silent() {
  vi.stubGlobal('fetch', (path, { signal }) => new Promise((resolve, reject) => {
    signal.addEventListener('abort', () => reject(new DOMException('aborted', 'AbortError')))
  }))
}

describe('api', () => {
  it.each([
    ['getStatus', [], 'GET', '/api/status', null],
    ['getConfig', [], 'GET', '/api/config', null],
    ['login', ['admin', 'a&b =c'], 'POST', '/api/login', { user: 'admin', password: 'a&b =c' }],
    ['logout', [], 'POST', '/api/logout', null],
    ['saveWifi', [{ ssid: 'rede', password: '' }], 'POST', '/api/wifi',
      { ssid: 'rede', password: '' }],
    ['saveParams', [{ beam_debounce_ms: '80' }], 'POST', '/api/params',
      { beam_debounce_ms: '80' }],
    ['reboot', [], 'POST', '/api/reboot', null],
  ])('%s sends the request of the contract', async (name, args, method, path, form) => {
    const fetch = answer(200, {})
    await api[name](...args)
    const [url, options] = fetch.mock.calls[0]
    expect([url, options.method]).toEqual([path, method])
    if (form) {
      expect(options.body).toBeInstanceOf(URLSearchParams)
      expect(Object.fromEntries(options.body)).toEqual(form)
    } else {
      expect(options.body).toBeUndefined()
    }
  })

  it('names a successful answer and keeps its data', async () => {
    answer(200, { device: 'partida-01', queue: 3 })
    expect(await api.getStatus())
      .toEqual({ type: 'ok', data: { device: 'partida-01', queue: 3 } })
  })

  it('ui08 names a 401 as no access, with the board name', async () => {
    answer(401, { device: 'chegada-01' })
    expect(await api.getStatus()).toEqual({ type: 'denied', device: 'chegada-01' })
  })

  it('ui24 names a 400 as a rejected field', async () => {
    answer(400, { field: 'group_window_ms' })
    expect(await api.saveParams({ group_window_ms: '1' }))
      .toEqual({ type: 'rejected', field: 'group_window_ms' })
  })

  it('ui25 names a 500 as a store failure', async () => {
    answer(500, {})
    expect(await api.saveWifi({ ssid: 'rede' })).toEqual({ type: 'saveFailed' })
  })

  it('ui26 names a lost connection as no answer', async () => {
    vi.stubGlobal('fetch', async () => { throw new TypeError('fetch failed') })
    expect(await api.saveParams({})).toEqual({ type: 'noAnswer' })
  })

  it('ui26 gives up on a silent board after 4 s', async () => {
    vi.useFakeTimers()
    silent()
    let result
    api.saveParams({}).then(r => { result = r })
    await vi.advanceTimersByTimeAsync(3999)
    expect(result).toBeUndefined()
    await vi.advanceTimersByTimeAsync(1)
    expect(result).toEqual({ type: 'noAnswer' })
  })

  it('treats an answer outside the contract as no answer', async () => {
    answer(404, {})
    expect(await api.getStatus()).toEqual({ type: 'noAnswer' })
    vi.stubGlobal('fetch', async () => new Response('<html>', { status: 200 }))
    expect(await api.getStatus()).toEqual({ type: 'noAnswer' })
  })
})
