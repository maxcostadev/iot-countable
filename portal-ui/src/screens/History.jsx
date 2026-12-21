// Aba Histórico: as ausências (só na partida) e os eventos.
import { Card } from '../Card.jsx'
import { phrase } from '../events.js'
import { dayTime } from '../format.js'

export function History({ status }) {
  const { departure, absences, events } = status
  return (
    <>
      <h1>Histórico</h1>
      <div class="grid">
        {departure && (
          <Card title="Ausências" class="wide half">
            <small>Períodos sem contato com a API</small>
            <Absences absences={absences} />
          </Card>
        )}
        <Card title="Eventos" class="wide half">
          <small>Os mais recentes, até 20</small>
          <Events events={events} />
        </Card>
      </div>
    </>
  )
}

function Absences({ absences }) {
  if (absences.length === 0) return <p>Nenhuma ausência registrada</p>
  return (
    <ul class="rows gap">
      {absences.map(({ start, end, duration, reason, open }, index) => (
        <li key={index}>
          <strong>{reason}</strong>
          <dl>
            <div><dt>Início</dt><dd>{dayTime(start)}</dd></div>
            <div><dt>Fim</dt><dd class={open ? 'live' : undefined}>{dayTime(end)}</dd></div>
            <div><dt>Duração</dt><dd>{duration}</dd></div>
          </dl>
        </li>
      ))}
    </ul>
  )
}

// a frase em português e a mensagem original, que é a que o README explica
function Events({ events }) {
  return (
    <ul class="rows">
      {events.map((message, index) => {
        const text = phrase(message)
        return (
          <li key={index}>
            {text && <span>{text}</span>}
            <small class="epc">{message}</small>
          </li>
        )
      })}
    </ul>
  )
}
