#!/bin/bash
# Simulação de Hardware - Sensor IR + Modem 4G

set -e

API_URL=${API_URL:-"http://localhost:3000/api/count"}
DEVICE_ID=${DEVICE_ID:-"ZIPLINE_SIM"}
INTERVAL=${INTERVAL:-5}

echo "🎮 Simulador de Hardware ESP32"
echo "================================"
echo "API: $API_URL"
echo "Device: $DEVICE_ID"
echo "Intervalo: ${INTERVAL}s entre contagens"
echo ""
echo "Pressione Ctrl+C para parar"
echo ""

count=1
timestamp=$(date +%s)

while true; do
    echo "👤 Passageiro detectado! (#$count)"
    
    # Simular envio para API
    response=$(curl -s -X POST "$API_URL" \
      -H "Content-Type: application/json" \
      -d "{
        \"device_id\": \"$DEVICE_ID\",
        \"device_name\": \"Simulated Counter\",
        \"count\": $count,
        \"timestamp\": $timestamp,
        \"is_cached\": false,
        \"firmware_version\": \"1.0.0-sim\"
      }")
    
    if echo "$response" | grep -q "success.*true"; then
        echo "✅ Enviado para API com sucesso"
    else
        echo "❌ Falha ao enviar para API"
        echo "Resposta: $response"
    fi
    
    echo ""
    
    ((count++))
    ((timestamp++))
    sleep $INTERVAL
done
