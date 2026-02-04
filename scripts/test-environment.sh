#!/bin/bash
# Script de Teste - Ambiente Virtualizado Completo

set -e

echo "🚀 Iniciando ambiente de testes virtualizado..."
echo ""

# Cores para output
GREEN='\033[0;32m'
BLUE='\033[0;34m'
RED='\033[0;31m'
NC='\033[0m' # No Color

# Função para log
log_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

log_success() {
    echo -e "${GREEN}[OK]${NC} $1"
}

log_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# 1. Verificar Docker
log_info "Verificando Docker..."
if ! command -v docker &> /dev/null; then
    log_error "Docker não encontrado. Instale: https://docs.docker.com/get-docker/"
    exit 1
fi
log_success "Docker instalado"

# 2. Build da imagem Docker
log_info "Criando imagem Docker para build..."
docker-compose build firmware-build
log_success "Imagem criada"

# 3. Compilar firmware
log_info "Compilando firmware ESP32..."
docker-compose run --rm firmware-build pio run
log_success "Firmware compilado com sucesso"

# 4. Executar testes unitários
log_info "Executando testes unitários..."
docker-compose run --rm firmware-test pio test -e native
log_success "Testes unitários concluídos"

# 5. Iniciar Mock API Server
log_info "Iniciando Mock API Server..."
docker-compose up -d api-mock
sleep 2
log_success "Mock API Server rodando em http://localhost:3000"

# 6. Testar conectividade da API
log_info "Testando API Mock..."
response=$(curl -s http://localhost:3000/health)
if [[ $response == *"ok"* ]]; then
    log_success "API Mock respondendo corretamente"
else
    log_error "API Mock não está respondendo"
    docker-compose logs api-mock
    exit 1
fi

# 7. Simular envio de contagem
log_info "Simulando envio de contagem do ESP32..."
curl -X POST http://localhost:3000/api/count \
  -H "Content-Type: application/json" \
  -d '{
    "device_id": "ZIPLINE_TEST",
    "device_name": "Test Device",
    "count": 42,
    "timestamp": 123456789,
    "is_cached": false,
    "firmware_version": "1.0.0"
  }' -s | jq .

log_success "Contagem enviada e recebida"

# 8. Verificar status da API
log_info "Verificando status do servidor..."
curl -s http://localhost:3000/api/status | jq .

echo ""
log_success "✅ Todos os testes passaram!"
echo ""
echo "📋 Ambiente de testes disponível:"
echo "   - Mock API: http://localhost:3000"
echo "   - Firmware compilado: .pio/build/esp32dev/firmware.bin"
echo ""
echo "🛑 Para parar o ambiente:"
echo "   docker-compose down"
echo ""
echo "📊 Para ver logs da API:"
echo "   docker-compose logs -f api-mock"
