#include <lmfw/lmfw.h>

lmfw_window_backend lmfw_get_window_backend(lmfw_context* context, lmfw_window window) {
    return context->lmfwWindows[window].windowBackend;
}

static inline void lmfw_event_enqueue(lmfw_window_data* windowData, lmfw_event event) {
    uint32_t head = windowData->eventQueue.head;
    uint32_t tail = windowData->eventQueue.tail;
    uint32_t capacity = windowData->eventQueue.capacity;

    if (LMFW_UNLIKELY(tail - head == capacity)) {
        uint32_t count = tail - head;
        uint32_t newCapacity = capacity * 2;

        lmfw_event* oldEvents = windowData->eventQueue.events;
        lmfw_event* newEvents = malloc(newCapacity * sizeof(lmfw_event));
        if (!newEvents) return;

        uint32_t wrappedHead = head & (capacity - 1);

        if (LMFW_LIKELY(!!wrappedHead)) {
            memcpy(newEvents, &oldEvents[wrappedHead], (capacity - wrappedHead) * sizeof(lmfw_event));
            memcpy(&newEvents[capacity - wrappedHead], oldEvents, wrappedHead * sizeof(lmfw_event));
        } else {
            memcpy(newEvents, oldEvents, capacity * sizeof(lmfw_event));
        }

        free(oldEvents);

        windowData->eventQueue.events = newEvents;
        windowData->eventQueue.capacity = newCapacity;
        windowData->eventQueue.head = 0;
        windowData->eventQueue.tail = count;

        head = 0;
        tail = count;
        capacity = newCapacity;
    }

    windowData->eventQueue.events[tail & (capacity - 1)] = event;
    windowData->eventQueue.tail++;
}

static inline lmfw_event lmfw_event_dequeue(lmfw_window_data* windowData) {
    uint32_t head = windowData->eventQueue.head;
    uint32_t tail = windowData->eventQueue.tail;
    uint32_t capacity = windowData->eventQueue.capacity;

    if (LMFW_UNLIKELY(head == tail)) {
        lmfw_event event = {
            .generic.eventType = LMFW_EVENT_TYPE_ENUM_MAX,
        };

        return event;
    }

    lmfw_event* event = &windowData->eventQueue.events[head & (capacity - 1)];
    windowData->eventQueue.head++;

    return *event;
}

inline lmfw_event lmfw_get_next_event(lmfw_context* context, lmfw_window window) {
    return lmfw_event_dequeue(&context->lmfwWindows[window]);
}

static inline void pack_i28vec2(uint8_t out[7], int32_t x, int32_t y) {
    uint64_t ux = (uint32_t)x & 0x0FFFFFFF;
    uint64_t uy = (uint32_t)y & 0x0FFFFFFF;

    uint64_t packed = ux | (uy << 28);

    memcpy(out, &packed, 7 * sizeof(uint8_t));
}

static inline void pack_u28vec2(uint8_t out[7], uint32_t x, uint32_t y) {
    pack_i28vec2(out, x, y);
}

static inline void pack_f28vec2(uint8_t out[7], float x, float y) {
    uint32_t ix, iy;
    memcpy(&ix, &x, sizeof(uint32_t));
    memcpy(&iy, &y, sizeof(uint32_t));

    uint64_t ux = (ix >> 4) & 0x0FFFFFFF;
    uint64_t uy = (iy >> 4) & 0x0FFFFFFF;

    uint64_t packed = ux | (uy << 28);
    memcpy(out, &packed, 7 * sizeof(uint8_t));
}

static inline void pack_f24vec2(uint8_t out[6], float x, float y) {
    uint32_t ix, iy;
    memcpy(&ix, &x, sizeof(uint32_t));
    memcpy(&iy, &y, sizeof(uint32_t));

    uint64_t ux = (ix >> 8) & 0x00FFFFFF;
    uint64_t uy = (iy >> 8) & 0x00FFFFFF;

    uint64_t packed = ux | (uy << 24);
    memcpy(out, &packed, 6 * sizeof(uint8_t));
}

inline void lmfw_unpack_i28vec2(const uint8_t packed[7], int32_t* x, int32_t* y) {
    uint64_t registers = 0;
    memcpy(&registers, packed, 7 * sizeof(uint8_t));

    int32_t ux = (int32_t)(registers & 0x0FFFFFFF);
    int32_t uy = (int32_t)((registers >> 28) & 0x0FFFFFFF);

    *x = (ux << 4) >> 4;
    *y = (uy << 4) >> 4;
}

inline void lmfw_unpack_u28vec2(const uint8_t packed[7], uint32_t* x, uint32_t* y) {
    lmfw_unpack_i28vec2(packed, (int32_t*)x, (int32_t*)y);
}

inline void lmfw_unpack_f28vec2(const uint8_t packed[7], float* x, float* y) {
    uint64_t registers = 0;
    memcpy(&registers, packed, 7 * sizeof(uint8_t));

    uint32_t ux = (uint32_t)(registers & 0x0FFFFFFF) << 4;
    uint32_t ub = (uint32_t)((registers >> 28) & 0x0FFFFFFF) << 4;

    memcpy(x, &ux, sizeof(float));
    memcpy(y, &ub, sizeof(float));
}

inline void lmfw_unpack_f24vec2(const uint8_t packed[6], float* x, float* y) {
    uint64_t registers = 0;
    memcpy(&registers, packed, 6 * sizeof(uint8_t));

    uint32_t ux = (uint32_t)(registers & 0x00FFFFFF) << 8;
    uint32_t ub = (uint32_t)((registers >> 24) & 0x00FFFFFF) << 8;

    memcpy(x, &ux, sizeof(float));
    memcpy(y, &ub, sizeof(float));
}

void lmfw_shutdown(lmfw_context* context) {
    context->lmfwWindowTail = 0;
    context->lmfwWindowCapacity = 0;
    free(context->lmfwWindows);
}

static inline void lmfw_key_pressed_event_enqueue(lmfw_window_data* windowData, lmfw_key key, uint32_t sym) {
    lmfw_key_pressed_event event = {
        .sym = sym,
        .key = key,
        .eventType = LMFW_EVENT_TYPE_KEY_PRESSED,
    };

    lmfw_event_enqueue(windowData, (lmfw_event)event);
}

static inline void lmfw_key_released_event_enqueue(lmfw_window_data* windowData, lmfw_key key, uint32_t sym) {
    lmfw_key_released_event event = {
        .sym = sym,
        .key = key,
        .eventType = LMFW_EVENT_TYPE_KEY_RELEASED,
    };

    lmfw_event_enqueue(windowData, (lmfw_event)event);
}

static inline void lmfw_text_input_event_enqueue(lmfw_window_data* windowData, char* chars, uint8_t textInputLength) {
    lmfw_text_input_event event = {
        .textInputLength = textInputLength,
        .eventType = LMFW_EVENT_TYPE_TEXT_INPUT,
    };

    memcpy(event.chars, chars, textInputLength);

    lmfw_event_enqueue(windowData, (lmfw_event)event);
}

static inline void lmfw_mouse_button_pressed_event_enqueue(lmfw_window_data* windowData, lmfw_mouse_button mouseButton) {
    lmfw_mouse_button_pressed_event event = {
        .mouseButton = mouseButton,
        .eventType = LMFW_EVENT_TYPE_MOUSE_BUTTON_PRESSED,
    };

    lmfw_event_enqueue(windowData, (lmfw_event)event);
}

static inline void lmfw_mouse_button_released_event_enqueue(lmfw_window_data* windowData, lmfw_mouse_button mouseButton) {
    lmfw_mouse_button_released_event event = {
        .mouseButton = mouseButton,
        .eventType = LMFW_EVENT_TYPE_MOUSE_BUTTON_RELEASED,
    };

    lmfw_event_enqueue(windowData, (lmfw_event)event);
}

static inline void lmfw_mouse_scroll_event_enqueue(lmfw_window_data* windowData, float x, float y, bool discrete) {
    lmfw_mouse_scroll_event event = {
        .discrete = discrete,
        .eventType = LMFW_EVENT_TYPE_MOUSE_SCROLL,
    };

    pack_f24vec2(event.f24vec2, x, y);

    lmfw_event_enqueue(windowData, (lmfw_event)event);
}

static inline void lmfw_mouse_motion_event_enqueue(lmfw_window_data* windowData, int32_t x, int32_t y) {
    lmfw_mouse_motion_event event = {
        .eventType = LMFW_EVENT_TYPE_MOUSE_MOTION,
    };

    pack_i28vec2(event.i28vec2, x, y);

    lmfw_event_enqueue(windowData, (lmfw_event)event);
}

