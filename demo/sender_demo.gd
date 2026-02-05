extends Control

var sender: PipeWireStream
var frame_image: Image
var frame_buffer: PackedByteArray
var frame_count := 0
const STREAM_WIDTH := 1920
const STREAM_HEIGHT := 1080
@onready var status_label: Label = $VBoxContainer/Status
@onready var instructions_label: Label = $VBoxContainer/Instructions

func _ready():

	status_label.text = "Initializing PipeWire sender..."
	set_process(true)
	
	# Create sender
	sender = PipeWireStream.new()
	var success = sender.create_sender("godot-demo-sender", STREAM_WIDTH, STREAM_HEIGHT)
	
	if success:
		status_label.text = "✓ PipeWire sender created: godot-demo-sender (1920x1080)"
		instructions_label.text = """
View this stream with:

gst-launch-1.0 pipewiresrc path=godot-demo-sender ! videoconvert ! autovideosink

or

ffplay -f pipewire -i godot-demo-sender

or open qpwgraph and connect the nodes visually
"""
		frame_image = Image.create(STREAM_WIDTH, STREAM_HEIGHT, false, Image.FORMAT_RGBA8)
		frame_buffer = PackedByteArray()
		frame_buffer.resize(STREAM_WIDTH * STREAM_HEIGHT * 4)
	else:
		status_label.text = "✗ Failed to create sender. Check console for errors."
		instructions_label.text = """
Make sure PipeWire is running:
systemctl --user status pipewire

And that you have the development files installed:
- Arch: sudo pacman -S pipewire
- Fedora: sudo dnf install pipewire-devel
- Ubuntu: sudo apt install libpipewire-0.3-dev
"""

func _process(_delta):
	if sender == null or !sender.is_initialized():
		return
	if frame_image == null or frame_buffer.is_empty():
		return
	if frame_count == 0:
		print("PipeWire demo: starting frame updates")
	elif frame_count % 60 == 0:
		print("PipeWire demo: sent frames=", frame_count)

	# Simple moving gradient test pattern.
	var i := 0
	for y in range(STREAM_HEIGHT):
		for x in range(STREAM_WIDTH):
			var r := (x + frame_count) & 0xFF
			var g := (y + frame_count) & 0xFF
			var b := (x + y + frame_count) & 0xFF
			frame_buffer[i] = r
			frame_buffer[i + 1] = g
			frame_buffer[i + 2] = b
			frame_buffer[i + 3] = 255
			i += 4

	frame_image.set_data(STREAM_WIDTH, STREAM_HEIGHT, false, Image.FORMAT_RGBA8, frame_buffer)
	sender.send_image(frame_image)
	frame_count += 1

func _exit_tree():
	if sender:
		sender.release_sender()
		print("Sender released")
