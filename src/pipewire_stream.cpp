#include "pipewire_stream.h"
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/classes/image.hpp>
#include <pipewire/pipewire.h>
#include <pipewire/stream.h>
#include <spa/param/video/format-utils.h>
#include <spa/debug/types.h>
#include <spa/param/props.h>
#include <cstring>
#include <vector>

using namespace godot;

// Internal data structure for PipeWire stream
struct StreamData {
    struct pw_stream *stream;
    int width;
    int height;
    int stride;
    int counter;
    bool is_sender;

    // For receiver
    std::vector<uint8_t> last_frame;
    bool has_new_frame;
    struct spa_video_info_raw format;
};

// Sender callback - called when PipeWire needs a frame
static void on_sender_process(void *userdata) {
    StreamData *data = (StreamData *)userdata;
    struct pw_buffer *b;
    struct spa_buffer *buf;

    if ((b = pw_stream_dequeue_buffer(data->stream)) == NULL) {
        return;
    }

    buf = b->buffer;
    if (buf->datas[0].data == NULL) {
        pw_stream_queue_buffer(data->stream, b);
        return;
    }

    // Generate test pattern for now (will be replaced by send_image)
    uint8_t *dest = (uint8_t *)buf->datas[0].data;
    for (int y = 0; y < data->height; y++) {
        uint8_t *row = dest + y * data->stride;
        for (int x = 0; x < data->width; x++) {
            int offset = (data->counter + x + y) % 255;
            row[x * 4 + 0] = offset;               // R
            row[x * 4 + 1] = (offset + 85) % 255;  // G
            row[x * 4 + 2] = (offset + 170) % 255; // B
            row[x * 4 + 3] = 255;                  // A
        }
    }

    buf->datas[0].chunk->offset = 0;
    buf->datas[0].chunk->stride = data->stride;
    buf->datas[0].chunk->size = data->stride * data->height;

    pw_stream_queue_buffer(data->stream, b);
    data->counter++;
}

// Receiver callback - called when a new frame arrives
static void on_receiver_process(void *userdata) {
    StreamData *data = (StreamData *)userdata;
    struct pw_buffer *b;
    struct spa_buffer *buf;

    if ((b = pw_stream_dequeue_buffer(data->stream)) == NULL) {
        return;
    }

    buf = b->buffer;
    if (buf->datas[0].data != NULL) {
        uint32_t size = buf->datas[0].chunk->size;
        data->last_frame.resize(size);
        memcpy(data->last_frame.data(), buf->datas[0].data, size);
        data->has_new_frame = true;
    }

    pw_stream_queue_buffer(data->stream, b);
}

// Called when format is negotiated
static void on_param_changed(void *userdata, uint32_t id, const struct spa_pod *param) {
    StreamData *data = (StreamData *)userdata;

    if (param == NULL || id != SPA_PARAM_Format)
        return;

    if (spa_format_video_raw_parse(param, &data->format) < 0)
        return;

    data->stride = data->format.size.width * 4; // RGBA
    data->width = data->format.size.width;
    data->height = data->format.size.height;
}

// Stream state changed callback
static void on_state_changed(void *userdata, enum pw_stream_state old,
                             enum pw_stream_state state, const char *error) {
    if (state == PW_STREAM_STATE_ERROR) {
        UtilityFunctions::print("PipeWire stream error: ", error ? error : "unknown");
    } else if (state == PW_STREAM_STATE_STREAMING) {
        UtilityFunctions::print("PipeWire stream is now streaming");
    }
}

// Stream events for sender
static const struct pw_stream_events sender_stream_events = {
    PW_VERSION_STREAM_EVENTS,
    .state_changed = on_state_changed,
    .param_changed = on_param_changed,
    .process = on_sender_process,
};

// Stream events for receiver
static const struct pw_stream_events receiver_stream_events = {
    PW_VERSION_STREAM_EVENTS,
    .state_changed = on_state_changed,
    .param_changed = on_param_changed,
    .process = on_receiver_process,
};

PipeWireStream::PipeWireStream()
    : thread_loop(nullptr), stream(nullptr), core(nullptr), registry(nullptr),
      stream_data(nullptr), initialized(false), is_sender(false),
      width(0), height(0) {
    pw_init(nullptr, nullptr);
}

