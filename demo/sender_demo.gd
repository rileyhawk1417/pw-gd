extends Control

var sender: PipeWireStream

func _ready():
	$Status.text = "Initializing PipeWire sender..."
	
	# Create sender
	sender = PipeWireStream.new()
	var success = sender.create_sender("godot-demo-sender", 1920, 1080)
	
	if success:
		$Status.text = "✓ PipeWire sender created: godot-demo-sender (1920x1080)"
		$Instructions.text = """
View this stream with:

gst-launch-1.0 pipewiresrc path=godot-demo-sender ! videoconvert ! autovideosink

or

ffplay -f pipewire -i godot-demo-sender

or open qpwgraph and connect the nodes visually
"""
	else:
		$Status.text = "✗ Failed to create sender. Check console for errors."
		$Instructions.text = """
Make sure PipeWire is running:
systemctl --user status pipewire

And that you have the development files installed:
- Arch: sudo pacman -S pipewire
- Fedora: sudo dnf install pipewire-devel
- Ubuntu: sudo apt install libpipewire-0.3-dev
"""

func _exit_tree():
	if sender:
		sender.release_sender()
		print("Sender released")
