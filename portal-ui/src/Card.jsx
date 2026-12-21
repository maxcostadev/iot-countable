// Os cartões de número das abas Início e Medições.
import { age, NO_MEASURE } from './format.js'

export function Card({ title, class: extra, children }) {
  return (
    <section class={extra ? `card ${extra}` : 'card'}>
      <h2>{title}</h2>
      {children}
    </section>
  )
}

// Sem valor, `sem medição` no lugar do número (CAL-06).
export function Num({ value, unit }) {
  if (value == null) return <p class="num text">{NO_MEASURE}</p>
  return <p class="num">{value}{unit && <span>{unit}</span>}</p>
}

export function SignalCard({ signal, class: extra }) {
  return (
    <Card title="Sinal do rádio" class={extra}>
      <Num value={signal?.dbm} unit="dBm" />
      {signal && <small>Última mensagem {age(signal.ageS)}</small>}
    </Card>
  )
}
