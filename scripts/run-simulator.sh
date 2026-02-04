#!/bin/bash
# Simulador Completo ESP32 com QEMU
# Permite rodar firmware real e acessar dashboard

set -e

GREEN='\033[0;32m'
BLUE='\033[0;34m'
YELLOW='\033[1;33m'
NC='\033[0m'

log_info() { echo -e "${BLUE}[INFO]${NC} $1"; }
log_success() { echo -e "${GREEN}[OK]${NC} $1"; }
log_warn() { echo -e "${YELLOW}[WARN]${NC} $1"; }

echo "🎮 ESP32 Virtual Simulator"
echo "=========================="
echo ""

# Verificar se firmware foi compilado
if [ ! -f ".pio/build/esp32dev/firmware.bin" ]; then
    log_warn "Firmware não encontrado. Compilando..."
    pio run
    log_success "Firmware compilado"
fi

# Verificar se QEMU está instalado
if ! command -v qemu-system-xtensa &> /dev/null; then
    log_info "Instalando QEMU ESP32..."
    
    # Para Ubuntu/Debian
    if command -v apt-get &> /dev/null; then
        sudo apt-get update
        sudo apt-get install -y qemu-system-misc
    # Para macOS
    elif command -v brew &> /dev/null; then
        brew install qemu
    else
        echo "Por favor, instale QEMU manualmente"
        exit 1
    fi
    
    log_success "QEMU instalado"
fi

# Criar configuração de rede virtual
log_info "Configurando rede virtual..."

# Criar script de inicialização do QEMU
cat > /tmp/qemu-esp32-net.sh << 'EOF'
#!/bin/bash
# Network tap interface para QEMU
sudo ip tuntap add dev tap0 mode tap user $(whoami)
sudo ip link set tap0 up
sudo ip addr add 192.168.7.1/24 dev tap0
EOF

chmod +x /tmp/qemu-esp32-net.sh
/tmp/qemu-esp32-net.sh 2>/dev/null || true

log_success "Rede virtual configurada (192.168.7.x)"

# Iniciar Mock API Server em background
log_info "Iniciando Mock API Server..."
cd test/mock-api
node server.js > /tmp/mock-api.log 2>&1 &
API_PID=$!
cd ../..
sleep 2
log_success "Mock API rodando (PID: $API_PID)"

# Configurar variáveis de ambiente para simulação
export WIFI_SSID="ESP32_SIM"
export WIFI_PASSWORD="12345678"
export API_ENDPOINT="http://192.168.7.1:3000/api/count"

log_info "Iniciando ESP32 virtual..."
echo ""
echo "📱 Dashboard estará disponível em:"
echo "   http://192.168.7.100"
echo "   ou"
echo "   http://esp32-counter.local"
echo ""
echo "🌐 Mock API rodando em:"
echo "   http://localhost:3000/api/status"
echo ""
echo "⌨️  Comandos disponíveis:"
echo "   1 - Simular detecção de passageiro"
echo "   s - Ver estatísticas"
echo "   q - Sair"
echo ""

# Executar QEMU ESP32
qemu-system-xtensa \
    -M esp32 \
    -cpu esp32 \
    -m 4M \
    -kernel .pio/build/esp32dev/firmware.bin \
    -serial mon:stdio \
    -netdev tap,id=net0,ifname=tap0,script=no,downscript=no \
    -device e1000,netdev=net0,mac=52:54:00:12:34:56 \
    -nographic &

QEMU_PID=$!

# Aguardar QEMU inicializar
sleep 3

log_success "ESP32 virtual iniciado (PID: $QEMU_PID)"
echo ""
log_info "Aguardando sistema inicializar (30s)..."
sleep 30

# Tentar acessar dashboard
log_info "Testando acesso ao dashboard..."
if curl -s http://192.168.7.100 > /dev/null; then
    log_success "Dashboard acessível!"
    echo ""
    echo "🎉 Ambiente pronto! Acesse:"
    echo "   Dashboard: http://192.168.7.100"
    echo "   API Status: http://localhost:3000/api/status"
else
    log_warn "Dashboard ainda inicializando. Tente em alguns segundos."
fi

# Manter processos rodando
echo ""
echo "Pressione Ctrl+C para encerrar..."
trap "kill $QEMU_PID $API_PID 2>/dev/null; sudo ip link delete tap0 2>/dev/null; exit 0" INT TERM

wait $QEMU_PID
