import { act, cleanup, render } from '@testing-library/preact'
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest'
import { useStatus } from './useStatus.js'

let answers // uma função por busca: devolve a resposta ou lança
let calls

const ok = queue => () => new Response(JSON.stringify({ queue }), { status: 200 })
const lost = () => { throw new TypeError('fetch failed') }

beforeEach(() => {
  vi.useFakeTimers()
  calls = 0
  answers = []
  vi.stubGlobal('fetch', async () => (answers[calls++] ?? ok(0))())
})

afterEach(() => {
  cleanup()
  show('visible')
  vi.unstubAllGlobals()
  vi.useRealTimers()
})

function show(state) {
  Object.defineProperty(document, 'visibilityState', { value: state, configurable: true })
  document.dispatchEvent(new Event('visibilitychange'))
}

const wait = ms => act(() => vi.advanceTimersByTimeAsync(ms))

function mount(onDenied = () => {}) {
  function Probe({ enabled }) {
    const { data, stale } = useStatus(enabled, onDenied)
    return <p>{data ? `fila ${data.queue}` : 'sem dados'}{stale ? ' aviso' : ''}</p>
  }
  const view = render(<Probe enabled />)
  return {
    text: () => view.container.textContent,
    disable: () => act(() => view.rerender(<Probe enabled={false} />)),
  }
}

describe('useStatus', () => {
  it('ui15 polls every 2000 ms while visible', async () => {
    answers = [ok(1), ok(2), ok(3)]
    const screen = mount()
    await wait(0)
    expect([calls, screen.text()]).toEqual([1, 'fila 1'])
    await wait(1999)
    expect([calls, screen.text()]).toEqual([1, 'fila 1'])
    await wait(1)
    expect([calls, screen.text()]).toEqual([2, 'fila 2'])
    await wait(2000)
    expect([calls, screen.text()]).toEqual([3, 'fila 3'])
  })

  it('ui16 does not poll while hidden', async () => {
    const screen = mount()
    await wait(0)
    await act(() => show('hidden'))
    await wait(60000)
    expect(calls).toBe(1)
    answers[1] = ok(7)
    await act(() => show('visible'))
    await wait(0)
    expect([calls, screen.text()]).toEqual([2, 'fila 7'])
    await wait(2000)
    expect(calls).toBe(3)
  })

  it('ui17 the third failure in a row raises the notice', async () => {
    answers = [ok(5), lost, lost, ok(5), lost, lost, lost]
    const screen = mount()
    await wait(4000)
    expect(screen.text()).toBe('fila 5') // duas falhas não avisam
    await wait(6000)
    expect([calls, screen.text()]).toEqual([6, 'fila 5']) // a resposta zerou a contagem
    await wait(2000)
    expect(screen.text()).toBe('fila 5 aviso') // mantém os dados
  })

  it('ui18 one answer clears the notice', async () => {
    answers = [ok(5), lost, lost, lost, ok(6)]
    const screen = mount()
    await wait(6000)
    expect(screen.text()).toBe('fila 5 aviso')
    await wait(2000)
    expect(screen.text()).toBe('fila 6')
  })

  it('does not stack requests on a slow board', async () => {
    vi.stubGlobal('fetch', (path, { signal }) => new Promise((resolve, reject) => {
      calls++
      signal.addEventListener('abort', () => reject(new DOMException('aborted', 'AbortError')))
    }))
    mount()
    await wait(3999)
    expect(calls).toBe(1)
  })

  it('ui08 a 401 drops the data and reports the board name', async () => {
    answers = [ok(5), () => new Response('{"device":"partida-01"}', { status: 401 })]
    const onDenied = vi.fn()
    const screen = mount(onDenied)
    await wait(2000)
    expect(screen.text()).toBe('sem dados')
    expect(onDenied).toHaveBeenCalledWith('partida-01')
  })

  it('stops polling and drops the data when disabled', async () => {
    const screen = mount()
    await wait(0)
    await screen.disable()
    await wait(10000)
    expect([calls, screen.text()]).toEqual([1, 'sem dados'])
  })
})
