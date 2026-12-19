// Busca o status da placa a cada 2 s, só com a página visível.
import { useEffect, useRef, useState } from 'preact/hooks'
import { getStatus } from './api.js'

export const POLL_MS = 2000
export const FAILURES_TO_NOTICE = 3

const EMPTY = { data: null, stale: false }

// Com `enabled` falso não busca e descarta os dados. `onDenied(device)` avisa o 401.
export function useStatus(enabled, onDenied) {
  const [state, setState] = useState(EMPTY)
  const denied = useRef(onDenied)
  denied.current = onDenied

  useEffect(() => {
    if (!enabled) return
    let over = false
    let busy = false
    let failures = 0
    let timer

    async function poll() {
      // uma placa lenta não acumula requests: a próxima volta tenta de novo
      if (busy) return
      busy = true
      const result = await getStatus()
      busy = false
      if (over) return
      if (result.type === 'ok') {
        failures = 0
        setState({ data: result.data, stale: false })
      } else if (result.type === 'denied') {
        setState(EMPTY)
        denied.current(result.device)
      } else if (++failures >= FAILURES_TO_NOTICE) {
        setState(old => ({ ...old, stale: true }))
      }
    }

    function follow() {
      clearInterval(timer)
      if (document.visibilityState === 'hidden') return
      poll()
      timer = setInterval(poll, POLL_MS)
    }

    document.addEventListener('visibilitychange', follow)
    follow()
    return () => {
      over = true
      clearInterval(timer)
      document.removeEventListener('visibilitychange', follow)
      setState(EMPTY)
    }
  }, [enabled])

  return state
}
