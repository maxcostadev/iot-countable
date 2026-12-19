#!/usr/bin/env bash
# Compara os arquivos que existem iguais nas duas placas (AD-001).
# Sai com 1 em qualquer diferença.
set -u
cd "$(dirname "$0")/.."

A=firmware/departure-ta7670e
B=firmware/arrival-devkit

# Core e suítes: obrigatórios nas duas pastas.
# A página do portal é gerada por portal-ui/build.mjs e copiada para as duas.
files=(lib/core/mem_config_store.h lib/core/measurements.h src/portal.html.gz)
for module in lora_protocol reliable_sender beam_filter event_log device_config portal \
    wifi_supervisor boot_hold portal_sessions portal_json; do
    files+=("lib/core/$module.h" "lib/core/$module.cpp" "test/test_$module/test_main.cpp")
done

# Adaptadores: nascem na chegada e são copiados para a partida depois,
# então só são comparados quando a partida já tem o arquivo.
for adapter in beam_input lora_radio nvs_config wifi_link portal_server; do
    for file in "src/$adapter.h" "src/$adapter.cpp"; do
        if [ -e "$A/$file" ]; then files+=("$file"); fi
    done
done

status=0
for file in "${files[@]}"; do
    if ! cmp -s "$A/$file" "$B/$file"; then
        echo "diferente ou ausente: $file" >&2
        status=1
    fi
done
[ "$status" -eq 0 ] && echo "cópias iguais: ${#files[@]} arquivos"
exit "$status"
