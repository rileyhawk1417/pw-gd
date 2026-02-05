#ifndef PIPEWIRE_GD_TEXTURE_H
#define PIPEWIRE_GD_TEXTURE_H

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "pipewire_stream.h"

using namespace godot;

class PipeWireTexture : public ImageTexture {
    GDCLASS(PipeWireTexture, ImageTexture);

private:
    Ref<PipeWireStream> pipewire;
    Ref<Image> image;
    String sender_name;
    bool update_in_editor;

    void rebuild_image(int32_t width, int32_t height);
    void poll_server();

protected:
    static void _bind_methods();

public:
    PipeWireTexture();
    ~PipeWireTexture();

    void set_sender_name(String name);
    String get_sender_name() const;

    void set_update_in_editor(bool enabled);
    bool can_update_in_editor() const;
};

#endif // PIPEWIRE_GD_TEXTURE_H
