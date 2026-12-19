// O cartão Reiniciar e a confirmação. Depois de reiniciar, a placa esquece o acesso, e a
// busca automática leva ao login quando ela volta a responder.
import { useEffect, useRef } from 'preact/hooks'
import { reboot } from '../api.js'

const RESTARTING = 'Reiniciando a placa'
const SILENT = 'A placa não respondeu. Tente de novo'

export function Restart({ asking, onAsk, onClose, onDenied, notify }) {
  async function confirm() {
    onClose()
    const result = await reboot()
    if (result.type === 'denied') onDenied(result.device)
    else notify(result.type === 'ok' ? RESTARTING : SILENT)
  }

  return (
    <>
      <section class="card">
        <h2>Reiniciar</h2>
        <p class="soft">Os ajustes salvos valem depois de reiniciar. A rede Wi-Fi conecta na hora.</p>
        <button class="line" type="button" style={{ justifySelf: 'start' }} onClick={onAsk}>
          Reiniciar a placa
        </button>
      </section>
      {asking && <Confirm onCancel={onClose} onConfirm={confirm} />}
    </>
  )
}

function Confirm({ onCancel, onConfirm }) {
  const dialog = useRef()

  // showModal prende o foco e fecha com Esc; sem ele (jsdom), só abre
  useEffect(() => {
    const element = dialog.current
    if (element.showModal) element.showModal()
    else element.setAttribute('open', '')
  }, [])

  return (
    <dialog ref={dialog} aria-labelledby="ask-title" onCancel={onCancel} onClose={onCancel}>
      <h2 id="ask-title">Reiniciar a placa?</h2>
      <p>A contagem para por alguns segundos. Uma viagem em andamento é perdida; as que estão na
        fila ficam guardadas.</p>
      <div>
        <button class="line" type="button" onClick={onCancel}>Cancelar</button>
        <button class="go" type="button" onClick={onConfirm}>Reiniciar</button>
      </div>
    </dialog>
  )
}
