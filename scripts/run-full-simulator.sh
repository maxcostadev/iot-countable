#!/bin/bash
# Simulador Docker com Interface Web Completa
# Roda firmware em container e expõe dashboard

set -e

GREEN='\033[0;32m'
BLUE='\033[0;34m'
YELLOW='\033[1;33m'
RED='\033[0;31m'
NC='\033[0m'

log_info() { echo -e "${BLUE}[INFO]${NC} $1"; }
log_success() { echo -e "${GREEN}[OK]${NC} $1"; }
log_warn() { echo -e "${YELLOW}[WARN]${NC} $1"; }
log_error() { echo -e "${RED}[ERROR]${NC} $1"; }

clear
cat << "EOF"
╔══════════════════════════════════════════════════════════╗
║     🎮 ESP32 VIRTUAL ENVIRONMENT - FULL SIMULATOR       ║
║     Dashboard • API • Hardware Simulation                ║
╚══════════════════════════════════════════════════════════╝
EOF

echo ""

# Verificar Docker
if ! command -v docker &> /dev/null; then
    log_error "Docker não instalado. Instale: https://docs.docker.com/get-docker/"
    exit 1
fi

if ! command -v docker-compose &> /dev/null; then
    log_error "Docker Compose não instalado."
    exit 1
fi

# Parar ambiente anterior se existir
log_info "Limpando ambiente anterior..."
docker-compose down 2>/dev/null || true

# Build do firmware
log_info "Compilando firmware ESP32..."
docker-compose run --rm firmware-build pio run
log_success "Firmware compilado"

# Criar docker-compose para simulação completa
log_info "Configurando ambiente de simulação..."

cat > docker-compose.sim.yml << 'EOF'
version: '3.8'

services:
  # Mock API Backend
  api-server:
    image: node:18-alpine
    working_dir: /app
    volumes:
      - ./test/mock-api:/app
    ports:
      - "3000:3000"
    environment:
      - PORT=3000
    command: node server.js
    networks:
      - iot-network
    healthcheck:
      test: ["CMD", "wget", "--quiet", "--tries=1", "--spider", "http://localhost:3000/health"]
      interval: 10s
      timeout: 5s
      retries: 3

  # Simulador de Hardware (envia contagens)
  hardware-sim:
    image: curlimages/curl:latest
    depends_on:
      - api-server
    networks:
      - iot-network
    entrypoint: /bin/sh
    command: -c "
      echo 'Aguardando API iniciar...';
      sleep 5;
      count=1;
      while true; do
        echo \"📊 Enviando contagem #$$count...\";
        curl -X POST http://api-server:3000/api/count \
          -H 'Content-Type: application/json' \
          -d '{
            \"device_id\": \"ZIPLINE_SIM\",
            \"device_name\": \"ESP32 Virtual\",
            \"count\": '$$count',
            \"timestamp\": '$(date +%s)',
            \"is_cached\": false,
            \"firmware_version\": \"1.0.0-sim\"
          }' || echo 'Falha ao enviar';
        count=$$((count + 1));
        sleep 5;
      done
    "

  # Dashboard Web (clone do ESP32)
  dashboard:
    image: nginx:alpine
    ports:
      - "8080:80"
    volumes:
      - ./backend/public:/usr/share/nginx/html:ro
      - ./test/simulator-nginx.conf:/etc/nginx/conf.d/default.conf:ro
    depends_on:
      - api-server
    networks:
      - iot-network

networks:
  iot-network:
    driver: bridge
EOF

# Criar configuração nginx
mkdir -p test
cat > test/simulator-nginx.conf << 'EOF'
server {
    listen 80;
    server_name localhost;
    root /usr/share/nginx/html;
    index index.html;

    # Dashboard
    location / {
        try_files $uri $uri/ /index.html;
    }

    # Proxy para API
    location /api/ {
        proxy_pass http://api-server:3000/api/;
        proxy_http_version 1.1;
        proxy_set_header Upgrade $http_upgrade;
        proxy_set_header Connection 'upgrade';
        proxy_set_header Host $host;
        proxy_cache_bypass $http_upgrade;
    }
}
EOF

# Criar HTML do dashboard se não existir
if [ ! -f "backend/public/index.html" ]; then
    log_warn "Dashboard não encontrado, criando versão simplificada..."
    mkdir -p backend/public
    cat > backend/public/index.html << 'HTMLEOF'
<!DOCTYPE html>
<html lang="pt-BR">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>ESP32 Simulator Dashboard</title>
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; }
        body {
            font-family: system-ui, -apple-system, sans-serif;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            min-height: 100vh;
            padding: 20px;
        }
        .container { max-width: 1200px; margin: 0 auto; }
        .header {
            text-align: center;
            color: white;
            margin-bottom: 40px;
        }
        .header h1 { font-size: 2.5em; margin-bottom: 10px; }
        .stats-grid {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(250px, 1fr));
            gap: 20px;
            margin-bottom: 40px;
        }
        .stat-card {
            background: white;
            border-radius: 15px;
            padding: 25px;
            box-shadow: 0 10px 30px rgba(0,0,0,0.2);
        }
        .stat-icon { font-size: 2.5em; margin-bottom: 10px; }
        .stat-content h3 {
            font-size: 0.9em;
            color: #666;
            margin-bottom: 10px;
            text-transform: uppercase;
        }
        .stat-value {
            font-size: 2.5em;
            font-weight: bold;
            color: #667eea;
        }
        .status {
            background: rgba(255,255,255,0.95);
            border-radius: 10px;
            padding: 15px 25px;
            margin-bottom: 20px;
            display: flex;
            justify-content: space-between;
            align-items: center;
        }
        .status-indicator {
            width: 12px;
            height: 12px;
            border-radius: 50%;
            background: #4caf50;
            animation: pulse 2s infinite;
        }
        @keyframes pulse {
            0%, 100% { opacity: 1; }
            50% { opacity: 0.5; }
        }
    </style>
