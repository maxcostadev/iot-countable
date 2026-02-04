# 🚀 IoT Counter Backend - Deploy na Vercel

Dashboard em nuvem para o sistema de contagem de passageiros ESP32 + SIM7600SA.

## 📋 O que é isso?

Este é o **backend na nuvem** que:
- ✅ Recebe dados do ESP32 via 4G (API REST)
- ✅ Exibe dashboard web acessível de qualquer lugar
- ✅ Armazena histórico de contagens
- ✅ Mesmo visual do dashboard local do ESP32

## 🌐 Deploy Rápido na Vercel (Grátis)

### 1. Criar Repositório (Opção A - Repositório Separado)

```bash
# Criar novo repo para o backend
cd backend
git init
git add .
git commit -m "Initial commit - IoT Counter Backend"

# Criar repositório no GitHub e conectar
git remote add origin https://github.com/SEU-USUARIO/iot-counter-backend.git
git push -u origin main
```

### 2. Deploy na Vercel

#### Via CLI (Recomendado):
```bash
# Instalar Vercel CLI
npm install -g vercel

# Login
vercel login

# Deploy
cd backend
vercel

# Deploy em produção
vercel --prod
```

#### Via GitHub (Mais Fácil):
1. Acesse [vercel.com](https://vercel.com)
2. Clique em "Add New Project"
3. Importe seu repositório GitHub
4. Clique em "Deploy"
5. ✅ Pronto! URL: `https://seu-projeto.vercel.app`

### 3. Configurar ESP32

Edite `include/config.h`:
```cpp
#define API_ENDPOINT "https://seu-projeto.vercel.app/api/count"
```

Compile e faça upload no ESP32:
```bash
cd ..
pio run --target upload
```

## 📡 Endpoints da API

| Endpoint | Método | Descrição |
|----------|--------|-----------|
| `/` | GET | Dashboard web interativo |
| `/api/count` | POST | Receber contagens do ESP32 |
| `/api/stats` | GET | Estatísticas do sistema |
| `/api/devices` | GET | Listar dispositivos registrados |

## 🔧 Desenvolvimento Local

```bash
cd backend
npm install
vercel dev
# Acesse http://localhost:3000
```

## 🗄️ Armazenamento Persistente (Opcional)

Por padrão, dados são armazenados em memória (perdidos ao reiniciar).

### Adicionar MongoDB Atlas (Grátis):

1. Crie conta em [mongodb.com/cloud/atlas](https://mongodb.com/cloud/atlas)
2. Crie cluster gratuito
3. Obtenha connection string
4. Configure no Vercel:
   ```bash
   vercel env add MONGODB_URI
   # Cole: mongodb+srv://user:pass@cluster.mongodb.net/iot-counter
   ```

5. Modifique `api/count.js` para usar MongoDB (código fornecido se precisar)

## 🔒 Segurança (Opcional)

### Adicionar autenticação simples:

Configure variável de ambiente:
```bash
vercel env add API_SECRET
# Digite: seu-token-secreto-aqui
```

No ESP32 `config.h`:
```cpp
#define API_BEARER_TOKEN "seu-token-secreto-aqui"
```

## 📊 Monitoramento

Acesse o dashboard da Vercel:
- Logs em tempo real
- Métricas de uso
- Analytics de requisições

## 🔄 Atualizações

```bash
# Fazer mudanças no código
git add .
git commit -m "Update: descrição"
git push

# Vercel faz deploy automático!
```

## 💡 Próximos Passos

1. **Domínio Customizado**: Configure em Vercel Settings > Domains
2. **Alerts**: Configure webhooks para notificações
3. **Analytics**: Integre com Google Analytics
4. **Backup**: Configure backup automático do MongoDB

## 🆘 Troubleshooting

### ESP32 não consegue conectar:
- Verifique se URL está correta (deve começar com `https://`)
- Teste endpoint: `curl https://seu-projeto.vercel.app/api/count`

### Dashboard não atualiza:
- Abra console do navegador (F12)
- Verifique erros na aba Network

### Deploy falhou:
- Verifique logs em Vercel Dashboard
- Certifique-se que `vercel.json` está correto

## 📄 Estrutura de Arquivos

```
backend/
├── api/
│   ├── count.js       # Endpoint principal (recebe dados ESP32)
│   ├── stats.js       # Estatísticas para dashboard
│   └── devices.js     # Listar dispositivos
├── public/
│   └── index.html     # Dashboard web
├── package.json       # Dependências
├── vercel.json        # Configuração Vercel
└── README.md          # Este arquivo
```

## 🎯 Acesso Remoto

Após deploy, acesse de **qualquer lugar**:
- **Dashboard**: `https://seu-projeto.vercel.app`
- **API**: `https://seu-projeto.vercel.app/api/count`

Funciona em:
- ✅ Celular (qualquer rede)
- ✅ Computador (casa, trabalho, café)
- ✅ Tablet
- ✅ Qualquer navegador moderno

---

**Pronto para produção! 🚀**
