// @vitest-environment node
import { readdirSync, readFileSync } from 'node:fs'
import { join } from 'node:path'
import { describe, expect, it } from 'vitest'
import { phrase } from './events.js'

const FIRMWARE = join(import.meta.dirname, '../../firmware')

const sources = ['departure-ta7670e', 'arrival-devkit'].flatMap(board =>
  ['src', 'lib'].flatMap(folder => readdirSync(join(FIRMWARE, board, folder), { recursive: true })
    .filter(name => name.endsWith('.cpp'))
    .map(name => readFileSync(join(FIRMWARE, board, folder, name), 'utf8'))))

// Toda mensagem que o firmware entrega a `log()`: os textos do argumento ou, quando ele é
// a variável `line`, o formato montado com snprintf.
function firmwareMessages() {
  const messages = new Set()
  const unread = []
  for (const source of sources) {
    for (const [, argument] of source.matchAll(/(?:\.|->)log\(([^;]*)\);/g)) {
      const literals = [...argument.replace(/strstr\([^)]*\)/, '').matchAll(/"([^"]*)"/g)]
      for (const [, text] of literals) messages.add(text)
      if (literals.length === 0 && !['line', 'message'].includes(argument)) unread.push(argument)
    }
    for (const [, format] of source.matchAll(/snprintf\(line, sizeof\(line\), "([^"]*)"/g)) {
      messages.add(format.replace('%s', 'power on').replace('%lu', '7'))
    }
  }
  return { messages: [...messages], unread }
}

describe('events', () => {
  it('ui37 every firmware message has a phrase', () => {
    const { messages, unread } = firmwareMessages()
    expect(unread).toEqual([])
    expect(messages).toEqual(expect.arrayContaining([
      'beam', 'net: trip', 'net: heartbeat', 'wifi: ap on', 'wifi: ap failed',
      'boot: reason=power on', 'boot: bootId=7', 'portal: config reset by BOOT',
    ]))
    expect(messages.filter(message => !phrase(message))).toEqual([])
  })

  it('ui37 keeps the phrases of the prototype', () => {
    expect([phrase('trip stored'), phrase('lora rx ARRIVED'), phrase('boot: reason=brownout')])
      .toEqual(['Viagem guardada', 'Chegada avisou o corte', 'Placa ligada'])
  })

  it('ui37 has no phrase for an unknown message', () => {
    expect([phrase('something new'), phrase('toString'), phrase('beam ')]).toEqual(['', '', ''])
  })
})
