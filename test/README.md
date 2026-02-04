# 🧪 Ambiente de Testes Virtualizado

Ambiente completo para validar o firmware ESP32 antes do deploy em hardware físico.

## 📋 O que está incluído

### 1. **Docker Environment**
- Build isolado do firmware
- Testes unitários automatizados
- Mock API Server para simular backend

### 2. **Testes Unitários** (`test/test_dataManager/`)
- Teste de inicialização do DataManager
- Teste de cache e persistência
- Teste de filtragem por data (dia/mês/ano)
- Teste de hourly breakdown
- Teste de limites de cache

### 3. **Mock API Server** (`test/mock-api/`)
- Simula backend que recebe dados do ESP32
- Endpoints: `/api/count`, `/api/status`, `/health`
- Logs de todas as contagens recebidas

### 4. **Simulador de Hardware**
- Script que simula sensor IR detectando passageiros
- Envia contagens para API em intervalos configuráveis

### 5. **Wokwi Simulator** (Opcional)
- Simulação visual do ESP32 + Sensor IR + LEDs
- Teste interativo via navegador

## 🚀 Quick Start

### Pré-requisitos

```bash
# Instalar Docker
curl -fsSL https://get.docker.com -o get-docker.sh
sudo sh get-docker.sh

# Instalar Docker Compose
sudo apt-get install docker-compose
```

### Executar Testes Completos

```bash
# Dar permissão de execução
chmod +x scripts/*.sh

# Executar ambiente completo
./scripts/test-environment.sh
```

Isso vai:
1. ✅ Build da imagem Docker
2. ✅ Compilar firmware ESP32
3. ✅ Executar testes unitários
4. ✅ Iniciar Mock API Server
5. ✅ Testar conectividade
6. ✅ Simular envio de contagem

### Testes Manuais

#### 1. Build do Firmware

```bash
# Via Docker
docker-compose run --rm firmware-build pio run

# Ou localmente (se tiver PlatformIO instalado)
pio run
```

#### 2. Testes Unitários

```bash
# Via Docker
docker-compose run --rm firmware-test pio test -e native

# Localmente
pio test -e native
```

#### 3. Mock API Server

```bash
# Iniciar servidor
docker-compose up -d api-mock

# Ver logs
docker-compose logs -f api-mock

# Testar manualmente
curl http://localhost:3000/health
```

#### 4. Simular Hardware

```bash
# Simular sensor IR enviando contagens a cada 5 segundos
./scripts/simulate-hardware.sh

# Com configurações customizadas
API_URL="http://localhost:3000/api/count" \
DEVICE_ID="ZIPLINE_001" \
INTERVAL=3 \
./scripts/simulate-hardware.sh
```

## 🎮 Wokwi Simulator (Visual)

### Online

1. Acesse [wokwi.com](https://wokwi.com)
2. Clique em "New Project" > "ESP32"
3. Copie conteúdo de `diagram.json`
4. Upload do firmware: `.pio/build/esp32dev/firmware.bin`

### CLI (Offline)

```bash
# Instalar Wokwi CLI
npm install -g wokwi-cli

# Build do firmware
pio run

# Executar simulação
wokwi-cli --diagram diagram.json
```

## 📊 Estrutura de Testes

```
test/
├── test_dataManager/
│   └── test_main.cpp          # Testes unitários do DataManager
├── mock-api/
│   ├── server.js              # Mock API Server
│   └── package.json
└── README.md                  # Este arquivo
```

## 🔍 Validações Executadas

### Testes Unitários (Automáticos)

- [x] Inicialização do DataManager
- [x] Adicionar contagem simples
- [x] Múltiplas contagens
- [x] Marcar como sincronizado
- [x] Limite de cache (1000 contagens)
- [x] Filtragem por dia
- [x] Filtragem por mês
- [x] Breakdown por hora
- [x] Reset de dados

### Testes de Integração (Manuais)

- [ ] Compilação sem erros
- [ ] Upload via serial/OTA
- [ ] Conexão WiFi
- [ ] Conexão 4G
- [ ] Sensor IR detectando
- [ ] Envio para API
- [ ] Cache funcionando
- [ ] GPS fix
- [ ] Dashboard acessível

## 🐛 Debugging

### Ver logs do Mock API

```bash
docker-compose logs -f api-mock
```

### Ver status dos containers

```bash
docker-compose ps
```

### Entrar no container

```bash
docker-compose run --rm firmware-build bash
```

### Limpar ambiente

```bash
# Parar todos os containers
docker-compose down

# Remover volumes
docker-compose down -v

# Rebuild completo
docker-compose build --no-cache
```

## ⚙️ Configuração Avançada

### Adicionar Mais Testes

Crie novos arquivos em `test/test_*/`:

```cpp
#include <unity.h>

void test_minha_funcao(void) {
    TEST_ASSERT_EQUAL(expected, actual);
}

void setup() {
    UNITY_BEGIN();
    RUN_TEST(test_minha_funcao);
    UNITY_END();
}
```

### Modificar Mock API

Edite `test/mock-api/server.js` para simular:
- Erros HTTP (400, 500)
- Timeout
- Respostas customizadas

### CI/CD Automático

GitHub Actions já configurado em `.github/workflows/ci-test.yml`:
- Build automático em cada push
- Testes unitários
- Validação da API

## 📝 Checklist de Validação

Antes de fazer deploy no hardware:

- [ ] ✅ Testes unitários passando
- [ ] ✅ Firmware compila sem warnings
- [ ] ✅ Mock API recebe contagens
- [ ] ✅ Simulação de hardware funciona
- [ ] ✅ Dashboard acessível
- [ ] ✅ GPS parsing correto
- [ ] ✅ Filtragem por data funciona
- [ ] ✅ Cache respeitando limites

## 🆘 Troubleshooting

### Docker não inicia

```bash
sudo systemctl start docker
sudo usermod -aG docker $USER
# Logout e login novamente
```

### Porta 3000 em uso

```bash
# Alterar porta no docker-compose.yml
ports:
  - "3001:3000"
```

### Testes falhando

```bash
# Ver logs detalhados
pio test -e native -v
```

---

**Agora você pode validar tudo antes de queimar no ESP32! 🎉**