static inline void lmfw_mouse_motion_raw_event_enqueue(lmfw_window_data* windowData, float x, float y) {
    lmfw_mouse_motion_raw_event event = {
        .eventType = LMFW_EVENT_TYPE_MOUSE_MOTION_RAW,
    };

    pack_f28vec2(event.f28vec2, x, y);

    lmfw_event_enqueue(windowData, (lmfw_event)event);
}

static inline void lmfw_mouse_enter_event_enqueue(lmfw_window_data* windowData) {
    lmfw_mouse_enter_event event = {
        .eventType = LMFW_EVENT_TYPE_MOUSE_ENTER,
    };

    lmfw_event_enqueue(windowData, (lmfw_event)event);
}

static inline void lmfw_mouse_leave_event_enqueue(lmfw_window_data* windowData) {
    lmfw_mouse_leave_event event = {
        .eventType = LMFW_EVENT_TYPE_MOUSE_LEAVE,
    };

    lmfw_event_enqueue(windowData, (lmfw_event)event);
}

static inline void lmfw_window_focused_event_enqueue(lmfw_window_data* windowData) {
    lmfw_window_focused_event event = {
        .eventType = LMFW_EVENT_TYPE_WINDOW_FOCUSED,
    };

    lmfw_event_enqueue(windowData, (lmfw_event)event);
}

static inline void lmfw_window_unfocused_event_enqueue(lmfw_window_data* windowData) {
    lmfw_window_unfocused_event event = {
        .eventType = LMFW_EVENT_TYPE_WINDOW_UNFOCUSED,
    };

    lmfw_event_enqueue(windowData, (lmfw_event)event);
}

static inline void lmfw_content_scale_changed_event_enqueue(lmfw_window_data* windowData, float scale) {
    lmfw_content_scale_changed_event event = {
        .scale = scale,
        .eventType = LMFW_EVENT_TYPE_CONTENT_SCALE_CHANGED,
    };

    lmfw_event_enqueue(windowData, (lmfw_event)event);
}

static inline void lmfw_window_resized_event_enqueue(lmfw_window_data* windowData, uint32_t x, uint32_t y) {
    lmfw_window_resized_event event = {
        .eventType = LMFW_EVENT_TYPE_WINDOW_RESIZED,
    };

    pack_u28vec2(event.u28vec2, x, y);

    lmfw_event_enqueue(windowData, (lmfw_event)event);
}

static inline void lmfw_window_moved_event_enqueue(lmfw_window_data* windowData, int32_t x, int32_t y) {
    lmfw_window_moved_event event = {
        .eventType = LMFW_EVENT_TYPE_WINDOW_MOVED,
    };

    pack_u28vec2(event.i28vec2, x, y);

    lmfw_event_enqueue(windowData, (lmfw_event)event);
}

static inline void lmfw_window_closed_event_enqueue(lmfw_window_data* windowData) {
    lmfw_window_closed_event event = {
        .eventType = LMFW_EVENT_TYPE_WINDOW_CLOSED,
    };

    lmfw_event_enqueue(windowData, (lmfw_event)event);
}

lmfw_key evdev_to_lmfw_key_lookup[127] = {
    LMFW_KEY_ENUM_MAX,

    LMFW_KEY_ESC,
    LMFW_KEY_1,
    LMFW_KEY_2,
    LMFW_KEY_3,
    LMFW_KEY_4,
    LMFW_KEY_5,
    LMFW_KEY_6,
    LMFW_KEY_7,
    LMFW_KEY_8,
    LMFW_KEY_9,
    LMFW_KEY_0,
    LMFW_KEY_MINUS,
    LMFW_KEY_EQUAL,
    LMFW_KEY_BACKSPACE,
    LMFW_KEY_TAB,
    LMFW_KEY_Q,
    LMFW_KEY_W,
    LMFW_KEY_E,
    LMFW_KEY_R,
    LMFW_KEY_T,
    LMFW_KEY_Y,
    LMFW_KEY_U,
    LMFW_KEY_I,
    LMFW_KEY_O,
    LMFW_KEY_P,
    LMFW_KEY_LEFTBRACE,
    LMFW_KEY_RIGHTBRACE,
    LMFW_KEY_ENTER,
    LMFW_KEY_LEFTCTRL,
    LMFW_KEY_A,
    LMFW_KEY_S,
    LMFW_KEY_D,
    LMFW_KEY_F,
    LMFW_KEY_G,
    LMFW_KEY_H,
    LMFW_KEY_J,
    LMFW_KEY_K,
    LMFW_KEY_L,
    LMFW_KEY_SEMICOLON,
    LMFW_KEY_APOSTROPHE,
    LMFW_KEY_GRAVE,
    LMFW_KEY_LEFTSHIFT,
    LMFW_KEY_BACKSLASH,
    LMFW_KEY_Z,
    LMFW_KEY_X,
    LMFW_KEY_C,
    LMFW_KEY_V,
    LMFW_KEY_B,
    LMFW_KEY_N,
    LMFW_KEY_M,
    LMFW_KEY_COMMA,
    LMFW_KEY_DOT,
    LMFW_KEY_SLASH,
    LMFW_KEY_RIGHTSHIFT,
    LMFW_KEY_KP_ASTERISK,
    LMFW_KEY_LEFTALT,
    LMFW_KEY_SPACE,
    LMFW_KEY_CAPSLOCK,
    LMFW_KEY_F1,
    LMFW_KEY_F2,
    LMFW_KEY_F3,
    LMFW_KEY_F4,
    LMFW_KEY_F5,
    LMFW_KEY_F6,
    LMFW_KEY_F7,
    LMFW_KEY_F8,
    LMFW_KEY_F9,
    LMFW_KEY_F10,
    LMFW_KEY_NUMLOCK,
    LMFW_KEY_SCROLLLOCK,
    LMFW_KEY_KP_7,
    LMFW_KEY_KP_8,
    LMFW_KEY_KP_9,
    LMFW_KEY_KP_MINUS,
    LMFW_KEY_KP_4,
    LMFW_KEY_KP_5,
    LMFW_KEY_KP_6,
    LMFW_KEY_KP_PLUS,
    LMFW_KEY_KP_1,
    LMFW_KEY_KP_2,
    LMFW_KEY_KP_3,
    LMFW_KEY_KP_0,
    LMFW_KEY_KP_DOT,

    LMFW_KEY_ENUM_MAX,
    LMFW_KEY_ENUM_MAX,
    LMFW_KEY_ENUM_MAX,

    LMFW_KEY_F11,
    LMFW_KEY_F12,

    LMFW_KEY_ENUM_MAX,
    LMFW_KEY_ENUM_MAX,
    LMFW_KEY_ENUM_MAX,
    LMFW_KEY_ENUM_MAX,
    LMFW_KEY_ENUM_MAX,
    LMFW_KEY_ENUM_MAX,
    LMFW_KEY_ENUM_MAX,

    LMFW_KEY_KP_ENTER,
    LMFW_KEY_RIGHTCTRL,
    LMFW_KEY_KP_SLASH,
    LMFW_KEY_PRINTSCREEN,
    LMFW_KEY_RIGHTALT,

    LMFW_KEY_ENUM_MAX,

    LMFW_KEY_HOME,
    LMFW_KEY_UP,
    LMFW_KEY_PAGEUP,
    LMFW_KEY_LEFT,
    LMFW_KEY_RIGHT,
    LMFW_KEY_END,
    LMFW_KEY_DOWN,
    LMFW_KEY_PAGEDOWN,
    LMFW_KEY_INSERT,
    LMFW_KEY_DELETE,

    LMFW_KEY_ENUM_MAX,
    LMFW_KEY_ENUM_MAX,
    LMFW_KEY_ENUM_MAX,
    LMFW_KEY_ENUM_MAX,
    LMFW_KEY_ENUM_MAX,
    LMFW_KEY_ENUM_MAX,
    LMFW_KEY_ENUM_MAX,
    LMFW_KEY_ENUM_MAX,
    LMFW_KEY_ENUM_MAX,
    LMFW_KEY_ENUM_MAX,
    LMFW_KEY_ENUM_MAX,
    LMFW_KEY_ENUM_MAX,
    LMFW_KEY_ENUM_MAX,

    LMFW_KEY_LEFTMETA,
    LMFW_KEY_RIGHTMETA,
};

static inline lmfw_key evdev_to_lmfw_key(uint32_t evdev) {
    if (LMFW_UNLIKELY(evdev > 126)) return LMFW_KEY_ENUM_MAX;
    return evdev_to_lmfw_key_lookup[evdev];
}

