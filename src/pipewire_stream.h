#ifndef PIPEWIRE_GD_STREAM_H
#define PIPEWIRE_GD_STREAM_H

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>

// Forward declarations to avoid including PipeWire headers here
struct pw_thread_loop;
struct pw_stream;
struct pw_core;
struct pw_registry;

namespace godot {

class PipeWireStream : public RefCounted {
    GDCLASS(PipeWireStream, RefCounted)

private:
    struct pw_thread_loop *thread_loop;
    struct pw_stream *stream;
    struct pw_core *core;
    struct pw_registry *registry;
    
    void *stream_data;  // Opaque pointer to StreamData
    
    bool initialized;
    bool is_sender;
    int width;
    int height;
    String stream_name;

public:
    PipeWireStream();
    ~PipeWireStream();

    // Sender API
    bool create_sender(const String &name, int w, int h);
    bool send_image(const Ref<Image> &image);
    void release_sender();
    
    // Receiver API
    bool create_receiver(const String &sender_name = "");
    Ref<Image> receive_image();
    PackedStringArray get_sender_list();
    void release_receiver();
    
    // Common API
    bool is_initialized() const { return initialized; }
    int get_width() const { return width; }
    int get_height() const { return height; }
    String get_stream_name() const { return stream_name; }

protected:
    static void _bind_methods();
};

} // namespace godot

#endif // PIPEWIRE_GD_STREAM_H
