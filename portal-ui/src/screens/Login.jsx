import { useState } from 'preact/hooks'
import { login } from '../api.js'
import { PasswordInput } from '../PasswordInput.jsx'
import { Scene } from '../Scene.jsx'

const WRONG = 'Usuário ou senha incorretos'
const SILENT = 'A placa não respondeu. Tente de novo'

export function Login({ device, onLogin }) {
  const [user, setUser] = useState('')
  const [password, setPassword] = useState('')
  const [error, setError] = useState()

  async function enter(event) {
    event.preventDefault()
    const result = await login(user, password)
    if (result.type === 'ok') onLogin()
    else setError(result.type === 'denied' ? WRONG : SILENT)
  }

  return (
    <div id="login">
      <section class="hero">
        <Scene />
        <div>
          <h1>{device}</h1>
          <p>Portal da tirolesa</p>
        </div>
      </section>
      <form class="card" noValidate onSubmit={enter}>
        <label for="user">
          Usuário
          <input id="user" name="user" autocomplete="username" autocapitalize="off" value={user}
            onInput={e => setUser(e.currentTarget.value)} />
        </label>
        <PasswordInput id="pw" name="password" label="Senha" autocomplete="current-password"
          error={error} value={password} onInput={e => setPassword(e.currentTarget.value)} />
        <button class="go">Entrar</button>
      </form>
    </div>
  )
}