lmfw_mouse_button evdev_to_lmfw_mouse_button_lookup[23] = {
    LMFW_MOUSE_BUTTON_0,
    LMFW_MOUSE_BUTTON_1,
    LMFW_MOUSE_BUTTON_2,
    LMFW_MOUSE_BUTTON_3,
    LMFW_MOUSE_BUTTON_4,
    LMFW_MOUSE_BUTTON_5,
    LMFW_MOUSE_BUTTON_6,
    LMFW_MOUSE_BUTTON_7,
    LMFW_MOUSE_BUTTON_8,
    LMFW_MOUSE_BUTTON_9,

    LMFW_MOUSE_BUTTON_ENUM_MAX,
    LMFW_MOUSE_BUTTON_ENUM_MAX,
    LMFW_MOUSE_BUTTON_ENUM_MAX,
    LMFW_MOUSE_BUTTON_ENUM_MAX,
    LMFW_MOUSE_BUTTON_ENUM_MAX,
    LMFW_MOUSE_BUTTON_ENUM_MAX,

    LMFW_MOUSE_BUTTON_LEFT,
    LMFW_MOUSE_BUTTON_RIGHT,
    LMFW_MOUSE_BUTTON_MIDDLE,
    LMFW_MOUSE_BUTTON_BACK,
    LMFW_MOUSE_BUTTON_FORWARD,
    LMFW_MOUSE_BUTTON_FORWARD,
    LMFW_MOUSE_BUTTON_BACK,
};

static inline lmfw_mouse_button evdev_to_lmfw_mouse_button(uint32_t evdev) {
    if (LMFW_UNLIKELY(evdev > 0x116 || evdev < 0x100)) return LMFW_MOUSE_BUTTON_ENUM_MAX;
    return evdev_to_lmfw_mouse_button_lookup[evdev - 256];
}

#ifdef LMFW_WL
void lmfw_wl_configure_xdg_surface(void* data, struct xdg_surface* surface, uint32_t serial);
void lmfw_xdg_toplevel_configuration(void* data, struct xdg_toplevel* toplevel, int32_t width, int32_t height, struct wl_array* states);
void lmfw_xdg_toplevel_close(void* data, struct xdg_toplevel* toplevel);
void lmfw_xdg_toplevel_configure_bounds(void* data, struct xdg_toplevel* toplevel, int32_t width, int32_t height);
void lmfw_xdg_toplevel_wm_capabilities(void* data, struct xdg_toplevel* toplevel, struct wl_array* states);
void lmfw_wl_seat_capabilities(void* data, struct wl_seat* seat, uint32_t capabilities);
void lmfw_wl_seat_name(void* data, struct wl_seat* seat, const char* name);
void lmfw_wl_keyboard_keymap(void* data, struct wl_keyboard* wl_keyboard, uint32_t format, int32_t fd, uint32_t size);
void lmfw_wl_keyboard_enter(void* data, struct wl_keyboard* wl_keyboard, uint32_t serial, struct wl_surface* surface, struct wl_array* keys);
void lmfw_wl_keyboard_leave(void* data, struct wl_keyboard* wl_keyboard, uint32_t serial, struct wl_surface* surface);
void lmfw_wl_keyboard_key(void* data, struct wl_keyboard* wl_keyboard, uint32_t serial, uint32_t time, uint32_t key, uint32_t state);
void lmfw_wl_keyboard_modifiers(void* data, struct wl_keyboard* wl_keyboard, uint32_t serial, uint32_t mods_depressed, uint32_t mods_latched, uint32_t mods_locked, uint32_t group);
void lmfw_wl_keyboard_repeat_info(void* data, struct wl_keyboard* wl_keyboard, int32_t rate, int32_t delay);
void lmfw_wl_pointer_enter(void* data, struct wl_pointer* wlPointer, uint32_t serial, struct wl_surface* surface, wl_fixed_t surfaceX, wl_fixed_t surfaceY);
void lmfw_wl_pointer_leave(void* data, struct wl_pointer* wlPointer, uint32_t serial, struct wl_surface* surface);
void lmfw_wl_pointer_motion(void* data, struct wl_pointer* wlPointer, uint32_t time, wl_fixed_t surfaceX, wl_fixed_t surfaceY);
void lmfw_wl_pointer_button(void* data, struct wl_pointer* wlPointer, uint32_t serial, uint32_t time, uint32_t button, uint32_t state);
void lmfw_wl_pointer_axis(void* data, struct wl_pointer* wlPointer, uint32_t time, uint32_t axis, wl_fixed_t value);
void lmfw_wl_pointer_frame(void* data, struct wl_pointer* wlPointer);
void lmfw_wl_pointer_axis_source(void* data, struct wl_pointer* wlPointer, uint32_t axis_source);
void lmfw_wl_pointer_axis_stop(void* data, struct wl_pointer* wlPointer, uint32_t time, uint32_t axis);
void lmfw_wl_pointer_axis_discrete(void* data, struct wl_pointer* wlPointer, uint32_t axis, int32_t discrete);
void lmfw_wl_pointer_axis_value120(void* data, struct wl_pointer* wlPointer, uint32_t axis, int32_t value120);
void lmfw_wl_pointer_axis_relative_direction(void* data, struct wl_pointer* wlPointer, uint32_t axis, uint32_t direction);
void lmfw_wl_pointer_relative_motion(void *data, struct zwp_relative_pointer_v1 *zwp_relative_pointer_v1, uint32_t utime_hi, uint32_t utime_lo, wl_fixed_t dx, wl_fixed_t dy, wl_fixed_t dx_unaccel, wl_fixed_t dy_unaccel);
void lmfw_wl_xdg_ping(void* data, struct xdg_wm_base* shell, uint32_t serial);
void lmfw_wl_registry_global(void* data, struct wl_registry* registry, uint32_t name, const char* interface, uint32_t version);
void lmfw_wl_registry_global_remove(void* data, struct wl_registry* registry, uint32_t name);

void lmfw_wl_init(lmfw_context* context) {
    context->wlKeyboardFocusedLmfwWindow = LMFW_WINDOW_INVALID;
    context->wlPointerFocusedLmfwWindow = LMFW_WINDOW_INVALID;
    context->wlDisplay = wl_display_connect(NULL);
    context->wlRegistry = wl_display_get_registry(context->wlDisplay);

    struct wl_registry_listener registryListener = {lmfw_wl_registry_global, lmfw_wl_registry_global_remove};
    memcpy(&context->registryListener, &registryListener, sizeof(struct wl_registry_listener));

    wl_registry_add_listener(context->wlRegistry, &context->registryListener, context);
    wl_display_roundtrip(context->wlDisplay);
}

