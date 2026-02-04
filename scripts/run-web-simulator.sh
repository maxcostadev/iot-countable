#!/bin/bash
# Simulador Web-based usando Wokwi CLI (RECOMENDADO)
# Simula ESP32 completo com rede e permite acesso ao dashboard

set -e

GREEN='\033[0;32m'
BLUE='\033[0;34m'
YELLOW='\033[1;33m'
NC='\033[0m'

log_info() { echo -e "${BLUE}[INFO]${NC} $1"; }
log_success() { echo -e "${GREEN}[OK]${NC} $1"; }
log_warn() { echo -e "${YELLOW}[WARN]${NC} $1"; }

echo "🌐 Wokwi Web Simulator - ESP32 Dashboard Completo"
echo "================================================"
echo ""

# 1. Compilar firmware
log_info "Compilando firmware..."
pio run
log_success "Firmware compilado: .pio/build/esp32dev/firmware.elf"

# 2. Verificar/Instalar Wokwi CLI
if ! command -v wokwi-cli &> /dev/null; then
    log_info "Instalando Wokwi CLI..."
    npm install -g wokwi-cli
    log_success "Wokwi CLI instalado"
fi

# 3. Iniciar Mock API
log_info "Iniciando Mock API Server..."
cd test/mock-api
node server.js > /tmp/mock-api.log 2>&1 &
API_PID=$!
cd ../..
sleep 2
log_success "Mock API rodando em http://localhost:3000"

# 4. Criar configuração Wokwi temporária
log_info "Configurando simulador..."

cat > /tmp/wokwi-sim.toml << 'EOF'
[wokwi]
version = 1
elf = ".pio/build/esp32dev/firmware.elf"
firmware = ".pio/build/esp32dev/firmware.bin"

[[net.forward]]
from = "localhost:3000"
to = "target:3000"

[[net.forward]]
from = "localhost:8080"
to = "target:80"
EOF

# 5. Atualizar diagram.json com controles interativos
cat > diagram.json << 'EOF'
{
  "version": 1,
  "author": "IoT Counter Simulator",
  "editor": "wokwi",
  "parts": [
    {
      "type": "wokwi-esp32-devkit-v1",
      "id": "esp",
      "top": 0,
      "left": 0,
      "attrs": {}
    },
    {
      "type": "wokwi-ir-sensor",
      "id": "ir1",
      "top": -38.4,
      "left": 134.4,
      "attrs": {}
    },
    {
      "type": "wokwi-led",
      "id": "led_count",
      "top": -56.4,
      "left": 230.4,
      "attrs": { "color": "blue", "label": "Count" }
    },
    {
      "type": "wokwi-led",
      "id": "led_network",
      "top": -86.4,
      "left": 230.4,
      "attrs": { "color": "green", "label": "Network" }
    },
    {
      "type": "wokwi-led",
      "id": "led_status",
      "top": -116.4,
      "left": 230.4,
      "attrs": { "color": "red", "label": "Status" }
    },
    {
      "type": "wokwi-resistor",
      "id": "r1",
      "top": -46.55,
      "left": 249.6,
      "attrs": { "value": "220" }
    },
    {
      "type": "wokwi-resistor",
      "id": "r2",
      "top": -76.55,
      "left": 249.6,
      "attrs": { "value": "220" }
    },
    {
      "type": "wokwi-resistor",
      "id": "r3",
      "top": -106.55,
      "left": 249.6,
      "attrs": { "value": "220" }
    },
    {
      "type": "wokwi-pushbutton",
      "id": "btn1",
      "top": 20,
      "left": 300,
      "attrs": { "color": "green", "label": "Simular Passageiro" }
    }
  ],
  "connections": [
    [ "esp:TX", "$serialMonitor:RX", "", [] ],
    [ "esp:RX", "$serialMonitor:TX", "", [] ],
    [ "ir1:OUT", "esp:GPIO34", "green", [ "v0" ] ],
    [ "ir1:VCC", "esp:3V3", "red", [ "v0" ] ],
    [ "ir1:GND", "esp:GND.1", "black", [ "v0" ] ],
    [ "led_count:A", "esp:GPIO13", "blue", [ "v0" ] ],
    [ "led_count:C", "r1:1", "blue", [ "v0" ] ],
    [ "r1:2", "esp:GND.1", "black", [ "v0" ] ],
    [ "led_network:A", "esp:GPIO15", "green", [ "v0" ] ],
    [ "led_network:C", "r2:1", "green", [ "v0" ] ],
    [ "r2:2", "esp:GND.1", "black", [ "v0" ] ],
    [ "led_status:A", "esp:GPIO2", "red", [ "v0" ] ],
    [ "led_status:C", "r3:1", "red", [ "v0" ] ],
    [ "r3:2", "esp:GND.1", "black", [ "v0" ] ],
    [ "btn1:1.l", "esp:GPIO34", "yellow", [ "v0" ] ],
    [ "btn1:2.r", "esp:GND.1", "black", [ "v0" ] ]
  ],
  "dependencies": {}
}
EOF

log_success "Simulador configurado"

echo ""
echo "🎉 Iniciando simulação completa..."
echo ""
echo "📱 Recursos disponíveis:"
echo "   • Serial Monitor: Ver logs em tempo real"
echo "   • Botão Verde: Simular passageiro detectado"
echo "   • LEDs:"
echo "     - Vermelho: Status do sistema"
echo "     - Verde: Conexão de rede 4G"
echo "     - Azul: Contagem de passageiro"
echo ""
echo "🌐 Acesso ao Dashboard:"
echo "   http://localhost:8080"
echo ""
echo "📊 Mock API Status:"
echo "   http://localhost:3000/api/status"
echo ""
echo "⌨️  Controles:"
echo "   • Clique no botão verde para simular passageiro"
echo "   • Monitor serial mostra todos os logs"
echo "   • Dashboard atualiza automaticamente"
echo ""
echo "🛑 Pressione Ctrl+C para encerrar"
echo ""

# 6. Executar Wokwi
log_info "Abrindo simulador..."
sleep 2

wokwi-cli --timeout 0 diagram.json &
WOKWI_PID=$!

# Aguardar inicialização
sleep 5

# Abrir navegador automaticamente
if command -v xdg-open &> /dev/null; then
    xdg-open http://localhost:8080 2>/dev/null || true
elif command -v open &> /dev/null; then
    open http://localhost:8080 2>/dev/null || true
fi

log_success "Simulador rodando!"
echo ""
echo "✨ Teste agora:"
echo "   1. Veja os logs no Serial Monitor"
echo "   2. Clique no botão verde para simular passageiro"
echo "   3. Acesse http://localhost:8080 para ver o dashboard"
echo "   4. Verifique http://localhost:3000/api/status para dados recebidos"

# Cleanup ao encerrar
trap "kill $WOKWI_PID $API_PID 2>/dev/null; exit 0" INT TERM

wait $WOKWI_PID
