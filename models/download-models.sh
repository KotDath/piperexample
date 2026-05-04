#!/bin/bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
MODELS_DIR="$SCRIPT_DIR"

echo "Downloading Russian voice model (ruslan-medium)..."

wget -q --show-progress \
    "https://huggingface.co/rhasspy/piper-voices/resolve/v1.0.0/ru/ru_RU/ruslan/medium/ru_RU-ruslan-medium.onnx" \
    -O "$MODELS_DIR/ru_RU-ruslan-medium.onnx"

wget -q --show-progress \
    "https://huggingface.co/rhasspy/piper-voices/resolve/v1.0.0/ru/ru_RU/ruslan/medium/ru_RU-ruslan-medium.onnx.json" \
    -O "$MODELS_DIR/ru_RU-ruslan-medium.onnx.json"

echo "Downloading espeak-ng data files..."

ESPEAK_TEMP=$(mktemp -d)
trap 'rm -rf "$ESPEAK_TEMP"' EXIT

wget -q --show-progress \
    "https://github.com/espeak-ng/espeak-ng/archive/refs/tags/1.52.tar.gz" \
    -O "$ESPEAK_TEMP/espeak-ng-1.52.tar.gz"

tar -xzf "$ESPEAK_TEMP/espeak-ng-1.52.tar.gz" -C "$ESPEAK_TEMP"

cp -r "$ESPEAK_TEMP/espeak-ng-1.52/espeak-ng-data" "$MODELS_DIR/"

echo "Done! Files in $MODELS_DIR:"
ls -la "$MODELS_DIR"
