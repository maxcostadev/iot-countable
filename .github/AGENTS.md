# AGENTS - Development Workflows

This document defines agent-assisted development workflows for the IoT Zipline Passenger Counter project.

## 📚 Documentation Structure

All project documentation is centralized in two main files:

### 1. copilot-instructions.md (Development Guidelines)
**Location**: `.github/copilot-instructions.md`

Contains comprehensive development guidelines including:
- Business rules and constraints
- Code standards and conventions
- API endpoints reference with examples
- Quick start guide (15 minutes)
- Testing requirements
- Configuration guidelines
- Performance targets
- Security best practices
- Future enhancements roadmap

**When to reference:**
- Before implementing any new feature
- When fixing bugs or refactoring
- During code reviews
- When writing tests
- Before deployment

### 2. README.md (User Documentation)
**Location**: `README.md`

Contains user-facing documentation including:
- Complete hardware setup and wiring diagrams
- Installation and configuration instructions
- All available features and resources
- How to use the system (dashboard, API, monitoring)
- API REST endpoints summary
- Troubleshooting guide
- Technical specifications

**When to update:**
- After adding user-facing features
- When changing hardware requirements
- After fixing common issues
- When API endpoints change

### 3. AGENTS.md (This file - Workflows)
**Location**: `.github/AGENTS.md`

Contains development workflows and agent roles.

## Table of Contents