lmfw_window lmfw_wl_create_window(lmfw_context* context, uint32_t width, uint32_t height, const char* title, bool windowDecorations, bool inputPassthrough) {
    lmfw_window window = LMFW_WINDOW_INVALID;

    for (uint32_t i = 0; i < context->lmfwWindowTail; i++) {
        if (context->lmfwWindows[i].windowBackend == 0) {
            window = i;
            break;
        }
    }

    if (window == LMFW_WINDOW_INVALID) {
        window = context->lmfwWindowTail;
        context->lmfwWindowTail++;
    }

    if (context->lmfwWindowTail >= context->lmfwWindowCapacity) {
        uint32_t oldLmfwWindowCapacity = context->lmfwWindowCapacity;
        context->lmfwWindowCapacity = context->lmfwWindowCapacity ? context->lmfwWindowCapacity * 2 : 1;
        context->lmfwWindows = realloc(context->lmfwWindows, context->lmfwWindowCapacity * sizeof(lmfw_window_data));

        memset(&context->lmfwWindows[oldLmfwWindowCapacity], 0, (context->lmfwWindowCapacity - oldLmfwWindowCapacity) * sizeof(lmfw_window_data));
    }

    lmfw_window_data* windowData = &context->lmfwWindows[window];

    windowData->windowBackend = LMFW_WINDOW_BACKEND_WL;

    windowData->eventQueue.capacity = LMFW_EVENT_QUEUE_STARTING_CAPACITY - 30;
    windowData->eventQueue.events = malloc(LMFW_EVENT_QUEUE_STARTING_CAPACITY * sizeof(lmfw_event));

    windowData->platformWindowData.wlWindowData = malloc(sizeof(lmfw_wl_window_data));

    windowData->platformWindowData.wlWindowData->pendingWidthConfiguration = width;
    windowData->platformWindowData.wlWindowData->pendingHeightConfiguration = height;

    windowData->platformWindowData.wlWindowData->decorationsEnabled = windowDecorations;

    windowData->platformWindowData.wlWindowData->wlSurface = wl_compositor_create_surface(context->wlCompositor);

    if (context->xdgShell) {
        windowData->platformWindowData.wlWindowData->xdgSurface = xdg_wm_base_get_xdg_surface(context->xdgShell, windowData->platformWindowData.wlWindowData->wlSurface);

        struct xdg_surface_listener xdgSurfaceListener = {lmfw_wl_configure_xdg_surface};
        memcpy(&context->xdgSurfaceListener, &xdgSurfaceListener, sizeof(struct xdg_surface_listener));

        xdg_surface_add_listener(windowData->platformWindowData.wlWindowData->xdgSurface, &context->xdgSurfaceListener, windowData);
        windowData->platformWindowData.wlWindowData->xdgToplevel = xdg_surface_get_toplevel(windowData->platformWindowData.wlWindowData->xdgSurface);

        struct xdg_toplevel_listener xdgToplevelListener = {lmfw_xdg_toplevel_configuration, lmfw_xdg_toplevel_close, lmfw_xdg_toplevel_configure_bounds, lmfw_xdg_toplevel_wm_capabilities};
        memcpy(&context->xdgToplevelListener, &xdgToplevelListener, sizeof(struct xdg_toplevel_listener));

        xdg_toplevel_add_listener(windowData->platformWindowData.wlWindowData->xdgToplevel, &context->xdgToplevelListener, windowData);
        xdg_toplevel_set_title(windowData->platformWindowData.wlWindowData->xdgToplevel, title);
    }

    wl_surface_commit(windowData->platformWindowData.wlWindowData->wlSurface);

    if (context->xdgDecorationManager && windowDecorations) {
        windowData->platformWindowData.wlWindowData->xdgDecorations = zxdg_decoration_manager_v1_get_toplevel_decoration(context->xdgDecorationManager, windowData->platformWindowData.wlWindowData->xdgToplevel);
        zxdg_toplevel_decoration_v1_set_mode(windowData->platformWindowData.wlWindowData->xdgDecorations, ZXDG_TOPLEVEL_DECORATION_V1_MODE_SERVER_SIDE);
    }

    if (inputPassthrough) {
        struct wl_region* region = wl_compositor_create_region(context->wlCompositor);
        wl_surface_set_input_region(windowData->platformWindowData.wlWindowData->wlSurface, region);
        wl_region_destroy(region);
    }

    return window;
}

void lmfw_wl_poll_events(lmfw_context* context, bool blocking) {
    if (blocking) {
        wl_display_dispatch(context->wlDisplay);
        return;
    }

    wl_display_dispatch_pending(context->wlDisplay);
    while (wl_display_flush(context->wlDisplay) > 0);

    if (wl_display_prepare_read(context->wlDisplay) == 0) {
        struct pollfd pfd = {
            .fd = wl_display_get_fd(context->wlDisplay),
            .events = POLLIN
        };

        if (poll(&pfd, 1, 0) > 0 && (pfd.revents & POLLIN)) {
            wl_display_read_events(context->wlDisplay);
        } else {
            wl_display_cancel_read(context->wlDisplay);
        }
    }

    wl_display_dispatch_pending(context->wlDisplay);
}

void lmfw_wl_close_window(lmfw_context* context, lmfw_window window) {
    lmfw_window_data* windowData = &context->lmfwWindows[window];

    if (windowData->platformWindowData.wlWindowData->decorationsEnabled) {
        zxdg_toplevel_decoration_v1_destroy(windowData->platformWindowData.wlWindowData->xdgDecorations);
        windowData->platformWindowData.wlWindowData->xdgDecorations = NULL;
    }

    xdg_toplevel_destroy(windowData->platformWindowData.wlWindowData->xdgToplevel);
    xdg_surface_destroy(windowData->platformWindowData.wlWindowData->xdgSurface);

    wl_surface_destroy(windowData->platformWindowData.wlWindowData->wlSurface);

    free(windowData->platformWindowData.wlWindowData);

    free(windowData->eventQueue.events);
    windowData->windowBackend = LMFW_WINDOW_BACKEND_NONE;
}

void lmfw_wl_shutdown(lmfw_context* context) {
    context->wlKeyboardFocusedLmfwWindow = LMFW_WINDOW_INVALID;
    context->wlPointerFocusedLmfwWindow = LMFW_WINDOW_INVALID;

    if (context->xdgDecorationManager) zxdg_decoration_manager_v1_destroy(context->xdgDecorationManager);

    if (context->wlSeat) {
        wl_seat_release(context->wlSeat);

        wl_keyboard_release(context->wlKeyboard);
        wl_pointer_release(context->wlPointer);

        xkb_state_unref(context->wlXkbState);
        xkb_keymap_unref(context->wlXkbKeymap);
        xkb_context_unref(context->wlXkbContext);

        if (context->wlRelativePointerManager) {
            zwp_relative_pointer_manager_v1_destroy(context->wlRelativePointerManager);
            zwp_relative_pointer_v1_destroy(context->wlRelativePointer);
        }
    }

    wl_registry_destroy(context->wlRegistry);
    wl_display_disconnect(context->wlDisplay);
}

void lmfw_wl_configure_xdg_surface(void* data, struct xdg_surface* surface, uint32_t serial) {
    lmfw_window_data* windowData = data;
    if (!windowData) return;

    xdg_surface_ack_configure(surface, serial);

    lmfw_window_resized_event_enqueue(windowData, windowData->platformWindowData.wlWindowData->pendingWidthConfiguration, windowData->platformWindowData.wlWindowData->pendingHeightConfiguration);
}

void lmfw_xdg_toplevel_configuration(void* data, struct xdg_toplevel* toplevel, int32_t width, int32_t height, struct wl_array* states) {
    lmfw_window_data* windowData = data;
    if (!windowData) return;

    windowData->platformWindowData.wlWindowData->pendingWidthConfiguration = width ? width : windowData->platformWindowData.wlWindowData->pendingWidthConfiguration;
    windowData->platformWindowData.wlWindowData->pendingHeightConfiguration = height ? height : windowData->platformWindowData.wlWindowData->pendingHeightConfiguration;
}

void lmfw_xdg_toplevel_close(void* data, struct xdg_toplevel* toplevel) {
    lmfw_window_data* windowData = data;
    lmfw_window_closed_event_enqueue(windowData);
}

void lmfw_xdg_toplevel_configure_bounds(void* data, struct xdg_toplevel* toplevel, int32_t width, int32_t height) {

}

void lmfw_xdg_toplevel_wm_capabilities(void* data, struct xdg_toplevel* toplevel, struct wl_array* states) {

}

void lmfw_wl_seat_capabilities(void* data, struct wl_seat* seat, uint32_t capabilities) {
    lmfw_context* context = data;

    context->wlXkbContext = xkb_context_new(XKB_CONTEXT_NO_FLAGS);

    context->wlKeyboard = wl_seat_get_keyboard(seat);


    struct wl_keyboard_listener wlKeyboardListener = {lmfw_wl_keyboard_keymap, lmfw_wl_keyboard_enter, lmfw_wl_keyboard_leave, lmfw_wl_keyboard_key, lmfw_wl_keyboard_modifiers, lmfw_wl_keyboard_repeat_info};
    memcpy(&context->wlKeyboardListener, &wlKeyboardListener, sizeof(struct wl_keyboard_listener));

    wl_keyboard_add_listener(context->wlKeyboard, &context->wlKeyboardListener, context);

    context->wlPointer = wl_seat_get_pointer(seat);

    struct wl_pointer_listener wlPointerListener = {lmfw_wl_pointer_enter, lmfw_wl_pointer_leave, lmfw_wl_pointer_motion, lmfw_wl_pointer_button, lmfw_wl_pointer_axis, lmfw_wl_pointer_frame, lmfw_wl_pointer_axis_source, lmfw_wl_pointer_axis_stop, lmfw_wl_pointer_axis_discrete, lmfw_wl_pointer_axis_value120, lmfw_wl_pointer_axis_relative_direction};
    memcpy(&context->wlPointerListener, &wlPointerListener, sizeof(struct wl_pointer_listener));

    wl_pointer_add_listener(context->wlPointer, &context->wlPointerListener, context);

    if (context->wlRelativePointerManager) {
        context->wlRelativePointer = zwp_relative_pointer_manager_v1_get_relative_pointer(context->wlRelativePointerManager, context->wlPointer);

        struct zwp_relative_pointer_v1_listener wlRelativePointerListener = {lmfw_wl_pointer_relative_motion};
        memcpy(&context->wlRelativePointerListener, &wlRelativePointerListener, sizeof(struct zwp_relative_pointer_v1_listener));

        zwp_relative_pointer_v1_add_listener(context->wlRelativePointer, &context->wlRelativePointerListener, context);
    }
}

