// Ícones de traço e o aviso laranja, usados em mais de uma tela.

export function Icon({ d }) {
  return <svg class="i" viewBox="0 0 24 24" aria-hidden="true"><path d={d} /></svg>
}

const ALERT = 'M12 3l10 18H2zM12 10v5M12 18v.2'

// `action` é o botão à direita do texto
export function Note({ title, children, action, ...rest }) {
  return (
    <div class="note" {...rest}>
      <Icon d={ALERT} />
      <div><strong>{title}</strong><br />{children}</div>
      {action}
    </div>
  )
}
