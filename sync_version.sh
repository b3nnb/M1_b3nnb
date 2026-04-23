#!/bin/bash

# M1 SiN360 Version Sync Script
# Automatically updates build.sh to use version from version.h

set -e

VERSION_FILE="version.h"
BUILD_FILE="build.sh"

# Check if version.h exists
if [ ! -f "$VERSION_FILE" ]; then
    echo "❌ Error: $VERSION_FILE not found"
    exit 1
fi

# Extract version components from version.h
MAJOR=$(grep '#define M1_VERSION_MAJOR' "$VERSION_FILE" | awk '{print $3}')
MINOR=$(grep '#define M1_VERSION_MINOR' "$VERSION_FILE" | awk '{print $3}')
BUILD=$(grep '#define M1_VERSION_BUILD' "$VERSION_FILE" | awk '{print $3}')
RC=$(grep '#define M1_VERSION_RC' "$VERSION_FILE" | awk '{print $3}')

VERSION_STRING="${MAJOR}.${MINOR}.${BUILD}.${RC}"

echo "📋 Detected version: $VERSION_STRING"

# Update build.sh
if [ -f "$BUILD_FILE" ]; then
    # Create backup
    cp "$BUILD_FILE" "${BUILD_FILE}.bak"
    
    # Update FW_NAME in build.sh
    sed -i "s/FW_NAME=\"M1_SiN360_v[0-9]*\.[0-9]*\.[0-9]*\.[0-9]*\"/FW_NAME=\"M1_SiN360_v${VERSION_STRING}\"/" "$BUILD_FILE"
    echo "✅ Updated $BUILD_FILE with version $VERSION_STRING"
else
    echo "⚠️  Warning: $BUILD_FILE not found, skipping build script update"
fi

# Update hotel cloner build script if it exists
HOTEL_BUILD="build_hotel_cloner.sh"
if [ -f "$HOTEL_BUILD" ]; then
    # Create backup
    cp "$HOTEL_BUILD" "${HOTEL_BUILD}.bak"
    
    # Update version comments or echo statements
    sed -i "s/M1_SiN360_v[0-9]*\.[0-9]*\.[0-9]*\.[0-9]*/M1_SiN360_v${VERSION_STRING}/g" "$HOTEL_BUILD"
    echo "✅ Updated $HOTEL_BUILD with version $VERSION_STRING"
fi

echo "🎯 Version sync complete! Current version: v$VERSION_STRING"
echo "   - Firmware will display: v$VERSION_STRING"  
echo "   - Build output will be: M1_SiN360_v${VERSION_STRING}.bin"