PipeWireStream::~PipeWireStream() {
    if (is_sender) {
        release_sender();
    } else {
        release_receiver();
    }
    pw_deinit();
}

bool PipeWireStream::create_sender(const String &name, int w, int h) {
    if (initialized) {
        UtilityFunctions::print("PipeWire: Already initialized!");
        return false;
    }

    width = w;
    height = h;
    stream_name = name;
    is_sender = true;

    // Create thread loop
    thread_loop = pw_thread_loop_new("godot-pw-sender", nullptr);
    if (!thread_loop) {
        UtilityFunctions::print("PipeWire: Failed to create thread loop");
        return false;
    }

    pw_thread_loop_lock(thread_loop);

    // Get the loop
    struct pw_loop *loop = pw_thread_loop_get_loop(thread_loop);

    // Create properties
    struct pw_properties *props = pw_properties_new(
        PW_KEY_MEDIA_TYPE, "Video",
        PW_KEY_MEDIA_CATEGORY, "Source",
        PW_KEY_MEDIA_ROLE, "Screen",
        PW_KEY_NODE_NAME, name.utf8().get_data(),
        PW_KEY_NODE_DESCRIPTION, "Godot PipeWire Sender",
        nullptr
    );

    // Allocate stream data
    StreamData *data = new StreamData();
    data->width = width;
    data->height = height;
    data->stride = width * 4; // RGBA
    data->counter = 0;
    data->is_sender = true;
    data->has_new_frame = false;
    stream_data = data;

    // Create stream
    stream = pw_stream_new_simple(
        loop,
        "godot-video-sender",
        props,
        &sender_stream_events,
        data
    );

    if (!stream) {
        UtilityFunctions::print("PipeWire: Failed to create stream");
        delete data;
        pw_thread_loop_unlock(thread_loop);
        pw_thread_loop_destroy(thread_loop);
        return false;
    }

    data->stream = stream;

    // Build format params
    uint8_t buffer[1024];
    struct spa_pod_builder b = SPA_POD_BUILDER_INIT(buffer, sizeof(buffer));
    const struct spa_pod *params[1];

    const struct spa_rectangle sender_size = SPA_RECTANGLE(width, height);
    const struct spa_fraction sender_fps = SPA_FRACTION(30, 1);

    params[0] = (const struct spa_pod *)spa_pod_builder_add_object(&b,
        SPA_TYPE_OBJECT_Format, SPA_PARAM_EnumFormat,
        SPA_FORMAT_mediaType, SPA_POD_Id(SPA_MEDIA_TYPE_video),
        SPA_FORMAT_mediaSubtype, SPA_POD_Id(SPA_MEDIA_SUBTYPE_raw),
        SPA_FORMAT_VIDEO_format, SPA_POD_Id(SPA_VIDEO_FORMAT_RGBA),
        SPA_FORMAT_VIDEO_size, SPA_POD_Rectangle(&sender_size),
        SPA_FORMAT_VIDEO_framerate, SPA_POD_Fraction(&sender_fps)
    );

    // Connect
    if (pw_stream_connect(stream,
                         PW_DIRECTION_OUTPUT,
                         PW_ID_ANY,
                         (enum pw_stream_flags)(PW_STREAM_FLAG_DRIVER | PW_STREAM_FLAG_MAP_BUFFERS),
                         params, 1) < 0) {
        UtilityFunctions::print("PipeWire: Failed to connect stream");
        pw_stream_destroy(stream);
        delete data;
        pw_thread_loop_unlock(thread_loop);
        pw_thread_loop_destroy(thread_loop);
        return false;
    }

    pw_thread_loop_unlock(thread_loop);

    // Start the thread
    if (pw_thread_loop_start(thread_loop) < 0) {
        UtilityFunctions::print("PipeWire: Failed to start thread loop");
        pw_stream_destroy(stream);
        delete data;
        pw_thread_loop_destroy(thread_loop);
        return false;
    }

    initialized = true;
    UtilityFunctions::print("PipeWire sender created: ", name, " (", width, "x", height, ")");
    return true;
}

