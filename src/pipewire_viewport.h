#ifndef PIPEWIRE_GD_VIEWPORT_H
#define PIPEWIRE_GD_VIEWPORT_H

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/sub_viewport.hpp>
#include <godot_cpp/classes/viewport_texture.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "pipewire_stream.h"

using namespace godot;

class PipeWireViewport : public SubViewport {
    GDCLASS(PipeWireViewport, SubViewport);

private:
    Ref<PipeWireStream> pipewire;
    String sender_name;

    void poll_server();

protected:
    static void _bind_methods();
    void _notification(int p_what);

public:
    PipeWireViewport();
    ~PipeWireViewport();

    void set_sender_name(String name);
    String get_sender_name() const;
};

#endif // PIPEWIRE_GD_VIEWPORT_H
