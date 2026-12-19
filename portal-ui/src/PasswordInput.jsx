// Campo de senha com o botão Mostrar. Os demais atributos vão para o input.
import { useState } from 'preact/hooks'

export function PasswordInput({ id, label, help, error, ...input }) {
  const [shown, setShown] = useState(false)
  const text = error ?? help
  return (
    <div class={error ? 'field err' : 'field'}>
      <label for={id}>{label}</label>
      <span class="pass">
        <input id={id} type={shown ? 'text' : 'password'} autocapitalize="off"
          aria-invalid={error ? 'true' : undefined}
          aria-describedby={text ? `${id}-help` : undefined} {...input} />
        <button type="button" onClick={() => setShown(!shown)}>
          {shown ? 'Ocultar' : 'Mostrar'}
        </button>
      </span>
      {/* vazio também ocupa o espaço, como na foto da tela de login */}
      <small id={`${id}-help`} role={error ? 'alert' : undefined}>{text}</small>
    </div>
  )
}