bool PipeWireStream::send_image(const Ref<Image> &image) {
    if (!initialized || !is_sender) {
        UtilityFunctions::print("PipeWire: Not initialized as sender");
        return false;
    }

    if (image.is_null()) {
        UtilityFunctions::print("PipeWire: Image is null");
        return false;
    }

    // TODO: Implement actual image sending
    // For now, the test pattern in on_sender_process is being used
    // This would involve getting a buffer and copying image data to it

    UtilityFunctions::print("PipeWire: send_image not yet implemented (using test pattern)");
    return true;
}

void PipeWireStream::release_sender() {
    if (!initialized || !is_sender) return;

    if (thread_loop) {
        pw_thread_loop_stop(thread_loop);
    }

    if (stream) {
        pw_stream_destroy(stream);
        stream = nullptr;
    }

    if (stream_data) {
        delete (StreamData *)stream_data;
        stream_data = nullptr;
    }

    if (thread_loop) {
        pw_thread_loop_destroy(thread_loop);
        thread_loop = nullptr;
    }

    initialized = false;
    UtilityFunctions::print("PipeWire sender released");
}

bool PipeWireStream::create_receiver(const String &sender_name) {
    if (initialized) {
        UtilityFunctions::print("PipeWire: Already initialized!");
        return false;
    }

    is_sender = false;
    stream_name = sender_name;

    // Create thread loop
    thread_loop = pw_thread_loop_new("godot-pw-receiver", nullptr);
    if (!thread_loop) {
        UtilityFunctions::print("PipeWire: Failed to create thread loop");
        return false;
    }

    pw_thread_loop_lock(thread_loop);

    struct pw_loop *loop = pw_thread_loop_get_loop(thread_loop);

    // Create properties
    struct pw_properties *props = pw_properties_new(
        PW_KEY_MEDIA_TYPE, "Video",
        PW_KEY_MEDIA_CATEGORY, "Capture",
        PW_KEY_NODE_NAME, "godot-receiver",
        PW_KEY_NODE_DESCRIPTION, "Godot PipeWire Receiver",
        nullptr
    );

    // Allocate stream data
    StreamData *data = new StreamData();
    data->width = 0;
    data->height = 0;
    data->stride = 0;
    data->counter = 0;
    data->is_sender = false;
    data->has_new_frame = false;
    stream_data = data;

    // Create stream
    stream = pw_stream_new_simple(
        loop,
        "godot-video-receiver",
        props,
        &receiver_stream_events,
        data
    );

    if (!stream) {
        UtilityFunctions::print("PipeWire: Failed to create receiver stream");
        delete data;
        pw_thread_loop_unlock(thread_loop);
        pw_thread_loop_destroy(thread_loop);
        return false;
    }

    data->stream = stream;

    // Build format params - accept wide range
    uint8_t buffer[1024];
    struct spa_pod_builder b = SPA_POD_BUILDER_INIT(buffer, sizeof(buffer));
    const struct spa_pod *params[1];

    const struct spa_rectangle recv_size_def = SPA_RECTANGLE(1920, 1080);
    const struct spa_rectangle recv_size_min = SPA_RECTANGLE(1, 1);
    const struct spa_rectangle recv_size_max = SPA_RECTANGLE(4096, 4096);
    const struct spa_fraction recv_fps_def = SPA_FRACTION(30, 1);
    const struct spa_fraction recv_fps_min = SPA_FRACTION(0, 1);
    const struct spa_fraction recv_fps_max = SPA_FRACTION(120, 1);

    params[0] = (const struct spa_pod *)spa_pod_builder_add_object(&b,
        SPA_TYPE_OBJECT_Format, SPA_PARAM_EnumFormat,
        SPA_FORMAT_mediaType, SPA_POD_Id(SPA_MEDIA_TYPE_video),
        SPA_FORMAT_mediaSubtype, SPA_POD_Id(SPA_MEDIA_SUBTYPE_raw),
        SPA_FORMAT_VIDEO_format, SPA_POD_CHOICE_ENUM_Id(4,
            SPA_VIDEO_FORMAT_RGBA,
            SPA_VIDEO_FORMAT_BGRA,
            SPA_VIDEO_FORMAT_RGB,
            SPA_VIDEO_FORMAT_BGR),
        SPA_FORMAT_VIDEO_size, SPA_POD_CHOICE_RANGE_Rectangle(
            &recv_size_def,
            &recv_size_min,
            &recv_size_max),
        SPA_FORMAT_VIDEO_framerate, SPA_POD_CHOICE_RANGE_Fraction(
            &recv_fps_def,
            &recv_fps_min,
            &recv_fps_max)
    );

    // Connect to any available sender (or specific one if name provided)
    if (pw_stream_connect(stream,
                         PW_DIRECTION_INPUT,
                         PW_ID_ANY,
                         (enum pw_stream_flags)(PW_STREAM_FLAG_AUTOCONNECT |
                                               PW_STREAM_FLAG_MAP_BUFFERS),
                         params, 1) < 0) {
        UtilityFunctions::print("PipeWire: Failed to connect receiver stream");
        pw_stream_destroy(stream);
        delete data;
        pw_thread_loop_unlock(thread_loop);
        pw_thread_loop_destroy(thread_loop);
        return false;
    }

    pw_thread_loop_unlock(thread_loop);

    // Start the thread
    if (pw_thread_loop_start(thread_loop) < 0) {
        UtilityFunctions::print("PipeWire: Failed to start thread loop");
        pw_stream_destroy(stream);
        delete data;
        pw_thread_loop_destroy(thread_loop);
        return false;
    }

    initialized = true;
    UtilityFunctions::print("PipeWire receiver created");
    return true;
}

