#!/usr/bin/env bash
# A chegada não chama a API (CFG-13): falha se o firmware usar cliente HTTP ou as constantes
# da API. Comentários não contam.
set -u
cd "$(dirname "$0")/.."

B=firmware/arrival-devkit
pattern='HTTPClient|WiFiClientSecure|esp_http_client|API_BASE_URL|API_DEVICE_KEY|API_ROOT_CA'

status=0
checked=0
while IFS= read -r file; do
    checked=$((checked + 1))
    if sed 's://.*$::' "$file" | grep -nE "$pattern" | sed "s|^|$file:|" | grep . >&2; then
        status=1
    fi
done < <(find "$B/src" "$B/lib" "$B/include" -type f \( -name '*.h' -o -name '*.cpp' \))

if [ "$checked" -eq 0 ]; then
    echo "nenhum arquivo da chegada encontrado" >&2
    exit 1
fi
[ "$status" -eq 0 ] && echo "chegada sem API: $checked arquivos"
exit "$status"
