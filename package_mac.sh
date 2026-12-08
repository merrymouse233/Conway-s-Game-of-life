#!/bin/bash
set -e

APP_NAME="ConwayLife.app"
BIN_NAME="ConwayLife"

make all

rm -rf "$APP_NAME"
mkdir -p "$APP_NAME/Contents/MacOS"
mkdir -p "$APP_NAME/Contents/Frameworks"
mkdir -p "$APP_NAME/Contents/Resources"

cp life "$APP_NAME/Contents/MacOS/$BIN_NAME"
cp -R patterns "$APP_NAME/Contents/Resources/patterns"

cat << 'PLIST' > "$APP_NAME/Contents/Info.plist"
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
    <key>CFBundleVersion</key>
    <string>1.0</string>
    <key>CFBundlePackageType</key>
    <string>APPL</string>
    <key>NSHighResolutionCapable</key>
    <true/>
</dict>
</plist>
PLIST

bundle_dylibs() {
    local target="$1"
    for dep in $(otool -L "$target" | awk '/\/opt\/homebrew|\/usr\/local/ {print $1}'); do
        local name=$(basename "$dep")
        local dest="$APP_NAME/Contents/Frameworks/$name"
        if [ ! -f "$dest" ]; then
            cp "$dep" "$dest"
            chmod 755 "$dest"
            install_name_tool -id "@executable_path/../Frameworks/$name" "$dest"
            bundle_dylibs "$dest"
        fi
        install_name_tool -change "$dep" "@executable_path/../Frameworks/$name" "$target"
    done
}

bundle_dylibs "$APP_NAME/Contents/MacOS/$BIN_NAME"
codesign --force --deep --sign - "$APP_NAME"
echo "Done! Opening Finder..."
open .