Ref<Image> PipeWireStream::receive_image() {
    if (!initialized || is_sender) {
        return Ref<Image>();
    }

    StreamData *data = (StreamData *)stream_data;
    if (!data || !data->has_new_frame || data->last_frame.empty()) {
        return Ref<Image>();
    }

    // Create Image from received data
    Ref<Image> img = Image::create(data->width, data->height, false, Image::FORMAT_RGBA8);

    // Copy data
    PackedByteArray byte_array;
    byte_array.resize(data->last_frame.size());
    memcpy(byte_array.ptrw(), data->last_frame.data(), data->last_frame.size());
    img->set_data(data->width, data->height, false, Image::FORMAT_RGBA8, byte_array);

    data->has_new_frame = false;
    return img;
}

PackedStringArray PipeWireStream::get_sender_list() {
    PackedStringArray result;
    // TODO: Implement registry discovery
    result.push_back("Not yet implemented");
    return result;
}

void PipeWireStream::release_receiver() {
    if (!initialized || is_sender) return;

    if (thread_loop) {
        pw_thread_loop_stop(thread_loop);
    }

    if (stream) {
        pw_stream_destroy(stream);
        stream = nullptr;
    }

    if (stream_data) {
        delete (StreamData *)stream_data;
        stream_data = nullptr;
    }

    if (thread_loop) {
        pw_thread_loop_destroy(thread_loop);
        thread_loop = nullptr;
    }

    initialized = false;
    UtilityFunctions::print("PipeWire receiver released");
}

void PipeWireStream::_bind_methods() {
    // Sender methods
    ClassDB::bind_method(D_METHOD("create_sender", "name", "width", "height"), &PipeWireStream::create_sender);
    ClassDB::bind_method(D_METHOD("send_image", "image"), &PipeWireStream::send_image);
    ClassDB::bind_method(D_METHOD("release_sender"), &PipeWireStream::release_sender);

    // Receiver methods
    ClassDB::bind_method(D_METHOD("create_receiver", "sender_name"), &PipeWireStream::create_receiver, DEFVAL(""));
    ClassDB::bind_method(D_METHOD("receive_image"), &PipeWireStream::receive_image);
    ClassDB::bind_method(D_METHOD("get_sender_list"), &PipeWireStream::get_sender_list);
    ClassDB::bind_method(D_METHOD("release_receiver"), &PipeWireStream::release_receiver);

    // Common methods
    ClassDB::bind_method(D_METHOD("is_initialized"), &PipeWireStream::is_initialized);
    ClassDB::bind_method(D_METHOD("get_width"), &PipeWireStream::get_width);
    ClassDB::bind_method(D_METHOD("get_height"), &PipeWireStream::get_height);
    ClassDB::bind_method(D_METHOD("get_stream_name"), &PipeWireStream::get_stream_name);
}
