#!/bin/bash
set -e
export COPYFILE_DISABLE=1

STAGE_APP="ConwayLife_stage.app"
FINAL_APP="ConwayLife.app"
BIN_NAME="ConwayLife"

g++ -std=c++17 -O3 -Wall \
    -Wl,-headerpad_max_install_names \
    -Wl,-rpath,@executable_path/../Frameworks \
    -I/opt/homebrew/include main.cpp engine.cpp parser.cpp ui.cpp \
    -o life -L/opt/homebrew/lib -lsfml-graphics -lsfml-window -lsfml-system

rm -rf "$STAGE_APP" "$FINAL_APP"
mkdir -p "$STAGE_APP/Contents/MacOS"
mkdir -p "$STAGE_APP/Contents/Frameworks"
mkdir -p "$STAGE_APP/Contents/Resources"

cp life "$STAGE_APP/Contents/MacOS/$BIN_NAME"
chmod 755 "$STAGE_APP/Contents/MacOS/$BIN_NAME"
codesign --remove-signature "$STAGE_APP/Contents/MacOS/$BIN_NAME" 2>/dev/null || true

cp -R patterns "$STAGE_APP/Contents/Resources/patterns"
if [ -f "AppIcon.icns" ]; then
    cp AppIcon.icns "$STAGE_APP/Contents/Resources/AppIcon.icns"
fi

cat << 'PLIST' > "$STAGE_APP/Contents/Info.plist"
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleExecutable</key>
    <string>ConwayLife</string>
    <key>CFBundleIdentifier</key>
    <string>com.merrymouse.conwaylife</string>
    <key>CFBundleName</key>
    <string>ConwayLife</string>
    <key>CFBundleIconFile</key>
    <string>AppIcon</string>
    <key>CFBundleVersion</key>
    <string>1.0</string>
    <key>CFBundlePackageType</key>
    <string>APPL</string>
    <key>NSHighResolutionCapable</key>
    <true/>
</dict>
</plist>
PLIST

find_brew_lib() {
    local lib_name="$1"
    if [ -f "/opt/homebrew/lib/$lib_name" ]; then
        echo "/opt/homebrew/lib/$lib_name"
    else
        find /opt/homebrew/opt -name "$lib_name" 2>/dev/null | head -n 1
    fi
}

bundle_dylibs() {
    local target="$1"
    local is_main="$2"
    local deps
    local dep
    if [ "$is_main" = "1" ]; then
        deps=$(otool -L "$target" | tail -n +2 | awk '{print $1}')
    else
        deps=$(otool -L "$target" | tail -n +3 | awk '{print $1}')
    fi

    for dep in $deps; do
        if [[ "$dep" == /System/* || "$dep" == /usr/lib/* ]]; then
            continue
        fi
        local name
        name=$(basename "$dep")
        local dest="$STAGE_APP/Contents/Frameworks/$name"
        if [ ! -f "$dest" ]; then
            local src=""
            if [ -f "$dep" ]; then
                src="$dep"
            else
                src=$(find_brew_lib "$name")
            fi
            if [ -n "$src" ] && [ -f "$src" ]; then
                cp -L "$src" "$dest"
                chmod 755 "$dest"
                codesign --remove-signature "$dest" 2>/dev/null || true
                install_name_tool -id "@rpath/$name" "$dest"
                bundle_dylibs "$dest" "0"
            fi
        fi
        if [[ "$dep" == /opt/homebrew/* || "$dep" == /usr/local/* || "$dep" == @loader_path/* ]]; then
            install_name_tool -change "$dep" "@rpath/$name" "$target"
        fi
    done
}

bundle_dylibs "$STAGE_APP/Contents/MacOS/$BIN_NAME" "1"

chmod -R u+w "$STAGE_APP"
xattr -cr "$STAGE_APP"

for lib in "$STAGE_APP/Contents/Frameworks/"*.dylib; do
    codesign --force --sign - "$lib"
done
codesign --force --sign - "$STAGE_APP/Contents/MacOS/$BIN_NAME"
codesign --force --sign - "$STAGE_APP"

ditto --norsrc "$STAGE_APP" "$FINAL_APP"
rm -rf "$STAGE_APP"
xattr -cr "$FINAL_APP"
codesign --verify --deep --strict --verbose=2 "$FINAL_APP"