void lmfw_wl_seat_name(void* data, struct wl_seat* seat, const char* name) {

}

void lmfw_wl_keyboard_keymap(void* data, struct wl_keyboard* wlKeyboard, uint32_t format, int32_t fd, uint32_t size) {
    lmfw_context* context = data;

    char* keymapString = mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);

    context->wlXkbKeymap = xkb_keymap_new_from_string(context->wlXkbContext, keymapString, XKB_KEYMAP_FORMAT_TEXT_V1, XKB_KEYMAP_COMPILE_NO_FLAGS);
    context->wlXkbState = xkb_state_new(context->wlXkbKeymap);
    munmap(keymapString, size);
    close(fd);
}

void lmfw_wl_keyboard_enter(void* data, struct wl_keyboard* wlKeyboard, uint32_t serial, struct wl_surface* surface, struct wl_array* keys) {
    lmfw_context* context = data;

    for (uint32_t i = 0; i < context->lmfwWindowTail; i++) {
        if (context->lmfwWindows[i].platformWindowData.wlWindowData->wlSurface == surface) {
            context->wlKeyboardFocusedLmfwWindow = i;
            lmfw_window_focused_event_enqueue(&context->lmfwWindows[i]);
            return;
        }
    }
}

void lmfw_wl_keyboard_leave(void* data, struct wl_keyboard* wlKeyboard, uint32_t serial, struct wl_surface* surface) {
    lmfw_context* context = data;

    for (uint32_t i = 0; i < context->lmfwWindowTail; i++) {
        if (context->lmfwWindows[i].platformWindowData.wlWindowData->wlSurface == surface && context->wlKeyboardFocusedLmfwWindow == i) {
            context->wlKeyboardFocusedLmfwWindow = LMFW_WINDOW_INVALID;
            lmfw_window_unfocused_event_enqueue(&context->lmfwWindows[i]);
            return;
        }
    }
}

void lmfw_wl_keyboard_key(void* data, struct wl_keyboard* wlKeyboard, uint32_t serial, uint32_t time, uint32_t key, uint32_t state) {
    lmfw_context* context = data;

    uint32_t sym = xkb_state_key_get_one_sym(context->wlXkbState, key + 8);

    lmfw_key lmfwKey = evdev_to_lmfw_key(key);

    if (LMFW_UNLIKELY(context->wlKeyboardFocusedLmfwWindow >= context->lmfwWindowTail || lmfwKey == LMFW_KEY_ENUM_MAX)) return;

    if (state == WL_KEYBOARD_KEY_STATE_PRESSED) {
        lmfw_key_pressed_event_enqueue(&context->lmfwWindows[context->wlKeyboardFocusedLmfwWindow], lmfwKey, sym);
    } else {
        lmfw_key_released_event_enqueue(&context->lmfwWindows[context->wlKeyboardFocusedLmfwWindow], lmfwKey, sym);
    }
}

void lmfw_wl_keyboard_modifiers(void* data, struct wl_keyboard* wlKeyboard, uint32_t serial, uint32_t modsDepressed, uint32_t modsLatched, uint32_t modsLocked, uint32_t group) {
    lmfw_context* context = data;
    xkb_state_update_mask(context->wlXkbState, modsDepressed, modsLatched, modsLocked, 0, 0, group);
}

void lmfw_wl_keyboard_repeat_info(void* data, struct wl_keyboard* wlKeyboard, int32_t rate, int32_t delay) {

}

void lmfw_wl_pointer_enter(void *data, struct wl_pointer* wlPointer, uint32_t serial, struct wl_surface* surface, wl_fixed_t surfaceX, wl_fixed_t surfaceY) {
    lmfw_context* context = data;

    for (uint32_t i = 0; i < context->lmfwWindowTail; i++) {
        if (context->lmfwWindows[i].platformWindowData.wlWindowData->wlSurface == surface) {
            lmfw_window_data* windowData = &context->lmfwWindows[i];

            lmfw_mouse_enter_event_enqueue(windowData);
            lmfw_mouse_motion_event_enqueue(windowData, (surfaceX + 0b10000000) >> 8, (surfaceY + 0b10000000) >> 8);

            context->wlPointerFocusedLmfwWindow = i;
            return;
        }
    }
}

void lmfw_wl_pointer_leave(void *data, struct wl_pointer* wlPointer, uint32_t serial, struct wl_surface* surface) {
    lmfw_context* context = data;

    for (uint32_t i = 0; i < context->lmfwWindowTail; i++) {
        if (context->lmfwWindows[i].platformWindowData.wlWindowData->wlSurface == surface && context->wlPointerFocusedLmfwWindow == i) {
            lmfw_mouse_leave_event_enqueue(&context->lmfwWindows[i]);

            context->wlPointerFocusedLmfwWindow = LMFW_WINDOW_INVALID;
            return;
        }
    }
}

void lmfw_wl_pointer_motion(void *data, struct wl_pointer* wlPointer, uint32_t time, wl_fixed_t surfaceX, wl_fixed_t surfaceY) {
    lmfw_context* context = data;

    if (LMFW_UNLIKELY(context->wlPointerFocusedLmfwWindow >= context->lmfwWindowTail)) return;
    lmfw_mouse_motion_event_enqueue(&context->lmfwWindows[context->wlPointerFocusedLmfwWindow], (surfaceX + 0b10000000) >> 8, (surfaceY + 0b10000000) >> 8);
}

void lmfw_wl_pointer_button(void *data, struct wl_pointer* wlPointer, uint32_t serial, uint32_t time, uint32_t button, uint32_t state) {
    lmfw_context* context = data;

    if (LMFW_UNLIKELY(context->wlPointerFocusedLmfwWindow >= context->lmfwWindowTail)) return;

    if (state == WL_POINTER_BUTTON_STATE_PRESSED) {
        lmfw_mouse_button_pressed_event_enqueue(&context->lmfwWindows[context->wlPointerFocusedLmfwWindow], evdev_to_lmfw_mouse_button(button));
        return;
    }

    lmfw_mouse_button_released_event_enqueue(&context->lmfwWindows[context->wlPointerFocusedLmfwWindow], evdev_to_lmfw_mouse_button(button));
}

void lmfw_wl_pointer_axis(void* data, struct wl_pointer* wlPointer, uint32_t time, uint32_t axis, wl_fixed_t value) {
    lmfw_context* context = data;

    if (LMFW_UNLIKELY(context->wlPointerFocusedLmfwWindow >= context->lmfwWindowTail || axis > 1)) return;
    context->lmfwWindows[context->wlPointerFocusedLmfwWindow].platformWindowData.wlWindowData->pendingAxis[axis] += wl_fixed_to_double(value);
}

void lmfw_wl_pointer_frame(void* data, struct wl_pointer* wlPointer) {
    lmfw_context* context = data;

    if (LMFW_UNLIKELY(context->wlPointerFocusedLmfwWindow >= context->lmfwWindowTail)) return;
    lmfw_window_data* windowData = &context->lmfwWindows[context->wlPointerFocusedLmfwWindow];

    float x;
    float y;

    if (windowData->platformWindowData.wlWindowData->pendingAxisValue120[1] || windowData->platformWindowData.wlWindowData->pendingAxisValue120[0]) {
        x = (float)windowData->platformWindowData.wlWindowData->pendingAxisValue120[1] / 120.0f;
        y = (float)windowData->platformWindowData.wlWindowData->pendingAxisValue120[0] / 120.0f;
    } else if (windowData->platformWindowData.wlWindowData->pendingAxisDiscrete[1] || windowData->platformWindowData.wlWindowData->pendingAxisDiscrete[0]) {
        x = (float)windowData->platformWindowData.wlWindowData->pendingAxisDiscrete[1];
        y = (float)windowData->platformWindowData.wlWindowData->pendingAxisDiscrete[0];
    } else {
        x = (float)windowData->platformWindowData.wlWindowData->pendingAxis[1];
        y = (float)windowData->platformWindowData.wlWindowData->pendingAxis[0];
    }

    lmfw_mouse_scroll_event_enqueue(windowData, x, y, windowData->platformWindowData.wlWindowData->discrete);

    windowData->platformWindowData.wlWindowData->pendingAxis[0] = 0;
    windowData->platformWindowData.wlWindowData->pendingAxis[1] = 0;
    windowData->platformWindowData.wlWindowData->pendingAxisDiscrete[0] = 0;
    windowData->platformWindowData.wlWindowData->pendingAxisDiscrete[1] = 0;
    windowData->platformWindowData.wlWindowData->pendingAxisValue120[0] = 0;
    windowData->platformWindowData.wlWindowData->pendingAxisValue120[1] = 0;
    windowData->platformWindowData.wlWindowData->discrete = false;
}

