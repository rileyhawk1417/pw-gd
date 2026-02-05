# PipeWire-GD

**Warning:** This repo was mostly written with claude sonnet 4.5 & gpt 5.2 codex. So it is not perfect but it roughly works. 

Native Linux PipeWire integration for Godot 4. Share video streams between applications using PipeWire.

## Features

- ✅ Send video from Godot to other applications (OBS, other Godot instances, etc.)
- ✅ Receive video from other PipeWire sources (including Windows apps via spout2pw!)
- ✅ Zero-configuration setup
- ✅ Native Linux performance
- ✅ Compatible with spout2pw for Windows app interop

## Requirements

- Linux with PipeWire
- Godot 4.2 or later
- GCC/Clang compiler
- SCons build system

## Quick Start

### 1. Install Dependencies

**Arch Linux:**
```bash
sudo pacman -S pipewire base-devel scons git
```

**Fedora:**
```bash
sudo dnf install pipewire-devel gcc-c++ scons git
```

**Ubuntu/Debian:**
```bash
sudo apt install libpipewire-0.3-dev build-essential scons git
```

### 2. Clone and Build

```bash
git clone --recurse-submodules https://github.com/rileyhawk1417/pipewire-gd.git
cd pipewire-gd
chmod +x build.sh
./build.sh
```

This will:
- Build godot-cpp
- Build the PipeWire-GD extension
- Create binaries in `demo/bin/`

### 3. Test the Demo

```bash
cd demo
godot4 project.godot
```

## Installation in Your Project

1. Copy `demo/bin/` to `your_project/addons/pipewire_gd/bin/`
2. Copy `demo/pipewire_gd.gdextension` to `your_project/addons/pipewire_gd/`
3. Restart Godot
4. The `PipeWireStream` class will be available in GDScript

## Usage

### Sending Video (Godot → Other Apps)

```gdscript
extends Node

var sender: PipeWireStream

func _ready():
    sender = PipeWireStream.new()
    sender.create_sender("my-godot-app", 1920, 1080)
    print("Sender created: ", sender.is_initialized())

func _process(_delta):
    # Example: send the current viewport image each frame (CPU path).
    var img := get_viewport().get_texture().get_image()
    sender.send_image(img)

func _exit_tree():
    if sender:
        sender.release_sender()
```

View the stream in another app:
```bash
# Using gst-launch
gst-launch-1.0 pipewiresrc path=my-godot-app ! videoconvert ! autovideosink

# Using ffplay
ffplay -f pipewire -i my-godot-app

# Or connect visually with qpwgraph
qpwgraph
```

### Receiving Video (Other Apps → Godot)

```gdscript
extends Sprite2D

var receiver: PipeWireStream

func _ready():
    receiver = PipeWireStream.new()
    receiver.create_receiver("some-sender-name")

func _process(_delta):
    var img = receiver.receive_image()
    if img:
        texture = ImageTexture.create_from_image(img)
```

### Helper Classes

```gdscript
# PipeWireViewport: streams a SubViewport each frame
var pw_viewport := PipeWireViewport.new()
pw_viewport.set_sender_name("my-godot-app")

# PipeWireTexture: displays a PipeWire sender as an ImageTexture
var pw_texture := PipeWireTexture.new()
pw_texture.set_sender_name("some-sender-name")
```

### List Available Senders

```bash
# From command line
pw-cli ls Node | grep Video

# Or in Godot
var senders = receiver.get_sender_list()
print(senders)
```

## API Reference

### PipeWireStream

**Sender Methods:**
- `create_sender(name: String, width: int, height: int) -> bool` - Create a video sender
- `send_image(image: Image) -> bool` - Send an image frame (RGBA8)
- `release_sender() -> void` - Close the sender

**Receiver Methods:**
- `create_receiver(sender_name: String = "") -> bool` - Create a video receiver
- `receive_image() -> Image` - Get the latest received frame
- `get_sender_list() -> PackedStringArray` - List available senders (TODO: not yet implemented)
- `release_receiver() -> void` - Close the receiver

**Common Methods:**
- `is_initialized() -> bool` - Check if stream is active
- `get_width() -> int` - Get stream width
- `get_height() -> int` - Get stream height
- `get_stream_name() -> String` - Get stream name

## Compatibility with spout2pw

This plugin is fully compatible with [spout2pw](https://github.com/hoshinolina/spout2pw), which bridges Windows Spout to PipeWire.

This means you can:
- Receive from Windows apps running under Wine/Proton with spout2pw
- Send to Windows apps if they support receiving via spout2pw
- Mix native Linux and Wine apps in the same PipeWire graph

Example workflow:
```
VTube Studio (Windows under Wine) → spout2pw → PipeWire → Your Godot App
```

## Troubleshooting

### "pipewire-0.3 not found" during build

Install PipeWire development files for your distro (see Quick Start section).

### PipeWire service not running

```bash
systemctl --user status pipewire
systemctl --user enable --now pipewire pipewire-pulse wireplumber
```

### Can't see streams

```bash
# List all PipeWire nodes
pw-cli ls Node

# Monitor PipeWire graph
pw-top

# Dump full state
pw-dump
```

### GStreamer test pipelines

```bash
# Basic viewer
gst-launch-1.0 pipewiresrc path=my-godot-app ! videoconvert ! autovideosink

# If negotiation fails, try forcing caps
gst-launch-1.0 pipewiresrc path=my-godot-app ! videoconvert ! \
  video/x-raw,format=RGBA,width=1920,height=1080,framerate=30/1 ! autovideosink
```

### Build errors with godot-cpp

Make sure you cloned with `--recurse-submodules` or run:
```bash
git submodule update --init --recursive
```

## Current Status

**Working:**
- ✅ Sender creation and test pattern
- ✅ Receiver creation and frame reception
- ✅ Thread-safe operation with Godot
- ✅ Format negotiation

**TODO:**
- ⏳ Registry-based sender discovery
- ⏳ GPU zero-copy via DMA-BUF

## Contributing

This project is being provided as is. If you want to take a crack at it knock yourself out, though dont expect much support as its a hobbyist project.

Key areas that need work:
1. Registry discovery for listing available senders
2. Better error handling
3. Performance optimization (it is CPU hungry once its connected to OBS as the sender)

## License

MIT

## Credits

- Inspired by [spout-gd](https://github.com/you-win/spout-gd) by [you-win](https://github.com/you-win) 
- Built with [godot-cpp](https://github.com/godotengine/godot-cpp)
- Uses [PipeWire](https://pipewire.org/)

## See Also

- [spout2pw](https://github.com/hoshinolina/spout2pw) - Spout to PipeWire bridge for Wine
- [obs-pwvideo](https://github.com/hoshinolina/obs-pwvideo) - PipeWire video plugin for OBS
- [Spout](https://spout.zeal.co/) - The original Windows video sharing framework
