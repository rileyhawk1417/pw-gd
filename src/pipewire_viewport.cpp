#include "pipewire_viewport.h"

void PipeWireViewport::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_sender_name", "sender_name"), &PipeWireViewport::set_sender_name);
    ClassDB::bind_method(D_METHOD("get_sender_name"), &PipeWireViewport::get_sender_name);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "sender_name"), "set_sender_name", "get_sender_name");
}

void PipeWireViewport::set_sender_name(String name) {
    sender_name = name;
}

String PipeWireViewport::get_sender_name() const {
    return sender_name;
}

void PipeWireViewport::poll_server() {
    if (is_queued_for_deletion()) {
        return;
    }

    if (!is_inside_tree()) {
        return;
    }

    if (!pipewire.is_valid()) {
        return;
    }

    Vector2i size = get_size();
    if (size.x <= 0 || size.y <= 0) {
        return;
    }

    if (!pipewire->is_initialized() ||
        pipewire->get_stream_name() != sender_name ||
        pipewire->get_width() != size.x ||
        pipewire->get_height() != size.y) {
        pipewire->release_sender();
        pipewire->create_sender(sender_name, size.x, size.y);
    }

    Ref<Image> frame = get_texture()->get_image();
    if (frame.is_null()) {
        return;
    }

    pipewire->send_image(frame);
}

void PipeWireViewport::_notification(int p_what) {
    if (p_what == NOTIFICATION_READY && !Engine::get_singleton()->is_editor_hint()) {
        pipewire = Ref(memnew(PipeWireStream));

        auto update = callable_mp(this, &PipeWireViewport::poll_server);
        RenderingServer::get_singleton()->connect("frame_post_draw", update);
    } else if (p_what == NOTIFICATION_PREDELETE) {
        if (pipewire.is_valid()) {
            pipewire->release_sender();
        }
    }
}

PipeWireViewport::PipeWireViewport() {
    sender_name = String("");
}

PipeWireViewport::~PipeWireViewport() {
    if (pipewire.is_valid()) {
        pipewire->release_sender();
    }
}