void lmfw_wl_pointer_axis_source(void* data, struct wl_pointer* wlPointer, uint32_t axisSource) {
    lmfw_context* context = data;

    if (LMFW_UNLIKELY(context->wlPointerFocusedLmfwWindow >= context->lmfwWindowTail)) return;
    context->lmfwWindows[context->wlPointerFocusedLmfwWindow].platformWindowData.wlWindowData->discrete = axisSource == WL_POINTER_AXIS_SOURCE_WHEEL || axisSource == WL_POINTER_AXIS_SOURCE_WHEEL_TILT;
}

void lmfw_wl_pointer_axis_stop(void* data, struct wl_pointer* wlPointer, uint32_t time, uint32_t axis) {

}

void lmfw_wl_pointer_axis_discrete(void* data, struct wl_pointer* wlPointer, uint32_t axis, int32_t discrete) {
    lmfw_context* context = data;

    if (LMFW_UNLIKELY(context->wlPointerFocusedLmfwWindow >= context->lmfwWindowTail || axis > 1)) return;
    context->lmfwWindows[context->wlPointerFocusedLmfwWindow].platformWindowData.wlWindowData->pendingAxisDiscrete[axis] += discrete;
}

void lmfw_wl_pointer_axis_value120(void* data, struct wl_pointer* wlPointer, uint32_t axis, int32_t value120) {
    lmfw_context* context = data;

    if (LMFW_UNLIKELY(context->wlPointerFocusedLmfwWindow >= context->lmfwWindowTail || axis > 1)) return;
    context->lmfwWindows[context->wlPointerFocusedLmfwWindow].platformWindowData.wlWindowData->pendingAxisValue120[axis] += value120;
}

void lmfw_wl_pointer_axis_relative_direction(void* data, struct wl_pointer* wlPointer, uint32_t axis, uint32_t direction) {

}

void lmfw_wl_pointer_relative_motion(void *data, struct zwp_relative_pointer_v1 *wlRelativePointer, uint32_t utimeHigh, uint32_t utimeLow, wl_fixed_t dx, wl_fixed_t dy, wl_fixed_t dxUnaccel, wl_fixed_t dyUnaccel) {
    lmfw_context* context = data;

    if (LMFW_UNLIKELY(context->wlPointerFocusedLmfwWindow >= context->lmfwWindowTail)) return;
    lmfw_mouse_motion_raw_event_enqueue(&context->lmfwWindows[context->wlPointerFocusedLmfwWindow], (float)wl_fixed_to_double(dx), (float)wl_fixed_to_double(dy));
}

void lmfw_wl_xdg_ping(void* data, struct xdg_wm_base* shell, uint32_t serial) {
    xdg_wm_base_pong(shell, serial);
}

void lmfw_wl_registry_global(void* data, struct wl_registry* registry, uint32_t name, const char* interface, uint32_t version) {
    lmfw_context* context = data;

    if (!strcmp(interface, wl_compositor_interface.name)) {
        context->wlCompositor = wl_registry_bind(registry, name, &wl_compositor_interface, LMFW_WL_VERSION);
    }

    if (!strcmp(interface, zwp_relative_pointer_manager_v1_interface.name)) {
        context->wlRelativePointerManager = wl_registry_bind(registry, name, &zwp_relative_pointer_manager_v1_interface, 1);
    }

    #ifdef LMFW_SHM_ENABLED
    else if (!strcmp(interface, wl_shm_interface.name)) {
        context->wlSharedMemory = wl_registry_bind(registry, name, &wl_shm_interface, version);
    }
    #endif

    else if (!strcmp(interface, xdg_wm_base_interface.name)) {
        context->xdgShell = wl_registry_bind(registry, name, &xdg_wm_base_interface, version);

        struct xdg_wm_base_listener xdgWmBaseListener = {lmfw_wl_xdg_ping};
        memcpy(&context->xdgWmBaseListener, &xdgWmBaseListener, sizeof(struct xdg_wm_base_listener));

        xdg_wm_base_add_listener(context->xdgShell, &context->xdgWmBaseListener, NULL);
    }
    else if (!strcmp(interface, zxdg_decoration_manager_v1_interface.name)) {
        context->xdgDecorationManager = wl_registry_bind(registry, name, &zxdg_decoration_manager_v1_interface, 1);
    }
    else if (!strcmp(interface, wl_seat_interface.name)) {
        context->wlSeat = wl_registry_bind(registry, name, &wl_seat_interface, 1);

        struct wl_seat_listener wlSeatListener = {lmfw_wl_seat_capabilities, lmfw_wl_seat_name};
        memcpy(&context->wlSeatListener, &wlSeatListener, sizeof(struct wl_seat_listener));

        wl_seat_add_listener(context->wlSeat, &context->wlSeatListener, context);
    }
}

void lmfw_wl_registry_global_remove(void* data, struct wl_registry* registry, uint32_t name) {

}
#endif

#ifdef LMFW_XCB

void lmfw_xcb_init(lmfw_context* context) {
    context->xcbPointerFocusedLmfwWindow = LMFW_WINDOW_INVALID;

    context->xcbConnection = xcb_connect(NULL, NULL);
    if (xcb_connection_has_error(context->xcbConnection)) {
        return;
    }

    xkb_x11_setup_xkb_extension(context->xcbConnection, XKB_X11_MIN_MAJOR_XKB_VERSION, XKB_X11_MIN_MINOR_XKB_VERSION, XKB_X11_SETUP_XKB_EXTENSION_NO_FLAGS, NULL, NULL, NULL, NULL);

    context->xcbXkbContext = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    int32_t deviceId = xkb_x11_get_core_keyboard_device_id(context->xcbConnection);

    context->xcbXkbKeymap = xkb_x11_keymap_new_from_device(context->xcbXkbContext, context->xcbConnection, deviceId, XKB_KEYMAP_COMPILE_NO_FLAGS);
    context->xcbXkbState = xkb_state_new(context->xcbXkbKeymap);
    context->xcbScreen = xcb_setup_roots_iterator(xcb_get_setup(context->xcbConnection)).data;

    const xcb_query_extension_reply_t* extData = xcb_get_extension_data(context->xcbConnection, &xcb_input_id);

    if (extData && extData->present) {
        context->xcbXInputMajorOpcode = extData->major_opcode;

        xcb_input_xi_query_version_cookie_t cookie = xcb_input_xi_query_version(context->xcbConnection, 2, 0);
        xcb_input_xi_query_version_reply_t* reply = xcb_input_xi_query_version_reply(context->xcbConnection, cookie, NULL);

        if (reply) {
            context->xcbXInput2Supported = reply->major_version >= 2;
            free(reply);
        }
    }
}

