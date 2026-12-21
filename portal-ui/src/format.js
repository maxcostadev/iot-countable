// Textos das medições e das horas, iguais aos do portal de antes (CAL e HB).

export const NO_MEASURE = 'sem medição'
export const NO_TIME = 'sem hora'

// `31,4`: segundos com uma casa, arredondados como no firmware
export function decimal(ms) {
  const tenths = Math.floor((ms + 50) / 100)
  return `${Math.floor(tenths / 10)},${tenths % 10}`
}

export const seconds = ms => (ms == null ? NO_MEASURE : `${decimal(ms)} s`)

export const age = ageS => `há ${ageS} s`

// `status.time` chega em ISO-8601, e vazio quando a placa não tem hora válida
export const clock = iso => (iso ? iso.slice(11, 16) : NO_TIME)

// `AAAA-MM-DD HH:MM:SS` vira `DD/MM HH:MM`; `em andamento` e `sem hora` passam como estão
export function dayTime(text) {
  const parts = /^\d{4}-(\d\d)-(\d\d) (\d\d:\d\d)/.exec(text)
  return parts ? `${parts[2]}/${parts[1]} ${parts[3]}` : text
}

// só a hora, para o aviso de ausência aberta
export const hourOf = text => dayTime(text).replace(/^\d\d\/\d\d /, '')
