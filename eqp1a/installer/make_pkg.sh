#!/usr/bin/env bash
# ===========================================================================
#  OH EQP-1A — 生成 macOS .pkg 安装包（在 Mac 上运行，需先跑构建）
#  产物: OH-EQP1A-1.0.0-macOS.pkg
#        AU   -> /Library/Audio/Plug-Ins/Components
#        AAX  -> /Library/Application Support/Avid/Audio/Plug-Ins
#        VST3 -> /Library/Audio/Plug-Ins/VST3
#  依赖: pkgbuild / productbuild（macOS 自带，Xcode CLT）
#  可选签名: 设置 MACOS_INSTALLER_IDENTITY + KEYCHAIN_PATH 时自动 productsign
#  bash 3.2 兼容（用 case + 普通数组，不用关联数组）
# ===========================================================================
set -uo pipefail

PROJ="$(cd "$(dirname "$0")/.." && pwd)"
APP_NAME="OH EQP-1A"

VERSION="${VERSION:-}"
if [ -z "$VERSION" ]; then
    VERSION="$(grep -Eo 'project\([^)]*VERSION[[:space:]]+[0-9]+\.[0-9]+\.[0-9]+' "$PROJ/CMakeLists.txt" 2>/dev/null \
              | grep -Eo '[0-9]+\.[0-9]+\.[0-9]+' | head -1)"
fi
VERSION="${VERSION:-1.0.0}"
PKG="$PROJ/OH-EQP1A-${VERSION}-macOS.pkg"

ext_of() { case "$1" in AU) echo "component";; AAX) echo "aaxplugin";; VST3) echo "vst3";; *) echo "";; esac; }
loc_of() {
    case "$1" in
        AU)   echo "/Library/Audio/Plug-Ins/Components" ;;
        AAX)  echo "/Library/Application Support/Avid/Audio/Plug-Ins" ;;
        VST3) echo "/Library/Audio/Plug-Ins/VST3" ;;
        *)    echo "" ;;
    esac
}
id_of() {
    case "$1" in
        AU)   echo "audio.oh.eqp1a.au" ;;
        AAX)  echo "audio.oh.eqp1a.aax" ;;
        VST3) echo "audio.oh.eqp1a.vst3" ;;
        *)    echo "" ;;
    esac
}

FMTS=(AU AAX VST3)
BUILD=""
for CAND in "$PROJ/build_mac" "$PROJ/build"; do
    if [ -d "$CAND/OhEq_artefacts/Release" ]; then BUILD="$CAND"; break; fi
done
if [ -z "$BUILD" ]; then
    echo "[X] 未找到构建产物目录（期望 build_mac/OhEq_artefacts/Release）。请先构建。"
    exit 1
fi
ART="$BUILD/OhEq_artefacts/Release"
echo "[*] 产物目录: $ART"

PKGDIR="$BUILD/pkg_components"
rm -rf "$PKGDIR"
mkdir -p "$PKGDIR"

PKGLIST=()
MISSING=()
for F in "${FMTS[@]}"; do
    EXT="$(ext_of "$F")"; LOC="$(loc_of "$F")"; ID="$(id_of "$F")"
    SRC="$ART/$F/$APP_NAME.$EXT"
    if [ ! -e "$SRC" ]; then
        MISSING+=("$F"); echo "[!] 未找到 $F 产物: $SRC"; continue
    fi
    echo "[*] 处理 $F: $SRC"
    STAGE="$PKGDIR/stage_$F"
    rm -rf "$STAGE"; mkdir -p "$STAGE"
    cp -R "$SRC" "$STAGE/"
    sudo chown -R root:wheel "$STAGE/$APP_NAME.$EXT" 2>/dev/null || \
        echo "    [!] sudo chown 失败（非致命）"
    OUT="$PKGDIR/OH-EQP1A-${F}.pkg"
    if pkgbuild --component "$STAGE/$APP_NAME.$EXT" \
                --install-location "$LOC" \
                --ownership preserve \
                --identifier "$ID" \
                --version "$VERSION" \
                "$OUT"; then
        PKGLIST+=("$OUT"); echo "    [+] 组件包 -> $LOC"
    else
        echo "[X] 组件包构建失败: $F"; exit 1
    fi
done

if [ ${#PKGLIST[@]} -eq 0 ]; then
    echo "[X] 没有任何插件产物，无法打包 PKG。"; exit 1
fi
if [ ${#MISSING[@]} -gt 0 ]; then
    echo "[!!] 警告：以下格式缺失，PKG 中不含：${MISSING[*]}"
fi

ARGS=()
for p in "${PKGLIST[@]}"; do ARGS+=(--package "$p"); done
rm -f "$PKG"
if ! productbuild "${ARGS[@]}" "$PKG"; then
    echo "[X] productbuild 合并失败"; exit 1
fi

if [ -n "${MACOS_INSTALLER_IDENTITY:-}" ] && [ -n "${KEYCHAIN_PATH:-}" ]; then
    echo "[*] productsign 身份 '$MACOS_INSTALLER_IDENTITY' ..."
    SIGN_ARGS=(--sign "$MACOS_INSTALLER_IDENTITY" --keychain "$KEYCHAIN_PATH")
    if productsign "${SIGN_ARGS[@]}" "$PKG" "$PKG.signed"; then
        mv "$PKG.signed" "$PKG"; echo "    [+] PKG 已签名"
    else
        echo "    [!] productsign 失败，保留未签名 PKG"
    fi
else
    echo "[*] 未配置 MACOS_INSTALLER_IDENTITY，跳过 PKG 签名"
fi

shasum -a 256 "$PKG" > "$PKG.sha256"
rm -rf "$PKGDIR" 2>/dev/null || true
echo
echo "=== 已生成: $PKG ==="