lmfw_window lmfw_xcb_create_window(lmfw_context* context, int16_t x, int16_t y, uint16_t width, uint16_t height, const char* title, bool inputPassthrough) {
    lmfw_window window = LMFW_WINDOW_INVALID;

    for (uint32_t i = 0; i < context->lmfwWindowTail; i++) {
        if (context->lmfwWindows[i].windowBackend == LMFW_WINDOW_BACKEND_NONE) {
            window = i;
            break;
        }
    }

    if (window == LMFW_WINDOW_INVALID) {
        window = context->lmfwWindowTail;
        context->lmfwWindowTail++;
    }

    if (context->lmfwWindowTail >= context->lmfwWindowCapacity) {
        uint32_t oldLmfwWindowCapacity = context->lmfwWindowCapacity;
        context->lmfwWindowCapacity = context->lmfwWindowCapacity ? context->lmfwWindowCapacity * 2 : 1;
        context->lmfwWindows = realloc(context->lmfwWindows, context->lmfwWindowCapacity * sizeof(lmfw_window_data));

        memset(&context->lmfwWindows[oldLmfwWindowCapacity], 0, (context->lmfwWindowCapacity - oldLmfwWindowCapacity) * sizeof(lmfw_window_data));
    }

    lmfw_window_data* windowData = &context->lmfwWindows[window];

    windowData->windowBackend = LMFW_WINDOW_BACKEND_XCB;
    windowData->eventQueue.capacity = LMFW_EVENT_QUEUE_STARTING_CAPACITY;
    windowData->eventQueue.events = malloc(LMFW_EVENT_QUEUE_STARTING_CAPACITY * sizeof(lmfw_event));
    windowData->platformWindowData.xcbWindowData = malloc(sizeof(lmfw_xcb_window_data));
    windowData->platformWindowData.xcbWindowData->xcbWindow = xcb_generate_id(context->xcbConnection);

    uint32_t mask = XCB_CW_BACK_PIXEL | XCB_CW_EVENT_MASK;
    uint32_t values[2] = {context->xcbScreen->white_pixel,
        XCB_EVENT_MASK_KEY_PRESS |
        XCB_EVENT_MASK_KEY_RELEASE |
        XCB_EVENT_MASK_BUTTON_PRESS |
        XCB_EVENT_MASK_BUTTON_RELEASE |
        XCB_EVENT_MASK_ENTER_WINDOW |
        XCB_EVENT_MASK_LEAVE_WINDOW |
        XCB_EVENT_MASK_POINTER_MOTION |
        XCB_EVENT_MASK_STRUCTURE_NOTIFY |
        XCB_EVENT_MASK_FOCUS_CHANGE
    };

    xcb_create_window(
        context->xcbConnection,
        XCB_COPY_FROM_PARENT,
        windowData->platformWindowData.xcbWindowData->xcbWindow,
        context->xcbScreen->root,
        x, y,
        width, height,
        0,
        XCB_WINDOW_CLASS_INPUT_OUTPUT,
        context->xcbScreen->root_visual,
        mask,
        values
    );

    if (context->xcbXInput2Supported) {
        struct {
            xcb_input_event_mask_t header;
            uint32_t mask;
        } mask;

        mask.header.deviceid = XCB_INPUT_DEVICE_ALL_MASTER;
        mask.header.mask_len = 1;
        mask.mask = XCB_INPUT_XI_EVENT_MASK_RAW_MOTION;

        xcb_input_xi_select_events(context->xcbConnection, context->xcbScreen->root, 1, &mask.header);
    }

    xcb_change_property(context->xcbConnection, XCB_PROP_MODE_REPLACE, window, XCB_ATOM_WM_NAME, XCB_ATOM_STRING, 8, strlen(title), title);
    xcb_map_window(context->xcbConnection, windowData->platformWindowData.xcbWindowData->xcbWindow);
    xcb_flush(context->xcbConnection);

    return window;
}

