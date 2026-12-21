// Frase em português para cada mensagem do log do firmware. A tabela de problemas do
// README explica as mensagens originais, por isso a tela mostra as duas.

const PHRASES = {
  'arrival timeout': 'Chegada esperou o corte além do tempo',
  'beam': 'Feixe cortado',
  'config: API_BASE_URL must be https': 'Endereço da API precisa ser https',
  'config: API_DEVICE_KEY missing': 'Falta o token da API',
  'departure ignored: trip open': 'Corte ignorado: viagem em andamento',
  'departure incomplete: trip timeout': 'Viagem passou do tempo máximo',
  'heartbeat log: unreadable file ignored': 'Arquivo de ausências ilegível, ignorado',
  'heartbeat log: write failed': 'Ausência não foi gravada',
  'lora rx ARRIVED': 'Chegada avisou o corte',
  'lora rx DEPART': 'Partida avisou o lançamento',
  'lora tx ARRIVED': 'Chegada avisou a partida',
  'lora tx DEPART': 'Partida avisou a chegada',
  'lora: begin failed': 'Rádio não iniciou',
  'lora: begin ok': 'Rádio iniciado',
  'lora: no ack': 'A outra placa não respondeu',
  'net: heartbeat': 'Avisando a API',
  'net: heartbeat failed': 'Aviso à API falhou',
  'net: trip': 'Enviando viagem',
  'net: trip send failed': 'Envio da viagem falhou',
  'orphan arrival': 'Chegada sem viagem aberta',
  'portal: config reset by BOOT': 'Ajustes apagados pelo botão BOOT',
  'rfid: channels set': 'Leitor configurado',
  'rfid: invalid command': 'O leitor recusou um comando',
  'rfid: reader silent': 'Leitor sem resposta',
  'rfid: tag overflow': 'Tags demais na mesma viagem',
  'rtc: not found': 'Relógio não encontrado',
  'rtc: time invalid': 'Relógio perdeu a hora',
  'storage formatted': 'Memória formatada, a fila se perdeu',
  'storage full': 'Fila cheia',
  'storage: corrupt record moved to deadletter': 'Registro estragado separado',
  'storage: unavailable': 'Memória indisponível',
  'storage: write failed': 'Falha ao gravar na memória',
  'sync: trip rejected, moved to deadletter': 'A API recusou uma viagem',
  'tls: verify failed': 'Certificado da API não confere',
  'trip stored': 'Viagem guardada',
  'trip without tag': 'Viagem sem capacete lido',
  'wifi: ap failed': 'Rede própria não subiu',
  'wifi: ap on': 'Rede própria ligada',
}

// mensagens que terminam num valor
const PREFIXES = [
  ['boot: reason=', 'Placa ligada'],
  ['boot: bootId=', 'Contador de vezes que ligou'],
  ['boot: nvs write failed', 'Contador de vezes que ligou não foi gravado'],
]

// '' quando a mensagem não é conhecida
export function phrase(message) {
  if (Object.hasOwn(PHRASES, message)) return PHRASES[message]
  return PREFIXES.find(([prefix]) => message.startsWith(prefix))?.[1] ?? ''
}
