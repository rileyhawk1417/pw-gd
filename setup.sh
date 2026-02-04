#!/bin/bash
set -e

echo "======================================"
echo "Setting up PipeWire-GD project"
echo "======================================"
echo ""

# Check if we're in the right directory
if [ ! -f "SConstruct" ]; then
    echo "ERROR: Please run this script from the project root directory"
    exit 1
fi

# Check git
if ! command -v git &> /dev/null; then
    echo "ERROR: git not found. Please install git."
    exit 1
fi

# Initialize godot-cpp submodule
if [ ! -d "godot-cpp" ]; then
    echo "Cloning godot-cpp..."
    git clone https://github.com/godotengine/godot-cpp.git -b 4.3
    echo "✓ godot-cpp cloned"
else
    echo "✓ godot-cpp already exists"
fi

echo ""
echo "======================================"
echo "Project setup complete!"
echo "======================================"
echo ""
echo "Next steps:"
echo "1. Run ./build.sh to build the extension"
echo "2. Run 'cd demo && godot4 project.godot' to test"
echo ""
