#!/usr/bin/env bash

echo "Package"
if ! command -v dmgbuild >/dev/null; then
    echo "Missing dmgbuild. Install with uv tool install dmgbuild" >&2
    exit 1
fi
trap 'echo Package failed; exit 1' ERR

APP_NAME="MuseScore Studio"
VOL_NAME="MuseScore-Studio"
DO_SIGN=false
APPLE_TEAM_ID=""
APPLE_USERNAME=""
APPLE_PASSWORD=""

while [[ "$#" -gt 0 ]]; do
    case $1 in
        --app-name) APP_NAME="$2"; shift ;;
        --vol-name) VOL_NAME="$2"; shift ;;
        --sign) DO_SIGN=true ;;
        --team-id) APPLE_TEAM_ID="$2"; shift ;;
        --user) APPLE_USERNAME="$2"; shift ;;
        --password) APPLE_PASSWORD="$2"; shift ;;
        *) echo "Unknown parameter passed: $1"; exit 1 ;;
    esac
    shift
done

SIGN_IDENTITY=${SIGN_IDENTITY:-"Developer ID Application: MuseScore"}

################################################################
# Deploy
################################################################

APP_PATH=applebuild/mscore.app

echo "otool -L pre-macdeployqt"
otool -L ${APP_PATH}/Contents/MacOS/mscore

echo "macdeployqt"
if $DO_SIGN; then
    sign_args="-sign-for-notarization=${SIGN_IDENTITY}"
else
    sign_args=""
fi
APPEX="${APP_PATH}/Contents/PlugIns/MuseScoreQuickLookPreviewExtension.appex"
appex_args=""
if [ -d "$APPEX" ]; then
    appex_args="-executable=${APPEX}/Contents/MacOS/MuseScoreQuickLookPreviewExtension"
fi
macdeployqt ${APP_PATH} \
    -verbose=2 \
    -qmldir=. \
    ${appex_args:+"${appex_args}"} \
    ${sign_args:+"${sign_args}"}

# Remove the Qt parts macdeployqt copies in that the app never loads: control styles of other platforms, and SQL
for style in Imagine Material Universal FluentWinUI3; do
    rm -rf "${APP_PATH}"/Contents/Frameworks/QtQuickControls2${style}*.framework
    rm -f "${APP_PATH}"/Contents/PlugIns/quick/libqtquickcontrols2"$(echo "$style" | tr '[:upper:]' '[:lower:]')"*.dylib
    rm -rf "${APP_PATH}/Contents/Resources/qml/QtQuick/Controls/${style}"
done
rm -rf "${APP_PATH}/Contents/Resources/qml/QtQuick/Controls/iOS" "${APP_PATH}/Contents/Resources/qml/QtQuick/LocalStorage"
rm -rf "${APP_PATH}/Contents/Frameworks/QtSql.framework" "${APP_PATH}/Contents/Frameworks/QtQmlLocalStorage.framework" "${APP_PATH}/Contents/PlugIns/sqldrivers"
rm -f "${APP_PATH}/Contents/PlugIns/quick/libqmllocalstorageplugin.dylib"

echo "otool -L post-macdeployqt"
otool -L ${APP_PATH}/Contents/MacOS/mscore

# Remove dSYM files
echo "Remove dSYM files"
find ${APP_PATH}/Contents -type d -name "*.dSYM" -exec rm -r {} +

# Rename Resources/qml to Resources/qml_mu. This way, VST3 plugins that also use QML
# won't find these QML files, to prevent crashes because of conflicts.
# https://github.com/musescore/MuseScore/issues/21372
# https://github.com/musescore/MuseScore/issues/24331
echo "Rename Resources/qml to Resources/qml_mu"
mv ${APP_PATH}/Contents/Resources/qml ${APP_PATH}/Contents/Resources/qml_mu
sed -i '' 's:Resources/qml:Resources/qml_mu:g' ${APP_PATH}/Contents/Resources/qt.conf

