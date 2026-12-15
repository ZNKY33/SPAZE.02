#!/bin/bash
# Instal·la SPAZE (Audio Unit + VST3) per a l'usuari actual
set -e
cd "$(dirname "$0")"

AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"
VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"
mkdir -p "$AU_DIR" "$VST3_DIR"

echo "Instal·lant SPAZE..."
rm -rf "$AU_DIR/SPAZE.component" "$VST3_DIR/SPAZE.vst3"
cp -R SPAZE.component "$AU_DIR/"
cp -R SPAZE.vst3 "$VST3_DIR/"

# Treu la marca de quarantena (el plugin no està signat amb un compte de desenvolupador d'Apple)
xattr -dr com.apple.quarantine "$AU_DIR/SPAZE.component" 2>/dev/null || true
xattr -dr com.apple.quarantine "$VST3_DIR/SPAZE.vst3" 2>/dev/null || true

# Força macOS a tornar a llegir la llista d'Audio Units
killall -9 AudioComponentRegistrar 2>/dev/null || true

echo ""
echo "Fet! Obre (o reinicia) Logic Pro."
echo "Trobaràs SPAZE a: Audio FX > Audio Units > ZNKY > SPAZE"
echo ""
read -n 1 -s -r -p "Prem qualsevol tecla per tancar..."