- [Documentation Structure](#-documentation-structure)
- [Agent Roles](#agent-roles)
- [Development Workflows](#development-workflows)
- [Code Review Guidelines](#code-review-guidelines)
- [Testing Protocols](#testing-protocols)
- [Deployment Procedures](#deployment-procedures)

## Agent Roles

### 1. Code Implementation Agent

**Responsibilities:**
- Implement new features following copilot-instructions.md
- Refactor existing code for optimization
- Fix bugs and resolve issues
- Maintain code quality standards

**Guidelines:**
- Always read copilot-instructions.md before implementing
- Follow naming conventions and code standards
- Add comprehensive Doxygen comments
- Test locally before committing
- Update documentation when changing behavior

### 2. Testing Agent

**Responsibilities:**
- Create and execute test cases
- Validate hardware integration
- Perform regression testing
- Document test results

**Guidelines:**
- Test both hardware and software components
- Verify offline and online scenarios
- Test edge cases (network failures, power loss, etc.)
- Maintain test coverage documentation

### 3. Documentation Agent

**Responsibilities:**
- Update README.md with new features
- Maintain copilot-instructions.md
- Create wiring diagrams and schematics
- Write troubleshooting guides

**Guidelines:**
- Keep documentation in sync with code
- Use clear, concise language
- Include visual aids where helpful
- Provide practical examples

### 4. Deployment Agent

**Responsibilities:**
- Prepare production builds
- Configure devices for deployment
- Validate field installations
- Monitor system health

**Guidelines:**
- Follow deployment checklist
- Document deployment configurations
- Test in production-like environment
- Maintain deployment logs

## Development Workflows

### Feature Implementation Workflow

```mermaid
graph TD
    A[Identify Feature] --> B[Review Business Rules]
    B --> C[Design Implementation]
    C --> D[Update Documentation]
    D --> E[Implement Code]
    E --> F[Local Testing]
    F --> G{Tests Pass?}
    G -->|No| E
    G -->|Yes| H[Code Review]
    H --> I[Integration Test]
    I --> J{Ready?}
    J -->|No| E
    J -->|Yes| K[Merge & Deploy]
```

**Steps:**

1. **Requirements Analysis**
   - Read feature request carefully
   - Review copilot-instructions.md for constraints
   - Identify affected components (main.cpp, connectivity.cpp, dataManager.cpp)

2. **Design Phase**
   - Sketch class/function changes
   - Consider backward compatibility
   - Plan for error handling
   - Identify configuration needs (config.h)

3. **Documentation Update**
   - Update README.md if user-facing
   - Update copilot-instructions.md if rules change
   - Add inline code documentation

4. **Implementation**
   - Create feature branch: `feature/feature-name`
   - Implement following code standards
   - Add debug logging with DEBUG_PRINT
   - Handle all error cases

5. **Testing**
   - Compile with `pio run`
   - Test in TEST_MODE first
   - Test with real hardware
   - Test offline/online scenarios
   - Verify persistence after reboot

6. **Review & Merge**
   - Self-review code
   - Check for memory leaks
   - Verify all tests pass
   - Merge to main branch

### Bug Fix Workflow

```mermaid
graph TD
    A[Bug Report] --> B[Reproduce Bug]
    B --> C[Identify Root Cause]
    C --> D[Implement Fix]
    D --> E[Add Test Case]
    E --> F[Verify Fix]
    F --> G{Bug Resolved?}
    G -->|No| C
    G -->|Yes| H[Update Changelog]
    H --> I[Deploy Fix]
```

**Steps:**

1. **Bug Reproduction**
   - Document exact steps to reproduce
   - Check serial logs for errors
   - Note environment (network, power, sensor)
   - Identify firmware version

2. **Root Cause Analysis**
   - Review related code sections
   - Check business rules compliance
   - Look for edge cases
   - Review recent changes

3. **Fix Implementation**
   - Create bugfix branch: `bugfix/issue-description`
   - Implement minimal fix (don't over-engineer)
   - Add validation checks
   - Improve error messages

4. **Testing**
   - Verify bug is fixed
   - Ensure no regression
   - Test related functionality
   - Document test results

5. **Documentation**
   - Add to troubleshooting guide if user-facing
   - Update comments if code logic changed
   - Note in version history

### Configuration Change Workflow

**When to Use:**
- Changing pin assignments
- Updating timing parameters (debounce, timeouts)
- Modifying cache limits
- Changing API configuration

**Steps:**

1. **Assess Impact**
   - Identify all affected code sections
   - Check for hardcoded dependencies
   - Consider backward compatibility

2. **Update config.h**
   - Modify constants with clear comments
   - Set sensible defaults
   - Add validation ranges in comments

3. **Code Adaptation**
   - Update code to use new constants
   - Add runtime validation if needed
   - Update error messages

4. **Documentation**
   - Update README.md configuration section
   - Note in copilot-instructions.md if business rule
   - Update deployment checklist if needed

5. **Testing**
   - Test with new configuration
   - Test with edge values
   - Verify defaults work
   - Test configuration persistence

## Code Review Guidelines

### Self-Review Checklist

Before committing code, verify:

**Functionality:**
- [ ] Code compiles without warnings
- [ ] All tests pass
- [ ] Feature works as specified
- [ ] Error handling is comprehensive
- [ ] Edge cases are handled

**Code Quality:**
- [ ] Follows naming conventions
- [ ] Functions are focused and small
- [ ] Comments explain WHY, not WHAT
- [ ] No magic numbers (use constants)
- [ ] No dead code or commented-out blocks

**Memory & Performance:**
- [ ] No memory leaks
- [ ] ISRs are fast and use IRAM_ATTR
- [ ] Efficient use of SPIFFS/NVS
- [ ] No blocking operations in main loop
- [ ] Reasonable heap usage

**Documentation:**
- [ ] Public APIs have Doxygen comments
- [ ] README.md updated if user-facing
- [ ] Configuration changes documented
- [ ] Business rules followed

**Security:**
- [ ] No hardcoded secrets
- [ ] Input validation where needed
- [ ] Safe string operations
- [ ] Proper authentication handling

### Code Review Focus Areas

**For Connectivity Code:**
- Network error handling
- Timeout management
- Modem state tracking
- API payload format
- Retry logic correctness

**For Data Management Code:**
- Data persistence guarantees
- Cache overflow handling
- SPIFFS error recovery
- Sync state accuracy
- Memory efficiency

**For Main Loop Code:**
- ISR safety
- Timing accuracy
- State management
- System orchestration
- Resource cleanup

## Testing Protocols

### Unit Testing

**Sensor Module:**
```cpp
// Test debounce logic
void test_debounce() {
    // Trigger multiple times rapidly
    // Verify only one count registered
}

// Test interrupt handling
void test_interrupt_timing() {
    // Measure ISR execution time
    // Verify < 10µs
}
```

**Data Manager:**
```cpp
// Test cache overflow
void test_cache_overflow() {
    // Add MAX_CACHED_COUNTS + 100
    // Verify cleanup works
    // Verify no data loss
}

// Test persistence
void test_persistence() {
    // Add counts
    // Reboot ESP32
    // Verify counts restored
}
```

**Connectivity:**
```cpp
// Test retry logic
void test_api_retry() {
    // Simulate API failures
    // Verify exponential backoff
    // Verify max retries respected
}

// Test batch sync
void test_batch_upload() {
    // Create 100 unsynced counts
    // Trigger sync
    // Verify batches of 50
}
```

### Integration Testing

**Complete Flow Test:**
1. Power on device
2. Wait for initialization
3. Trigger sensor 10 times
4. Verify all counts cached
5. Connect to network
6. Verify auto-sync
7. Trigger 5 more counts
8. Verify real-time API calls
9. Disconnect network
10. Trigger 5 counts
11. Verify offline caching
12. Reconnect network
13. Verify batch sync

**Power Loss Recovery:**
1. Accumulate 50 counts
2. Sync 25 to API
3. Power off immediately
4. Power on
5. Verify 50 total counts
6. Verify 25 unsynced counts
7. Verify sync completes

**Network Stability:**
1. Start with good connection
2. Simulate intermittent network
3. Verify graceful degradation
4. Verify automatic recovery
5. Verify no count loss

### Hardware Testing

**Sensor Accuracy:**
- Manual count vs system count over 100 passengers
- Target: 99.5% accuracy
- Test various lighting conditions
- Test different approach speeds

**Network Performance:**
- Test signal strength: -50 to -100 dBm
- Test in dead zones (offline mode)
- Test handoff between towers
- Verify modem stability over 24 hours

**Power Supply:**
- Measure current draw during idle
- Measure current draw during transmission
- Test brownout recovery
- Test with marginal power supply

## Deployment Procedures

### Pre-Deployment Checklist

**Hardware Preparation:**
- [ ] ESP32 flashed with production firmware
- [ ] SIM card installed and activated
- [ ] SIM PIN disabled
- [ ] Antenna connected to SIM800L
- [ ] All connections secure and insulated
- [ ] Power supply tested (5V 2A stable)
- [ ] Sensor aligned and secured
- [ ] LEDs visible for monitoring
- [ ] Weatherproof enclosure (if outdoor)

**Software Configuration:**
- [ ] DEVICE_ID set uniquely (ZIPLINE_XXX)
- [ ] APN configured for carrier
- [ ] API_ENDPOINT set to production URL
- [ ] API_BEARER_TOKEN configured (if required)
- [ ] TEST_MODE disabled
- [ ] ENABLE_SERIAL_DEBUG disabled (or minimal)
- [ ] Debounce time calibrated
- [ ] Firmware version documented

**Testing:**
- [ ] Boot test successful
- [ ] Network connection established
- [ ] Sensor detection verified
- [ ] API communication successful
- [ ] Cache persistence verified
- [ ] Signal strength acceptable (> -85 dBm)
- [ ] Manual count calibration done

### Deployment Steps

1. **Site Survey**
   - Verify cellular coverage
   - Check power availability
   - Plan sensor mounting
   - Identify environmental factors

2. **Installation**
   - Mount device securely
   - Position sensor optimally
   - Connect power supply
   - Verify LED indicators

3. **Commissioning**
   - Power on and monitor serial output
   - Verify network connection
   - Test sensor with manual triggers
   - Verify API data reception
   - Document installation details

4. **Monitoring**
   - Monitor first hour continuously
   - Check after 24 hours
   - Review logs for errors
   - Verify count accuracy

### Post-Deployment Monitoring

**Daily Checks:**
- API data receiving successfully
- No critical errors in logs
- Count rate reasonable

**Weekly Checks:**
- Signal strength stable
- Cache not accumulating (sync working)
- Power supply voltage stable

**Monthly Checks:**
- Sensor calibration accuracy
- Data plan balance
- Firmware updates available
- Physical condition of hardware

### Rollback Procedure

If deployment fails:

1. **Immediate Actions**
   - Power off device
   - Document failure symptoms
   - Photograph installation
   - Collect logs if possible

2. **Diagnosis**
   - Review error logs
   - Check network connectivity
   - Test sensor functionality
   - Verify power supply

3. **Recovery Options**
   - Reconfigure and retry
   - Flash previous firmware version
   - Replace faulty hardware
   - Relocate for better coverage

4. **Prevention**
   - Document root cause
   - Update deployment checklist
   - Add to troubleshooting guide
   - Improve testing procedures

## Continuous Improvement

### Metrics to Track

- **Reliability**: Uptime percentage
- **Accuracy**: Manual count vs system count
- **Sync Rate**: Percentage of counts synced successfully
- **Network Health**: Connection stability
- **Error Rate**: Errors per 1000 counts

### Feedback Loop

1. Collect field data and user feedback
2. Identify improvement opportunities
3. Prioritize enhancements
4. Implement and test
5. Deploy and measure impact

### Knowledge Base

Maintain in this repository:
- Common issues and solutions (README.md troubleshooting)
- Deployment case studies
- Performance benchmarks
- Hardware compatibility notes
- Carrier-specific APN configurations

---

**These workflows ensure consistent, high-quality development and reliable deployments.**

For questions or workflow improvements, update this document and copilot-instructions.md as needed.

---

## 🎮 Simuladores e Ambiente Virtualizado

### Visão Geral

Antes de fazer deploy no hardware físico, valide todo o sistema em ambiente virtualizado. Três opções de simulação disponíveis.

### Opção 1: Full Docker Simulator (RECOMENDADO)

**Mais Fácil - Setup em 30 segundos**

```bash
./scripts/run-full-simulator.sh
```

**O que faz:**
- Simula hardware ESP32 enviando contagens a cada 5s
- Dashboard web em http://localhost:8080
- Mock API recebendo e armazenando dados
- Atualização em tempo real
- **NÃO requer compilação de firmware**

**Use quando:**
- Testar rapidamente dashboard e API
- Validar integração frontend/backend
- CI/CD automatizado
- Demonstrações rápidas

**Componentes:**
```
docker-compose.sim.yml:
  - api-server: Mock API (Node.js)
  - hardware-sim: Simulador de contagens
  - dashboard: Interface web (nginx)
```

**Comandos úteis:**
```bash
# Ver logs do hardware simulado
docker-compose -f docker-compose.sim.yml logs -f hardware-sim

# Ver contagens recebidas
curl http://localhost:3000/api/status

# Parar simulação
docker-compose -f docker-compose.sim.yml down
```

### Opção 2: Wokwi Web Simulator

**Mais Realista - Firmware real com interface visual**

```bash
./scripts/run-web-simulator.sh
```

**O que faz:**
- Simula ESP32 completo com firmware compilado
- Interface visual: botões, LEDs, componentes
- Serial monitor em tempo real
- Clique em botão verde = simula passageiro detectado
- Dashboard em http://localhost:8080

**Use quando:**
- Debug detalhado com serial monitor
- Validar firmware antes de gravar no hardware
- Demonstrações visuais interativas
- Testar lógica de debouncing
- Verificar comportamento de LEDs

**Interação:**
1. Veja logs no Serial Monitor
2. Clique no **botão verde** para simular passageiro
3. LEDs acendem (Status=vermelho, Network=verde, Count=azul)
4. Dashboard atualiza em tempo real
5. API Mock recebe dados

**Requisitos:**
- Node.js instalado
- Wokwi CLI: `npm install -g wokwi-cli`
- Firmware compilado: `pio run`

### Opção 3: QEMU Emulator (Avançado)

**Mais Próximo do Hardware - Emulação completa**

```bash
./scripts/run-simulator.sh
```

**O que faz:**
- Emula ESP32 real via QEMU
- Roda binário do firmware
- Rede virtual (tap0)
- Dashboard em http://192.168.7.100

**Use quando:**
- Validação pré-produção
- Testar networking complexo
- Depuração de baixo nível

**Requisitos:**
- QEMU instalado: `sudo apt-get install qemu-system-misc`
- Permissões sudo (para configurar rede virtual)

### Comparação

| Recurso | Full Docker | Wokwi | QEMU |
|---------|-------------|-------|------|
| **Tempo Setup** | 30s | 2min | 5min |
| **Realismo** | ⭐⭐⭐ | ⭐⭐⭐⭐⭐ | ⭐⭐⭐⭐⭐ |
| **Dashboard** | ✅ | ✅ | ✅ |
| **Interface Visual** | ❌ | ✅ | ❌ |
| **Firmware Real** | ❌ | ✅ | ✅ |
| **Requer Build** | ❌ | ✅ | ✅ |
| **Requer Sudo** | ❌ | ❌ | ✅ |
| **Interativo** | ❌ | ✅ | ❌ |

### Workflow de Validação com Simuladores

**Antes de fazer deploy no hardware:**

1. **Desenvolvimento Inicial**: Use **Full Docker**
   - Teste rápido de mudanças
   - Valide API e dashboard
   - Verifique integração

2. **Validação Intermediária**: Use **Wokwi**
   - Compile firmware
   - Teste com serial monitor
   - Valide lógica de sensores
   - Debug de issues

3. **Validação Final**: Use **QEMU** (opcional)
   - Teste completo pré-deploy
   - Valide networking
   - Stress test

4. **Deploy no Hardware**: ESP32 físico
   - Upload via `pio run --target upload`
   - Monitor com `pio device monitor`

### Testes Automatizados com Simuladores

**GitHub Actions** (já configurado em `.github/workflows/ci-test.yml`):

```yaml
- Build firmware
- Run unit tests (native)
- Start Mock API
- Test API endpoints
- Upload firmware artifact
```

**Testes Locais:**

```bash
# Testes unitários
docker-compose run --rm firmware-test pio test -e native

# Build do firmware
docker-compose run --rm firmware-build pio run

# Simulação completa
./scripts/test-environment.sh
```

### Checklist de Validação Virtual

Antes de gravar no ESP32:

- [ ] ✅ Firmware compila sem warnings
- [ ] ✅ Testes unitários (9) passando
- [ ] ✅ Dashboard carrega e atualiza
- [ ] ✅ API recebe contagens corretamente
- [ ] ✅ LEDs indicadores funcionam (Wokwi)
- [ ] ✅ Serial logs sem erros críticos
- [ ] ✅ Debounce funcionando (300ms)
- [ ] ✅ Cache respeitando limites (1000)
- [ ] ✅ Filtragem por data operacional
- [ ] ✅ GPS parsing correto (se aplicável)

### Troubleshooting Simuladores

**Full Docker não inicia:**
```bash
# Verificar Docker
docker --version
docker-compose --version

# Limpar ambiente
docker-compose -f docker-compose.sim.yml down -v
```

**Wokwi falha ao compilar:**
```bash
# Reinstalar Wokwi CLI
npm install -g wokwi-cli --force

# Verificar firmware
ls -lh .pio/build/esp32dev/firmware.elf
pio run -v
```

**QEMU não conecta:**
```bash
# Verificar interface tap0
ip addr show tap0

# Recriar interface
sudo ip link delete tap0
./scripts/run-simulator.sh
```

**Dashboard não atualiza:**
```bash
# Verificar API
curl http://localhost:3000/health

# Ver logs
docker-compose -f docker-compose.sim.yml logs api-server

# Verificar porta
netstat -tulpn | grep 3000
```

### Arquivos de Simulação

```
iot-countable/
├── scripts/
│   ├── run-full-simulator.sh      # Docker completo
│   ├── run-web-simulator.sh       # Wokwi visual
│   ├── run-simulator.sh           # QEMU emulador
│   ├── test-environment.sh        # Testes automatizados
│   └── simulate-hardware.sh       # Simular sensor IR
├── test/
│   ├── mock-api/                  # Mock API Server
│   │   ├── server.js
│   │   └── package.json
│   └── test_dataManager/          # Testes unitários
│       └── test_main.cpp
├── diagram.json                   # Wokwi diagram
├── wokwi.toml                     # Wokwi config
└── docker-compose.sim.yml         # Docker simulator
```

---

**Use simuladores para validar 100% do sistema antes de queimar no hardware físico!**