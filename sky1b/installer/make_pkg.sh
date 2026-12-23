#!/usr/bin/env bash
# OH SKY 1B — macOS .pkg 安装包（AU + AAX + VST3）
set -uo pipefail
PROJ="$(cd "$(dirname "$0")/.." && pwd)"
APP_NAME="OH SKY 1B"
VERSION="${VERSION:-1.0.1}"
PKG="$PROJ/OH-SKY-1B-${VERSION}-macOS.pkg"

ext_of() { case "$1" in AU) echo "component";; AAX) echo "aaxplugin";; VST3) echo "vst3";; *) echo "";; esac; }
loc_of() {
  case "$1" in
    AU)   echo "/Library/Audio/Plug-Ins/Components" ;;
    AAX)  echo "/Library/Application Support/Avid/Audio/Plug-Ins" ;;
    VST3) echo "/Library/Audio/Plug-Ins/VST3" ;;
  esac
}
id_of() {
  case "$1" in
    AU)   echo "com.ohaudio.sky1b.au" ;;
    AAX)  echo "com.ohaudio.sky1b.aax" ;;
    VST3) echo "com.ohaudio.sky1b.vst3" ;;
  esac
}

FMTS=(AU AAX VST3)
BUILD=""
for CAND in "$PROJ/build_mac" "$PROJ/build"; do
  if [ -d "$CAND/Sky1B_artefacts/Release" ]; then BUILD="$CAND"; break; fi
done
if [ -z "$BUILD" ]; then echo "[X] 未找到构建产物目录"; exit 1; fi
ART="$BUILD/Sky1B_artefacts/Release"
echo "[*] 产物目录: $ART"
PKGDIR="$BUILD/pkg_components"
rm -rf "$PKGDIR"; mkdir -p "$PKGDIR"
PKGLIST=(); MISSING=()
for F in "${FMTS[@]}"; do
  EXT="$(ext_of "$F")"; LOC="$(loc_of "$F")"; ID="$(id_of "$F")"
  SRC="$ART/$F/$APP_NAME.$EXT"
  if [ ! -e "$SRC" ]; then MISSING+=("$F"); echo "[!] 缺失 $F: $SRC"; continue; fi
  STAGE="$PKGDIR/stage_$F"; rm -rf "$STAGE"; mkdir -p "$STAGE"
  cp -R "$SRC" "$STAGE/"
  sudo chown -R root:wheel "$STAGE/$APP_NAME.$EXT" 2>/dev/null || true
  OUT="$PKGDIR/OH-SKY-1B-${F}.pkg"
  if pkgbuild --component "$STAGE/$APP_NAME.$EXT" --install-location "$LOC" \
      --ownership preserve --identifier "$ID" --version "$VERSION" "$OUT"; then
    PKGLIST+=("$OUT"); echo "    [+] $F -> $LOC"
  else echo "[X] 组件包失败: $F"; exit 1; fi
done
if [ ${#PKGLIST[@]} -eq 0 ]; then echo "[X] 无插件产物"; exit 1; fi
if [ ${#MISSING[@]} -gt 0 ]; then echo "[!!] 缺失格式: ${MISSING[*]}"; fi
ARGS=(); for p in "${PKGLIST[@]}"; do ARGS+=(--package "$p"); done
rm -f "$PKG"
if ! productbuild "${ARGS[@]}" "$PKG"; then echo "[X] productbuild 失败"; exit 1; fi
if [ -n "${MACOS_INSTALLER_IDENTITY:-}" ] && [ -n "${KEYCHAIN_PATH:-}" ]; then
  if productsign --sign "$MACOS_INSTALLER_IDENTITY" --keychain "$KEYCHAIN_PATH" "$PKG" "$PKG.signed"; then
    mv "$PKG.signed" "$PKG"; echo "    [+] PKG 已签名"
  else echo "    [!] productsign 失败"; fi
fi
shasum -a 256 "$PKG" > "$PKG.sha256"
rm -rf "$PKGDIR" 2>/dev/null || true
echo "=== 已生成: $PKG ==="
