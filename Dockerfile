# Dockerfile para build e testes do firmware ESP32
FROM python:3.11-slim

# Instalar dependências do sistema
RUN apt-get update && apt-get install -y \
    git \
    wget \
    curl \
    unzip \
    build-essential \
    cmake \
    ninja-build \
    && rm -rf /var/lib/apt/lists/*

# Instalar PlatformIO
RUN pip install --no-cache-dir platformio

# Criar diretório de trabalho
WORKDIR /workspace

# Copiar arquivos do projeto
COPY platformio.ini .
COPY include/ include/
COPY src/ src/
COPY test/ test/

# Pre-instalar dependências para cache
RUN pio pkg install

# Comando padrão: build
CMD ["pio", "run"]