if $DO_SIGN; then
    (
        set -o pipefail
        nested_sign=(codesign --force --timestamp --options runtime -s "${SIGN_IDENTITY}")
        find "${APP_PATH}/Contents" -depth \( -type f -o -type d \) -print0 |
            while IFS= read -r -d '' item; do
                if [ -f "$item" ]; then
                    kind=$(file -b "$item") || exit 1
                    if [[ "$item" == */Contents/MacOS/* ]]; then
                        plist="${item%/MacOS/*}/Info.plist"
                        executable=$(/usr/libexec/PlistBuddy -c 'Print :CFBundleExecutable' "$plist") || exit 1
                        if [ "$item" = "${plist%/*}/MacOS/$executable" ]; then
                            continue
                        fi
                    fi
                    case "$kind" in
                        Mach-O*) "${nested_sign[@]}" "$item" || exit 1 ;;
                    esac
                elif [ "$item" = "$APPEX" ]; then
                    "${nested_sign[@]}" --entitlements "src/macos_integration/entitlements.plist" "$item" || exit 1
                elif [[ "$item" == *.framework || -f "$item/Contents/Info.plist" ]]; then
                    "${nested_sign[@]}" "$item" || exit 1
                fi
            done
    )

    # Re-sign main app after removing dSYM files and renaming qml folder
    echo "Re-sign main app"
    codesign --force \
        --options runtime \
        --entitlements "buildscripts/packaging/macOS/entitlements.plist" \
        --timestamp -s "${SIGN_IDENTITY}" \
        "${APP_PATH}"

    echo "Codesign verify"
    codesign --verify --deep --strict --verbose=2 "${APP_PATH}"

    # Notarize and staple the .app before sealing the DMG
    if [ -n "$NOTARY_KEY" ] || { [ -n "$APPLE_USERNAME" ] && [ -n "$APPLE_PASSWORD" ]; }; then
        APP_ZIP="applebuild/app-notarization.zip"
        rm -f "$APP_ZIP"
        ditto -c -k --keepParent "${APP_PATH}" "$APP_ZIP"
        if [ -n "$NOTARY_KEY" ]; then
            xcrun notarytool submit "$APP_ZIP" \
                --key "$NOTARY_KEY" \
                --key-id "$NOTARY_KEY_ID" \
                --issuer "$NOTARY_ISSUER" \
                --wait
        else
            xcrun notarytool submit "$APP_ZIP" \
                --apple-id "$APPLE_USERNAME" \
                --team-id "$APPLE_TEAM_ID" \
                --password "$APPLE_PASSWORD" \
                --wait
        fi
        xcrun stapler staple "${APP_PATH}"
        xcrun stapler validate "${APP_PATH}"
        rm -f "$APP_ZIP"
    fi

    echo "spctl"
    spctl --assess --type execute -vvv "${APP_PATH}"
else
    echo "Skipping code signing"
fi

################################################################
# Create DMG
################################################################

DMG_NAME="${VOL_NAME}-uncompressed.dmg"
COMPRESSED_DMG_NAME="${VOL_NAME}.dmg"

rm -f "applebuild/${COMPRESSED_DMG_NAME}"

APP_NAME="$APP_NAME" APP_PATH="$APP_PATH" dmgbuild -s buildscripts/packaging/macOS/dmg_settings.py \
    "$VOL_NAME" "applebuild/$DMG_NAME"

# Convert the disk image to read-only
hdiutil convert "applebuild/${DMG_NAME}" -format UDBZ -o "applebuild/${COMPRESSED_DMG_NAME}"

if $DO_SIGN; then
    echo "Codesign DMG"
    codesign --timestamp \
        -s "${SIGN_IDENTITY}" \
        "applebuild/${COMPRESSED_DMG_NAME}"

    codesign --verify --verbose=2 "applebuild/${COMPRESSED_DMG_NAME}"
fi

shasum -a 256 "applebuild/${COMPRESSED_DMG_NAME}"

rm "applebuild/${DMG_NAME}"
