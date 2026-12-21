// Moldura do portal: cabeçalho, abas, aviso de placa sem resposta e a troca de telas.
import { useState } from 'preact/hooks'
import { logout } from './api.js'
import { Icon, Note } from './Icon.jsx'
import { History } from './screens/History.jsx'
import { Home } from './screens/Home.jsx'
import { Login } from './screens/Login.jsx'
import { Measures } from './screens/Measures.jsx'
import { Settings } from './screens/Settings.jsx'
import { useStatus } from './useStatus.js'

const TABS = [
  ['inicio', 'Início', 'M3 11l9-7 9 7v9h-6v-6H9v6H3z'],
  ['medicoes', 'Medições', 'M3 17l5-6 4 4 5-8 4 5M3 21h18'],
  ['configuracoes', 'Configurações', 'M4 7h9M19 7h1M4 17h1M11 17h9M16 4v6M8 14v6'],
  ['historico', 'Histórico', 'M12 7v5l3 2M3 12a9 9 0 1 0 3-6.7M3 4v4h4'],
]

const SCREENS = {
  inicio: Home,
  medicoes: Measures,
  configuracoes: Settings,
  historico: History,
}

export function App() {
  const [out, setOut] = useState(false)
  const [device, setDevice] = useState('')
  const [tab, setTab] = useState('inicio')
  // qualquer 401, da busca ou de um salvamento, volta ao login
  const denied = name => {
    setDevice(name)
    setOut(true)
  }
  const { data, stale } = useStatus(!out, denied)

  if (out) {
    return <Login device={device} onLogin={() => { setTab('inicio'); setOut(false) }} />
  }

  function open(id) {
    setTab(id)
    document.documentElement.scrollTop = 0
  }

  // sem resposta, o acesso continua aberto na placa: a tela fica onde está
  async function leave() {
    const result = await logout()
    if (result.type !== 'ok' && result.type !== 'denied') return
    setDevice(data?.device ?? device)
    setOut(true)
  }

  const Screen = SCREENS[tab]
  return (
    <div id="app">
      <header id="top">
        <div class="brand">
          <Icon d="M2 5l20 5M11 7.5v4M7 12h8l-1.5 6h-5z" />
          <span>{data?.device ?? device}</span>
        </div>
        <button id="out" type="button" onClick={leave}>
          <Icon d="M10 4H5v16h5M15 8l4 4-4 4M19 12H9" />Sair
        </button>
      </header>
      <nav aria-label="Seções">
        {TABS.map(([id, name, icon]) => (
          <button key={id} type="button" aria-current={tab === id ? 'page' : undefined}
            onClick={() => open(id)}>
            <Icon d={icon} />{name}
          </button>
        ))}
      </nav>
      <main>
        {stale && (
          <Note role="alert" title="A placa não está respondendo">
            Os dados abaixo são de antes. Tentando de novo.
          </Note>
        )}
        {data ? <Screen status={data} onDenied={denied} /> : <p class="soft" role="status">Carregando</p>}
      </main>
    </div>
  )
}
