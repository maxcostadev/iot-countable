import { describe, expect, it } from 'vitest'
import { age, clock, dayTime, hourOf, seconds } from './format.js'

describe('format', () => {
  it.each([
    [31400, '31,4 s'], [31449, '31,4 s'], [31450, '31,5 s'], [950, '1,0 s'], [0, '0,0 s'],
  ])('ui20 writes a trip of %i ms as %s', (ms, text) => {
    expect(seconds(ms)).toBe(text)
  })

  it('ui20 writes sem medição without a trip', () => {
    expect(seconds(null)).toBe('sem medição')
  })

  it('ui20 writes the age in seconds', () => {
    expect([age(3), age(312)]).toEqual(['há 3 s', 'há 312 s'])
  })

  it('ui13 takes the hour from the board time, or sem hora', () => {
    expect([clock('2026-12-19T14:32:00-03:00'), clock('')]).toEqual(['14:32', 'sem hora'])
  })

  it('ui36 writes day and hour, keeping sem hora and em andamento', () => {
    expect(dayTime('2026-12-19 09:31:04')).toBe('19/12 09:31')
    expect(dayTime('sem hora')).toBe('sem hora')
    expect(dayTime('em andamento')).toBe('em andamento')
  })

  it('ui36 keeps only the hour for the open absence', () => {
    expect([hourOf('2026-12-19 14:26:00'), hourOf('sem hora')]).toEqual(['14:26', 'sem hora'])
  })
})
