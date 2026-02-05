#include "pipewire_texture.h"

void PipeWireTexture::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_sender_name", "sender_name"), &PipeWireTexture::set_sender_name);
    ClassDB::bind_method(D_METHOD("get_sender_name"), &PipeWireTexture::get_sender_name);
    ADD_PROPERTY(PropertyInfo(Variant::STRING, "sender_name"), "set_sender_name", "get_sender_name");
    ClassDB::bind_method(D_METHOD("set_update_in_editor", "enabled"), &PipeWireTexture::set_update_in_editor);
    ClassDB::bind_method(D_METHOD("can_update_in_editor"), &PipeWireTexture::can_update_in_editor);
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "update_in_editor"), "set_update_in_editor", "can_update_in_editor");
}

void PipeWireTexture::set_sender_name(String name) {
    sender_name = name;

    if (pipewire.is_valid()) {
        pipewire->release_receiver();
        pipewire->create_receiver(sender_name);
        UtilityFunctions::print("[pipewire-gd] connecting to sender ", sender_name);
    }
}

String PipeWireTexture::get_sender_name() const {
    return sender_name;
}

void PipeWireTexture::set_update_in_editor(bool enabled) {
    update_in_editor = enabled;
}

bool PipeWireTexture::can_update_in_editor() const {
    return update_in_editor;
}

void PipeWireTexture::rebuild_image(int32_t width, int32_t height) {
    if (width <= 0 || height <= 0) {
        return;
    }

    UtilityFunctions::print("[pipewire-gd] image dimensions changed ", width, "x", height);

    image = Image::create(width, height, false, Image::FORMAT_RGBA8);
    ImageTexture::set_image(image);
}

void PipeWireTexture::poll_server() {
    if (is_queued_for_deletion()) {
        return;
    }

    if (Engine::get_singleton()->is_editor_hint() && !update_in_editor) {
        return;
    }

    if (!pipewire.is_valid()) {
        return;
    }

    if (!pipewire->is_initialized()) {
        pipewire->create_receiver(sender_name);
    }

    Ref<Image> received = pipewire->receive_image();
    if (received.is_null()) {
        return;
    }

    if (image.is_null() || image->get_width() != received->get_width() || image->get_height() != received->get_height()) {
        image = received;
        ImageTexture::set_image(image);
        return;
    }

    image = received;
    ImageTexture::update(image);
}

PipeWireTexture::PipeWireTexture() {
    pipewire = Ref(memnew(PipeWireStream));
    sender_name = String("");
    update_in_editor = false;
    rebuild_image(1, 1);

    RenderingServer::get_singleton()->texture_set_force_redraw_if_visible(get_rid(), true);

    auto update = callable_mp(this, &PipeWireTexture::poll_server);
    RenderingServer::get_singleton()->connect("frame_pre_draw", update);
}

PipeWireTexture::~PipeWireTexture() {
    if (pipewire.is_valid()) {
        pipewire->release_receiver();
    }
}
