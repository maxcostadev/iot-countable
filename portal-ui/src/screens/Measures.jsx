import { Card, Num, SignalCard } from '../Card.jsx'
import { age, decimal, NO_MEASURE } from '../format.js'

export function Measures({ status }) {
  const { departure, lastTripMs, reader, signal, cuts, tags, debounceMs } = status
  return (
    <>
      <h1>Medições</h1>
      <div class="grid">
        {departure && (
          <>
            <Card title="Última viagem">
              <Num value={lastTripMs == null ? null : decimal(lastTripMs)} unit="s" />
            </Card>
            <Card title="Leitor">
              <p class="num text">{reader ? 'respondendo' : 'sem resposta'}</p>
            </Card>
          </>
        )}
        <SignalCard signal={signal} class="wide half" />
        <Card title="Cortes do feixe" class="wide half">
          <small>Do mais recente para o mais antigo. Menos de {debounceMs} ms não conta.</small>
          <Cuts cuts={cuts} />
        </Card>
        {departure && (
          <Card title="Tags lidas" class="wide half">
            <Tags tags={tags} />
          </Card>
        )}
      </div>
    </>
  )
}

// a barra de cada corte é proporcional ao maior da lista
function Cuts({ cuts }) {
  if (cuts.length === 0) return <p>{NO_MEASURE}</p>
  const longest = Math.max(...cuts.map(cut => cut.ms), 1)
  return (
    <ul class="rows cuts">
      {cuts.map(({ ms, counted }, index) => (
        <li key={index} class={counted ? 'cut' : 'cut no'}>
          <span>{ms} ms</span>
          <i style={{ width: `${(ms / longest) * 100}%` }} />
          <b>{counted ? 'contou' : 'não contou'}</b>
        </li>
      ))}
    </ul>
  )
}

function Tags({ tags }) {
  if (tags.length === 0) return <p>{NO_MEASURE}</p>
  return (
    <ul class="rows">
      {tags.map(tag => (
        <li key={tag.epc}>
          <span class="epc">{tag.epc}</span>
          <small>{age(tag.ageS)}</small>
        </li>
      ))}
    </ul>
  )
}
