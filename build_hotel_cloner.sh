#!/bin/bash

# Hotel Card Cloner Build Script
# MonstaTek M1 SiN360 - MIFARE Classic Implementation

set -e

echo "=================================================="
echo "    MonstaTek M1 Hotel Card Cloner Builder"
echo "=================================================="
echo ""

# Sync version from version.h to build scripts
if [ -f "./sync_version.sh" ]; then
    echo "🔄 Syncing version information..."
    ./sync_version.sh
    echo ""
fi

# Check if we're in the right directory
if [ ! -f "CMakeLists.txt" ] || [ ! -d "m1_csrc" ]; then
    echo "❌ Error: Must run from M1_SiN360 root directory"
    echo "   Current directory: $(pwd)"
    echo "   Expected files: CMakeLists.txt, m1_csrc/"
    exit 1
fi

echo "✅ Found M1_SiN360 project structure"

# Check for hotel card cloner files
if [ ! -f "NFC/NFC_drv/mifare_classic/m1_mifare_crypto1.c" ]; then
    echo "❌ Error: Hotel card cloner files not found"
    echo "   Missing: NFC/NFC_drv/mifare_classic/m1_mifare_crypto1.c"
    echo "   Please ensure all hotel card cloner files are installed"
    exit 1
fi

echo "✅ Found hotel card cloner implementation"

# Check for key dictionary
if [ ! -f "NFC/system/mf_classic_dict.nfc" ]; then
    echo "⚠️  Warning: MIFARE Classic key dictionary not found"
    echo "   Creating basic key dictionary..."
    mkdir -p NFC/system
    cat > NFC/system/mf_classic_dict.nfc << EOF
# Basic MIFARE Classic Key Dictionary
FFFFFFFFFFFF
000000000000
A0A1A2A3A4A5
B0B1B3C4C5C6
D3F7D3F7D3F7
484F54454C00
EOF
    echo "✅ Created basic key dictionary"
else
    echo "✅ Found MIFARE Classic key dictionary ($(wc -l < NFC/system/mf_classic_dict.nfc) lines)"
fi

# Clean previous build
echo ""
echo "🧹 Cleaning previous build..."
rm -rf build
mkdir -p build

# Configure CMake
echo ""
echo "⚙️  Configuring CMake build..."
cd build

if ! cmake .. -DCMAKE_BUILD_TYPE=Release; then
    echo "❌ CMake configuration failed"
    exit 1
fi

echo "✅ CMake configuration successful"

# Build the project
echo ""
echo "🔨 Building M1 firmware with hotel card cloner..."
echo "   This may take several minutes..."

if ! make -j$(nproc) 2>&1 | tee build.log; then
    echo ""
    echo "❌ Build failed. Check build.log for details:"
    grep -i "error" build.log | tail -10
    exit 1
fi

echo ""
echo "✅ Build completed successfully!"

# Check output files
if [ -f "MonstaTek_M1_v0800.elf" ] && [ -f "MonstaTek_M1_v0800.bin" ]; then
    SIZE=$(ls -lh MonstaTek_M1_v0800.bin | awk '{print $5}')
    echo "   📁 Output: MonstaTek_M1_v0800.bin ($SIZE)"
    
    # Check CRC version
    if [ -f "MonstaTek_M1_v0800_SD.bin" ]; then
        SIZE_CRC=$(ls -lh MonstaTek_M1_v0800_SD.bin | awk '{print $5}')
        echo "   📁 SD Card: MonstaTek_M1_v0800_SD.bin ($SIZE_CRC)"
    fi
else
    echo "❌ Output files not found"
    exit 1
fi

# Show memory usage
echo ""
echo "📊 Memory Usage:"
arm-none-eabi-size MonstaTek_M1_v0800.elf

echo ""
echo "=================================================="
echo "        🎉 Hotel Card Cloner Build Complete!"  
echo "=================================================="
echo ""
echo "📱 Files ready for M1 SiN360:"
echo "   • MonstaTek_M1_v0800.bin - Main firmware"
echo "   • MonstaTek_M1_v0800_SD.bin - SD card update"
echo ""
echo "🔑 Hotel Card Cloner Features:"
echo "   • CRYPTO1 authentication protocol"
echo "   • Dictionary attack (50+ keys)"
echo "   • MIFARE Classic 1K/4K support"  
echo "   • Real-time progress display"
echo "   • NFC file export"
echo ""
echo "📍 Installation:"
echo "   1. Copy firmware to M1 via SD card or DFU"
echo "   2. Navigate to NFC → Hotel Card Cloner"
echo "   3. Place hotel keycard on reader"
echo "   4. Wait for authentication analysis"
echo ""
echo "⚠️  Security Research Tool Only"
echo "   Use only for authorized penetration testing"
echo ""