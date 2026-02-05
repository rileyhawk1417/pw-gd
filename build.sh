#!/bin/bash
set -e

echo "======================================"
echo "Building PipeWire-GD for Godot 4"
echo "======================================"
echo ""

# Check dependencies
echo "Checking dependencies..."

if ! command -v scons &> /dev/null; then
    echo "ERROR: scons not found. Install with:"
    echo "  Arch: sudo pacman -S scons"
    echo "  Fedora: sudo dnf install scons"
    echo "  Ubuntu: sudo apt install scons"
    exit 1
fi

if ! pkg-config --exists libpipewire-0.3; then
    echo "ERROR: PipeWire development files not found. Install with:"
    echo "  Arch: sudo pacman -S pipewire"
    echo "  Fedora: sudo dnf install pipewire-devel"
    echo "  Ubuntu: sudo apt install libpipewire-0.3-dev"
    exit 1
fi

echo "✓ All dependencies found"
echo ""

# Initialize submodules if not already done
if [ ! -d "godot-cpp/.git" ]; then
    echo "Initializing godot-cpp submodule..."
    git submodule update --init --recursive
    echo ""
fi

# Build godot-cpp
echo "======================================"
echo "Building godot-cpp..."
echo "======================================"
cd godot-cpp

if [ ! -f "bin/libgodot-cpp.linux.template_debug.x86_64.a" ]; then
    echo "Building debug version..."
    scons platform=linux target=template_debug -j$(nproc)
fi

if [ ! -f "bin/libgodot-cpp.linux.template_release.x86_64.a" ]; then
    echo "Building release version..."
    scons platform=linux target=template_release -j$(nproc)
fi

cd ..
echo "✓ godot-cpp built successfully"
echo ""

# Build PipeWire-GD
echo "======================================"
echo "Building PipeWire-GD..."
echo "======================================"

echo "Building debug version..."
scons platform=linux target=template_debug -j$(nproc)

echo "Building release version..."
scons platform=linux target=template_release -j$(nproc)

echo ""
echo "======================================"
echo "Build complete!"
echo "======================================"
echo ""
echo "Library files are in demo/bin/"
echo ""
echo "To use in your Godot project:"
echo "1. Copy demo/bin/ to your_project/addons/pipewire_gd/bin/"
echo "2. Copy demo/pipewire_gd.gdextension to your_project/addons/pipewire_gd/"
echo "3. Restart Godot"
echo ""
echo "To test the demo:"
echo "cd demo && godot4 project.godot"