void lmfw_xcb_poll_events(lmfw_context* context, bool blocking) {
    xcb_generic_event_t* xcbEvent;

    while ((xcbEvent = xcb_poll_for_event(context->xcbConnection))) {
        switch (xcbEvent->response_type & 0b01111111) {
            case (XCB_KEY_PRESS): {
                xcb_key_press_event_t* xcbKeyPressEvent = (xcb_key_press_event_t*)xcbEvent;

                for (uint32_t i = 0; i < context->lmfwWindowTail; i++) {
                    if (context->lmfwWindows[i].windowBackend == LMFW_WINDOW_BACKEND_XCB && context->lmfwWindows[i].platformWindowData.xcbWindowData->xcbWindow == xcbKeyPressEvent->event) {
                        lmfw_key lmfwKey = evdev_to_lmfw_key(xcbKeyPressEvent->detail - 8);
                        if (lmfwKey != LMFW_KEY_ENUM_MAX) {
                            uint32_t sym = xkb_state_key_get_one_sym(context->xcbXkbState, xcbKeyPressEvent->detail);
                            lmfw_key_pressed_event_enqueue(&context->lmfwWindows[i], lmfwKey, sym);
                        }
                        break;
                    }
                }

                break;
            }
            case (XCB_KEY_RELEASE): {
                xcb_key_release_event_t* xcbKeyReleaseEvent = (xcb_key_release_event_t*)xcbEvent;

                for (uint32_t i = 0; i < context->lmfwWindowTail; i++) {
                    if (context->lmfwWindows[i].windowBackend == LMFW_WINDOW_BACKEND_XCB && context->lmfwWindows[i].platformWindowData.xcbWindowData->xcbWindow == xcbKeyReleaseEvent->event) {
                        lmfw_key lmfwKey = evdev_to_lmfw_key(xcbKeyReleaseEvent->detail - 8);
                        if (lmfwKey != LMFW_KEY_ENUM_MAX) {
                            uint32_t sym = xkb_state_key_get_one_sym(context->xcbXkbState, xcbKeyReleaseEvent->detail);
                            lmfw_key_released_event_enqueue(&context->lmfwWindows[i], lmfwKey, sym);
                        }
                        break;
                    }
                }

                break;
            }
            case (XCB_BUTTON_PRESS): {
                xcb_button_press_event_t* xcbButtonPressEvent = (xcb_button_press_event_t*)xcbEvent;

                for (uint32_t i = 0; i < context->lmfwWindowTail; i++) {
                    if (context->lmfwWindows[i].windowBackend == LMFW_WINDOW_BACKEND_XCB && context->lmfwWindows[i].platformWindowData.xcbWindowData->xcbWindow == xcbButtonPressEvent->event) {
                        switch (xcbButtonPressEvent->detail) {
                            case (1): lmfw_mouse_button_pressed_event_enqueue(&context->lmfwWindows[i], LMFW_MOUSE_BUTTON_LEFT); break;
                            case (2): lmfw_mouse_button_pressed_event_enqueue(&context->lmfwWindows[i], LMFW_MOUSE_BUTTON_MIDDLE); break;
                            case (3): lmfw_mouse_button_pressed_event_enqueue(&context->lmfwWindows[i], LMFW_MOUSE_BUTTON_RIGHT); break;
                            case (4): lmfw_mouse_scroll_event_enqueue(&context->lmfwWindows[i], 0.0f, 1.0f, true); break;
                            case (5): lmfw_mouse_scroll_event_enqueue(&context->lmfwWindows[i], 0.0f, -1.0f, true); break;
                            case (6): lmfw_mouse_scroll_event_enqueue(&context->lmfwWindows[i], 1.0f, 0.0f, true); break;
                            case (7): lmfw_mouse_scroll_event_enqueue(&context->lmfwWindows[i], -1.0f, 0.0f, true); break;
                            case (8): lmfw_mouse_button_pressed_event_enqueue(&context->lmfwWindows[i], LMFW_MOUSE_BUTTON_BACK); break;
                            case (9): lmfw_mouse_button_pressed_event_enqueue(&context->lmfwWindows[i], LMFW_MOUSE_BUTTON_FORWARD); break;
                            default: if (xcbButtonPressEvent->detail < 20) lmfw_mouse_button_pressed_event_enqueue(&context->lmfwWindows[i], xcbButtonPressEvent->detail - 10); break;
                        }

                        break;
                    }
                }
                break;
            }
            case (XCB_BUTTON_RELEASE): {
                xcb_button_release_event_t* xcbButtonReleaseEvent = (xcb_button_release_event_t*)xcbEvent;

                for (uint32_t i = 0; i < context->lmfwWindowTail; i++) {
                    if (context->lmfwWindows[i].windowBackend == LMFW_WINDOW_BACKEND_XCB && context->lmfwWindows[i].platformWindowData.xcbWindowData->xcbWindow == xcbButtonReleaseEvent->event) {
                        switch (xcbButtonReleaseEvent->detail) {
                            case (1): lmfw_mouse_button_released_event_enqueue(&context->lmfwWindows[i], LMFW_MOUSE_BUTTON_LEFT); break;
                            case (2): lmfw_mouse_button_released_event_enqueue(&context->lmfwWindows[i], LMFW_MOUSE_BUTTON_MIDDLE); break;
                            case (3): lmfw_mouse_button_released_event_enqueue(&context->lmfwWindows[i], LMFW_MOUSE_BUTTON_RIGHT); break;
                            case (4): break;
                            case (5): break;
                            case (6): break;
                            case (7): break;
                            case (8): lmfw_mouse_button_released_event_enqueue(&context->lmfwWindows[i], LMFW_MOUSE_BUTTON_BACK); break;
                            case (9): lmfw_mouse_button_released_event_enqueue(&context->lmfwWindows[i], LMFW_MOUSE_BUTTON_FORWARD); break;
                            default: if (xcbButtonReleaseEvent->detail < 20) lmfw_mouse_button_released_event_enqueue(&context->lmfwWindows[i], xcbButtonReleaseEvent->detail - 10); break;
                        }

                        break;
                    }
                }
                break;
            }
            case (XCB_MOTION_NOTIFY): {
                xcb_motion_notify_event_t* xcbMotionEvent = (xcb_motion_notify_event_t*)xcbEvent;

                for (uint32_t i = 0; i < context->lmfwWindowTail; i++) {
                    if (context->lmfwWindows[i].windowBackend == LMFW_WINDOW_BACKEND_XCB && context->lmfwWindows[i].platformWindowData.xcbWindowData->xcbWindow == xcbMotionEvent->event) {
                        lmfw_mouse_motion_event_enqueue(&context->lmfwWindows[i], xcbMotionEvent->event_x, xcbMotionEvent->event_y);
                        break;
                    }
                }

                break;
            }
            case (XCB_ENTER_NOTIFY): {
                xcb_enter_notify_event_t* xcbEnterNotifyEvent = (xcb_enter_notify_event_t*)xcbEvent;

                for (uint32_t i = 0; i < context->lmfwWindowTail; i++) {
                    if (context->lmfwWindows[i].windowBackend == LMFW_WINDOW_BACKEND_XCB && context->lmfwWindows[i].platformWindowData.xcbWindowData->xcbWindow == xcbEnterNotifyEvent->event) {
                        lmfw_mouse_enter_event_enqueue(&context->lmfwWindows[i]);

                        context->xcbPointerFocusedLmfwWindow = i;
                        break;
                    }
                }

                break;
            }
            case (XCB_LEAVE_NOTIFY): {
                xcb_leave_notify_event_t* xcbLeaveNotifyEvent = (xcb_leave_notify_event_t*)xcbEvent;

                for (uint32_t i = 0; i < context->lmfwWindowTail; i++) {
                    if (context->lmfwWindows[i].windowBackend == LMFW_WINDOW_BACKEND_XCB && context->lmfwWindows[i].platformWindowData.xcbWindowData->xcbWindow == xcbLeaveNotifyEvent->event) {
                        lmfw_mouse_leave_event_enqueue(&context->lmfwWindows[i]);

                        context->xcbPointerFocusedLmfwWindow = LMFW_WINDOW_INVALID;
                        break;
                    }
                }

                break;
            }
            case (XCB_FOCUS_IN): {
                xcb_focus_in_event_t* xcbFocusInEvent = (xcb_focus_in_event_t*)xcbEvent;

                for (uint32_t i = 0; i < context->lmfwWindowTail; i++) {
                    if (context->lmfwWindows[i].windowBackend == LMFW_WINDOW_BACKEND_XCB && context->lmfwWindows[i].platformWindowData.xcbWindowData->xcbWindow == xcbFocusInEvent->event) {
                        lmfw_window_focused_event_enqueue(&context->lmfwWindows[i]);
                        break;
                    }
                }

                break;
            }
            case (XCB_FOCUS_OUT): {
                xcb_focus_out_event_t* xcbFocusOutEvent = (xcb_focus_out_event_t*)xcbEvent;

                for (uint32_t i = 0; i < context->lmfwWindowTail; i++) {
                    if (context->lmfwWindows[i].windowBackend == LMFW_WINDOW_BACKEND_XCB && context->lmfwWindows[i].platformWindowData.xcbWindowData->xcbWindow == xcbFocusOutEvent->event) {
                        lmfw_window_unfocused_event_enqueue(&context->lmfwWindows[i]);
                        break;
                    }
                }

                break;
            }
            case (XCB_CONFIGURE_NOTIFY): {
                xcb_configure_notify_event_t* xcbConfigureEvent = (xcb_configure_notify_event_t*)xcbEvent;

                for (uint32_t i = 0; i < context->lmfwWindowTail; i++) {
                    if (context->lmfwWindows[i].windowBackend == LMFW_WINDOW_BACKEND_XCB && context->lmfwWindows[i].platformWindowData.xcbWindowData->xcbWindow == xcbConfigureEvent->window) {
                        lmfw_window_resized_event_enqueue(&context->lmfwWindows[i], xcbConfigureEvent->width, xcbConfigureEvent->height);

                        if (xcbEvent->response_type & 0b10000000) lmfw_window_moved_event_enqueue(&context->lmfwWindows[i], xcbConfigureEvent->x, xcbConfigureEvent->y);
                        break;
                    }
                }

                break;
            }
            case (XCB_CLIENT_MESSAGE): {
                xcb_client_message_event_t* xcbClientMessageEvent = (xcb_client_message_event_t*)xcbEvent;

                xcb_intern_atom_cookie_t wmProtocolsCookie = xcb_intern_atom(context->xcbConnection, false, strlen("WM_PROTOCOLS"), "WM_PROTOCOLS");
                xcb_intern_atom_reply_t* wmProtocolsReply = xcb_intern_atom_reply(context->xcbConnection, wmProtocolsCookie, NULL);
                if (!wmProtocolsReply) break;

                xcb_intern_atom_cookie_t wmDeleteWindowCookie = xcb_intern_atom(context->xcbConnection, false, strlen("WM_DELETE_WINDOW"), "WM_DELETE_WINDOW");
                xcb_intern_atom_reply_t* wmDeleteWindowReply = xcb_intern_atom_reply(context->xcbConnection, wmDeleteWindowCookie, NULL);
                if (!wmDeleteWindowReply) {
                    free(wmProtocolsReply);
                    break;
                }

                if (xcbClientMessageEvent->type == wmProtocolsReply->atom && xcbClientMessageEvent->data.data32[0] == wmDeleteWindowReply->atom) {
                    for (uint32_t i = 0; i < context->lmfwWindowTail; i++) {
                        if (context->lmfwWindows[i].windowBackend == LMFW_WINDOW_BACKEND_XCB && context->lmfwWindows[i].platformWindowData.xcbWindowData->xcbWindow == xcbClientMessageEvent->window) {
                            lmfw_window_closed_event_enqueue(&context->lmfwWindows[i]);
                            break;
                        }
                    }
                }

                break;
            }
            case (XCB_GE_GENERIC): {
                xcb_ge_generic_event_t* xcbGeGenericEvent = (xcb_ge_generic_event_t*)xcbEvent;

                if (xcbGeGenericEvent->extension == context->xcbXInputMajorOpcode && xcbGeGenericEvent->event_type == XCB_INPUT_RAW_MOTION && context->xcbPointerFocusedLmfwWindow != LMFW_WINDOW_INVALID) {
                    xcb_input_raw_motion_event_t* xcbRawMotionEvent = (xcb_input_raw_motion_event_t*)xcbEvent;

                    uint32_t* valuatorMask = xcb_input_raw_button_press_valuator_mask(xcbRawMotionEvent);
                    xcb_input_fp3232_t* rawValues = xcb_input_raw_button_press_axisvalues(xcbRawMotionEvent);
                    uint32_t maskLen = xcb_input_raw_button_press_valuator_mask_length(xcbRawMotionEvent);

                    double x = 0.0;
                    double y = 0.0;

                    if (maskLen > 0) {
                        if (valuatorMask[0] & (0b1)) {
                            xcb_input_fp3232_t v = rawValues[0];
                            x = (double)v.integral + (double)v.frac / 4294967296.0;
                        }

                        if (valuatorMask[0] & (0b10)) {
                            xcb_input_fp3232_t v = rawValues[valuatorMask[0] & (0b1)];
                            y = (double)v.integral + (double)v.frac / 4294967296.0;
                        }
                    }

                    lmfw_mouse_motion_raw_event_enqueue(&context->lmfwWindows[context->xcbPointerFocusedLmfwWindow], (float)x, (float)y);
                }

                break;
            }
            default: {
                break;
            }
        }

        free(xcbEvent);
    }
}

void lmfw_xcb_close_window(lmfw_context* context, lmfw_window window) {
    lmfw_window_data* windowData = &context->lmfwWindows[window];

    if (window == context->xcbPointerFocusedLmfwWindow) context->xcbPointerFocusedLmfwWindow = LMFW_WINDOW_INVALID;

    xcb_destroy_window(context->xcbConnection, windowData->platformWindowData.xcbWindowData->xcbWindow);

    xcb_flush(context->xcbConnection);

    free(windowData->platformWindowData.xcbWindowData);

    free(windowData->eventQueue.events);
    windowData->windowBackend = LMFW_WINDOW_BACKEND_NONE;
}

void lmfw_xcb_shutdown(lmfw_context* context) {
    context->xcbPointerFocusedLmfwWindow = LMFW_WINDOW_INVALID;

    xkb_state_unref(context->xcbXkbState);
    xkb_keymap_unref(context->xcbXkbKeymap);
    xkb_context_unref(context->xcbXkbContext);

    xcb_disconnect(context->xcbConnection);
}
#endif
