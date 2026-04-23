#!/bin/bash

# M1 SiN360 Version Update Script
# Updates version in version.h and syncs all related files

set -e

VERSION_FILE="version.h"

echo "=================================================="
echo "    MonstaTek M1 Version Update Tool"
echo "=================================================="
echo ""

# Display current version
if [ -f "$VERSION_FILE" ]; then
    CURRENT_MAJOR=$(grep '#define M1_VERSION_MAJOR' "$VERSION_FILE" | awk '{print $3}')
    CURRENT_MINOR=$(grep '#define M1_VERSION_MINOR' "$VERSION_FILE" | awk '{print $3}')  
    CURRENT_BUILD=$(grep '#define M1_VERSION_BUILD' "$VERSION_FILE" | awk '{print $3}')
    CURRENT_RC=$(grep '#define M1_VERSION_RC' "$VERSION_FILE" | awk '{print $3}')
    echo "📋 Current version: v${CURRENT_MAJOR}.${CURRENT_MINOR}.${CURRENT_BUILD}.${CURRENT_RC}"
else
    echo "❌ Error: $VERSION_FILE not found"
    exit 1
fi

echo ""

# Check for command line arguments
if [ $# -eq 4 ]; then
    NEW_MAJOR=$1
    NEW_MINOR=$2
    NEW_BUILD=$3
    NEW_RC=$4
else
    # Interactive mode
    echo "Enter new version components (or press Enter to keep current):"
    
    read -p "Major [$CURRENT_MAJOR]: " NEW_MAJOR
    NEW_MAJOR=${NEW_MAJOR:-$CURRENT_MAJOR}
    
    read -p "Minor [$CURRENT_MINOR]: " NEW_MINOR
    NEW_MINOR=${NEW_MINOR:-$CURRENT_MINOR}
    
    read -p "Build [$CURRENT_BUILD]: " NEW_BUILD
    NEW_BUILD=${NEW_BUILD:-$CURRENT_BUILD}
    
    read -p "RC [$CURRENT_RC]: " NEW_RC
    NEW_RC=${NEW_RC:-$CURRENT_RC}
fi

NEW_VERSION="${NEW_MAJOR}.${NEW_MINOR}.${NEW_BUILD}.${NEW_RC}"

echo ""
echo "🎯 Updating to version: v${NEW_VERSION}"

# Update version.h
sed -i "s/#define M1_VERSION_MAJOR.*/#define M1_VERSION_MAJOR    $NEW_MAJOR/" "$VERSION_FILE"
sed -i "s/#define M1_VERSION_MINOR.*/#define M1_VERSION_MINOR    $NEW_MINOR/" "$VERSION_FILE"  
sed -i "s/#define M1_VERSION_BUILD.*/#define M1_VERSION_BUILD    $NEW_BUILD/" "$VERSION_FILE"
sed -i "s/#define M1_VERSION_RC.*/#define M1_VERSION_RC       $NEW_RC/" "$VERSION_FILE"
sed -i "s/#define M1_VERSION_STRING.*/#define M1_VERSION_STRING   \"$NEW_VERSION\"/" "$VERSION_FILE"

echo "✅ Updated $VERSION_FILE"

# Sync all related files
if [ -f "./sync_version.sh" ]; then
    echo ""
    ./sync_version.sh
fi

echo "" 
echo "🎉 Version update complete!"
echo "   Next firmware build will display: v${NEW_VERSION}"
echo "   To build: ./build_hotel_cloner.sh"