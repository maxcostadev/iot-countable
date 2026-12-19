// Aba Configurações: a rede do local e os ajustes. As faixas são conferidas só pela placa.
import { useEffect, useRef, useState } from 'preact/hooks'
import { getConfig, saveParams, saveWifi } from '../api.js'
import { Note } from '../Icon.jsx'
import { PasswordInput } from '../PasswordInput.jsx'
import { Restart } from './Restart.jsx'

const REJECTED = 'Nada foi salvo. Confira o campo marcado'
const STORE_FAILED = 'Falha ao gravar. Nada foi salvo'
const SILENT = 'A placa não respondeu. Confira se o ajuste foi salvo'
const TOAST_MS = 3500
const KEEP = 'De 8 a 63 caracteres. Em branco, mantém a atual'

// [nome, rótulo, ajuda, unidade]; a unidade 'pw' é uma senha
const GROUPS = [
  ['Contagem', [
    ['device_id', 'Nome da placa', 'De 1 a 24 letras minúsculas, números ou hífen'],
    ['network_id', 'Código do par de placas', 'De 1 a 65535, igual na partida e na chegada'],
    ['trip_timeout_ms', 'Tempo máximo da viagem', 'De 5000 a 600000 ms', 'ms'],
    ['group_window_ms', 'Janela de agrupamento',
      'Cortes nesse intervalo são o mesmo lançamento. De 500 a 10000 ms', 'ms'],
    ['beam_debounce_ms', 'Menor corte que conta', 'De 5 a 500 ms', 'ms'],
  ]],
  ['Leitor de capacetes', [
    ['rfid_tx_power_dbm', 'Potência do leitor', 'De 15 a 26 dBm', 'dBm'],
    ['rfid_window_ms', 'Janela das tags',
      'Tempo antes e depois do corte. De 500 a 5000 ms', 'ms'],
  ]],
  ['Acesso', [
    ['portal_user', 'Usuário do portal'],
    ['portal_password', 'Nova senha do portal', KEEP, 'pw'],
    ['ap_password', 'Nova senha da rede própria', KEEP, 'pw'],
  ]],
]
const NOT_NUMBERS = ['device_id', 'portal_user']

export function Settings({ status, onDenied }) {
  const { departure, restartNeeded } = status
  const [values, setValues] = useState()
  const [rejected, setRejected] = useState()
  const [message, setMessage] = useState()
  const [asking, setAsking] = useState(false)
  const loading = useRef(false)

  // os valores são lidos uma vez: a atualização automática não troca o que está sendo digitado
  useEffect(() => {
    if (values || loading.current) return
    loading.current = true
    getConfig().then(result => {
      loading.current = false
      if (result.type === 'ok') setValues(result.data.values)
      else if (result.type === 'denied') onDenied(result.device)
    })
  }, [status])

  useEffect(() => {
    if (!message) return
    const timer = setTimeout(() => setMessage(), TOAST_MS)
    return () => clearTimeout(timer)
  }, [message])

  useEffect(() => {
    if (rejected) document.getElementById(rejected)?.focus()
  }, [rejected])

  const groups = GROUPS.filter(([name]) => departure || name !== 'Leitor de capacetes')

  function type(name) {
    return event => {
      const { value } = event.currentTarget
      setValues(old => ({ ...old, [name]: value }))
    }
  }

  // `ids` traduz o nome recusado pela placa para o campo da tela
  async function save(event, send, form, saved, ids = {}) {
    event.preventDefault()
    setRejected()
    setMessage()
    const result = await send(form)
    if (result.type === 'ok') {
      setMessage({ text: saved })
      return true
    }
    if (result.type === 'denied') onDenied(result.device)
    else if (result.type === 'rejected') {
      setRejected(ids[result.field] ?? result.field)
      setMessage({ text: REJECTED })
    } else setMessage({ text: result.type === 'saveFailed' ? STORE_FAILED : SILENT })
    return false
  }

  const forget = (...names) =>
    setValues(old => ({ ...old, ...Object.fromEntries(names.map(name => [name, ''])) }))

  async function connect(event) {
    const form = { ssid: values.ssid ?? '', password: values.wifi_password ?? '' }
    const ids = { password: 'wifi_password' }
    if (await save(event, saveWifi, form, 'Rede salva. Conectando', ids)) forget('wifi_password')
  }

  async function store(event) {
    const names = groups.flatMap(([, fields]) => fields.map(([name]) => name))
    const form = Object.fromEntries(names.map(name => [name, values[name] ?? '']))
    if (await save(event, saveParams, form, 'Ajustes salvos')) {
      forget('portal_password', 'ap_password')
      document.documentElement.scrollTop = 0
    }
  }

  const field = ([name, label, help, unit]) => {
    const error = rejected === name
    const common = { id: name, name, value: values[name] ?? '', onInput: type(name) }
    if (unit === 'pw') {
      return (
        <PasswordInput key={name} {...common} label={label} help={help}
          error={error ? help : undefined} autocomplete="new-password" />
      )
    }
    const input = (
      <input {...common} autocapitalize="off" aria-invalid={error ? 'true' : undefined}
        aria-describedby={help ? `${name}-help` : undefined}
        inputmode={NOT_NUMBERS.includes(name) || name === 'ssid' ? undefined : 'numeric'} />
    )
    return (
      <div key={name} class={error ? 'field err' : 'field'}>
        <label for={name}>{label}</label>
        {unit ? <span class="unit">{input}<span>{unit}</span></span> : input}
        {help && <small id={`${name}-help`} role={error ? 'alert' : undefined}>{help}</small>}
      </div>
    )
  }

  return (
    <>
      <h1>Configurações</h1>
      {/* o lugar do aviso existe mesmo vazio, como nas fotos */}
      <div>
        {restartNeeded && (
          <Note title="Falta reiniciar"
            action={<button type="button" onClick={() => setAsking(true)}>Reiniciar</button>}>
            Os ajustes salvos ainda não estão em uso.
          </Note>
        )}
      </div>
      {!values ? <p class="soft" role="status">Carregando</p> : (
        <>
          <form class="card" noValidate onSubmit={connect}>
            <h2>Rede Wi-Fi do local</h2>
            <div class="fields">
              {field(['ssid', 'Nome da rede'])}
              {field(['wifi_password', 'Senha da rede', 'Em branco, mantém a atual', 'pw'])}
            </div>
            <button class="go">Salvar e conectar</button>
          </form>
          <form noValidate onSubmit={store}>
            {groups.map(([group, fields]) => (
              <section key={group} class="card">
                <h2>{group}</h2>
                <div class="fields">{fields.map(field)}</div>
              </section>
            ))}
            <button class="go">Salvar ajustes</button>
          </form>
          <Restart asking={asking} onAsk={() => setAsking(true)} onClose={() => setAsking(false)}
            onDenied={onDenied} notify={text => setMessage({ text })} />
        </>
      )}
      {message && <div id="toast" role="status">{message.text}</div>}
    </>
  )
}
