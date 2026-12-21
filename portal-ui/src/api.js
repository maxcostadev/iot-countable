// Requests à placa. Toda resposta vira um resultado nomeado:
//   { type: 'ok', data }        deu certo
//   { type: 'denied', device }  sem acesso ou login errado (401)
//   { type: 'rejected', field } a placa recusou um campo (400)
//   { type: 'saveFailed' }      a placa não conseguiu gravar (500)
//   { type: 'noAnswer' }        sem resposta em 4 s, ou uma resposta fora do contrato

export const TIMEOUT_MS = 4000

async function request(method, path, form) {
  const abort = new AbortController()
  const timer = setTimeout(() => abort.abort(), TIMEOUT_MS)
  try {
    const res = await fetch(path, {
      method,
      body: form && new URLSearchParams(form),
      signal: abort.signal,
    })
    const data = await res.json()
    switch (res.status) {
      case 200: return { type: 'ok', data }
      case 401: return { type: 'denied', device: data.device }
      case 400: return { type: 'rejected', field: data.field }
      case 500: return { type: 'saveFailed' }
      default: return { type: 'noAnswer' }
    }
  } catch {
    return { type: 'noAnswer' }
  } finally {
    clearTimeout(timer)
  }
}

export const login = (user, password) => request('POST', '/api/login', { user, password })
export const logout = () => request('POST', '/api/logout')
export const getStatus = () => request('GET', '/api/status')
export const getConfig = () => request('GET', '/api/config')
export const saveWifi = form => request('POST', '/api/wifi', form)
export const saveParams = form => request('POST', '/api/params', form)
export const reboot = () => request('POST', '/api/reboot')