</head>
<body>
    <div class="container">
        <div class="header">
            <h1>🎮 ESP32 Virtual Simulator</h1>
            <p>Dashboard em Tempo Real</p>
        </div>
        
        <div class="status">
            <div style="display: flex; align-items: center; gap: 10px;">
                <div class="status-indicator"></div>
                <span style="font-weight: bold;">Status:</span>
                <span id="statusText">Simulador Ativo</span>
            </div>
            <div>
                <span style="font-weight: bold;">Device:</span>
                <span id="deviceId">ZIPLINE_SIM</span>
            </div>
            <div>
                <span style="font-weight: bold;">Atualizado:</span>
                <span id="lastUpdate">-</span>
            </div>
        </div>

        <div class="stats-grid">
            <div class="stat-card">
                <div class="stat-icon">📊</div>
                <div class="stat-content">
                    <h3>Total de Passageiros</h3>
                    <p class="stat-value" id="totalCount">0</p>
                </div>
            </div>
            
            <div class="stat-card">
                <div class="stat-icon">⏱️</div>
                <div class="stat-content">
                    <h3>Uptime</h3>
                    <p class="stat-value" id="uptime">0s</p>
                </div>
            </div>
            
            <div class="stat-card">
                <div class="stat-icon">🌐</div>
                <div class="stat-content">
                    <h3>Status API</h3>
                    <p class="stat-value" id="apiStatus">Online</p>
                </div>
            </div>
        </div>
    </div>

    <script>
        async function updateStats() {
            try {
                const response = await fetch('/api/status');
                const data = await response.json();
                
                document.getElementById('totalCount').textContent = data.total_counts_received || 0;
                document.getElementById('uptime').textContent = Math.floor(data.uptime || 0) + 's';
                document.getElementById('apiStatus').textContent = data.status === 'running' ? 'Online' : 'Offline';
                document.getElementById('lastUpdate').textContent = new Date().toLocaleTimeString('pt-BR');
            } catch (error) {
                console.error('Error:', error);
            }
        }

        updateStats();
        setInterval(updateStats, 2000);
    </script>
</body>
</html>
HTMLEOF
fi

log_success "Ambiente configurado"

# Iniciar simulação
log_info "Iniciando simulação completa..."
docker-compose -f docker-compose.sim.yml up -d

# Aguardar serviços
log_info "Aguardando serviços inicializarem (10s)..."
sleep 10

# Verificar status
log_info "Verificando status dos serviços..."
docker-compose -f docker-compose.sim.yml ps

echo ""
log_success "✅ Simulação em execução!"
echo ""
echo "╔══════════════════════════════════════════════════════════╗"
echo "║                    🌐 ACESSOS                            ║"
echo "╠══════════════════════════════════════════════════════════╣"
echo "║                                                          ║"
echo "║  📱 Dashboard Completo:                                  ║"
echo "║     http://localhost:8080                                ║"
echo "║                                                          ║"
echo "║  📊 Mock API Status:                                     ║"
echo "║     http://localhost:3000/api/status                     ║"
echo "║     http://localhost:3000/api/counts                     ║"
echo "║                                                          ║"
echo "║  🔍 Ver Contagens Recebidas:                             ║"
echo "║     curl http://localhost:3000/api/counts                ║"
echo "║                                                          ║"
echo "╚══════════════════════════════════════════════════════════╝"
echo ""
echo "📋 Comandos Úteis:"
echo "   • Ver logs do hardware sim: docker-compose -f docker-compose.sim.yml logs -f hardware-sim"
echo "   • Ver logs da API:          docker-compose -f docker-compose.sim.yml logs -f api-server"
echo "   • Parar simulação:          docker-compose -f docker-compose.sim.yml down"
echo ""
echo "🎮 O que está acontecendo:"
echo "   • Hardware simulado enviando contagem a cada 5 segundos"
echo "   • API Mock recebendo e armazenando dados"
echo "   • Dashboard atualizando em tempo real"
echo ""
echo "🛑 Pressione Ctrl+C e execute 'docker-compose -f docker-compose.sim.yml down' para parar"
echo ""

# Abrir navegador
if command -v xdg-open &> /dev/null; then
    sleep 2
    xdg-open http://localhost:8080 2>/dev/null &
elif command -v open &> /dev/null; then
    sleep 2
    open http://localhost:8080 2>/dev/null &
fi

# Seguir logs
docker-compose -f docker-compose.sim.yml logs -f
