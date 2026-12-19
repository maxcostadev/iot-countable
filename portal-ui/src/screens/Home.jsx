import { Card, Num, SignalCard } from '../Card.jsx'
import { clock, decimal, hourOf } from '../format.js'
import { Note } from '../Icon.jsx'
import { Scene } from '../Scene.jsx'

const queueText = queue =>
  queue === 0 ? 'tudo enviado' :
  queue === 1 ? 'viagem aguardando envio' : 'viagens aguardando envio'

export function Home({ status }) {
  const { departure, network, ip, apName, signal } = status
  const open = departure && status.absences.find(absence => absence.open)
  return (
    <>
      <section class="hero">
        <Scene />
        <div>
          <h1>{network ? 'Conectada' : 'Sem conexão'}</h1>
          <p>{network ? `Rede ${network}` : `Rede própria ${apName}`}</p>
          <p>{departure ? `${ip}, ${clock(status.time)}` : ip}</p>
        </div>
      </section>
      {open && (
        <Note title="Sem contato com a API">
          Desde {hourOf(open.start)}, {open.reason}. As viagens ficam guardadas na placa.
        </Note>
      )}
      <div class="grid">
        {departure ? <DepartureCards status={status} /> : (
          <>
            <SignalCard signal={signal} class="half" />
            <LastCut cut={status.cuts[0]} />
          </>
        )}
      </div>
    </>
  )
}

function DepartureCards({ status }) {
  const { queue, lastTripMs, tagged, untagged, reader, signal } = status
  return (
    <>
      <Card title="Na fila">
        <Num value={queue} />
        <small>{queueText(queue)}</small>
      </Card>
      <Card title="Última viagem">
        <Num value={lastTripMs == null ? null : decimal(lastTripMs)} unit="s" />
        <small>da saída à chegada</small>
      </Card>
      <Card title="Com tag">
        <Num value={tagged} />
        <small>viagens desde que ligou</small>
      </Card>
      <Card title="Sem tag">
        <Num value={untagged} />
        <small>viagens desde que ligou</small>
      </Card>
      <Card title="Leitor de capacetes" class="half">
        <p class="num text">{reader ? 'respondendo' : 'sem resposta'}</p>
      </Card>
      <SignalCard signal={signal} class="half" />
    </>
  )
}

function LastCut({ cut }) {
  return (
    <Card title="Último corte do feixe" class="half">
      <Num value={cut?.ms} unit="ms" />
      {cut && <small>{cut.counted ? 'contou' : 'não contou'}</small>}
    </Card>
  )
}
