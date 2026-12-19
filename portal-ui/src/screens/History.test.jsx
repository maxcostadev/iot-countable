import { cleanup, render, screen } from '@testing-library/preact'
import { afterEach, describe, expect, it } from 'vitest'
import { History } from './History.jsx'

afterEach(cleanup)

const absence = (start, end, duration, reason) =>
  ({ start, end, duration, reason, open: end === 'em andamento' })

const STATUS = {
  departure: true,
  absences: [
    absence('2026-12-19 14:26:00', 'em andamento', '6 min 12 s', 'sem Wi-Fi'),
    absence('sem hora', 'sem hora', '12 min 10 s', 'sem resposta da API'),
    absence('2026-12-18 09:12:00', '2026-12-18 09:31:04', '19 min 4 s', 'API respondeu 500'),
  ],
  events: ['trip stored', 'something new'],
}

const show = changes => render(<History status={{ ...STATUS, ...changes }} />)
const titles = () => [...document.querySelectorAll('.card h2')].map(e => e.textContent)
const texts = selector => [...document.querySelectorAll(selector)].map(e => e.textContent)

describe('History', () => {
  it('ui35 shows the absences and the events', () => {
    show({})
    expect(screen.getByRole('heading', { level: 1 }).textContent).toBe('Histórico')
    expect(titles()).toEqual(['Ausências', 'Eventos'])
    expect(texts('.card>small')).toEqual(
      ['Períodos sem contato com a API', 'Os mais recentes, até 20'])
  })

  it('ui36 keeps the HB texts', () => {
    show({})
    expect(texts('.gap li')).toEqual([
      'sem Wi-FiInício19/12 14:26Fimem andamentoDuração6 min 12 s',
      'sem resposta da APIIníciosem horaFimsem horaDuração12 min 10 s',
      'API respondeu 500Início18/12 09:12Fim18/12 09:31Duração19 min 4 s',
    ])
    expect(texts('.live')).toEqual(['em andamento'])
    cleanup()
    show({ absences: [] })
    expect(screen.getByText('Nenhuma ausência registrada')).toBeTruthy()
  })

  it('ui37 shows the phrase beside a known message only', () => {
    show({ absences: [] })
    const rows = [...document.querySelectorAll('.card')[1].querySelectorAll('li')]
    expect(rows.map(row => [...row.children].map(e => e.textContent))).toEqual(
      [['Viagem guardada', 'trip stored'], ['something new']])
  })

  it('ui38 the arrival shows only events', () => {
    render(<History status={{ departure: false, events: ['beam'] }} />)
    expect(titles()).toEqual(['Eventos'])
    expect(screen.queryByText('Nenhuma ausência registrada')).toBeNull()
  })

  it('ui46 board text is never markup', () => {
    const hostile = '<img src=x onerror="a()"> & \'b\''
    show({ events: [hostile], absences: [absence(hostile, hostile, hostile, hostile)] })
    expect(document.querySelector('img')).toBeNull()
    expect(texts('.epc')).toEqual([hostile])
    expect(texts('.gap strong')).toEqual([hostile])
    expect(texts('.gap dd')).toEqual([hostile, hostile, hostile])
  })
})
