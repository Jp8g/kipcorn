#ifndef LMFW
#define LMFW

#define _GNU_SOURCE

#define LMFW_WL
#define LMFW_XCB

#ifdef LMFW_WL
#include <wayland/xdg-shell.h>
#include <wayland-client-core.h>
#include <wayland-client-protocol.h>
#include <wayland-util.h>
#include <xkbcommon/xkbcommon.h>
#include <sys/mman.h>
#include <sys/poll.h>
#include <wayland/fractional-scale-v1.h>
#include <wayland/pointer-constraints-unstable-v1.h>
#include <wayland/primary-selection-unstable-v1.h>
#include <wayland/relative-pointer-unstable-v1.h>
#include <wayland/xdg-decoration-unstable-v1.h>
#endif


#ifdef LMFW_XCB
#include <xcb/xcb.h>
#include <xcb/xinput.h>
#include <xcb/xkb.h>
#include <xkbcommon/xkbcommon.h>
#include <xkbcommon/xkbcommon-x11.h>

#ifdef LMFW_SHM_ENABLED
#include <xcb/shm.h>
#endif

#endif

#include <stdint.h>
#include <unistd.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#define LMFW_WINDOW_INVALID UINT32_MAX
#define LMFW_WL_VERSION 4

#define LMFW_LIKELY(x) (__builtin_expect(!!(x), 1))
#define LMFW_UNLIKELY(x) (__builtin_expect(!!(x), 0))

typedef uint8_t lmfw_key; enum lmfw_key_enum {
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
    LMFW_KEY_F11,
    LMFW_KEY_F12,
    LMFW_KEY_KP_ENTER,
    LMFW_KEY_RIGHTCTRL,
    LMFW_KEY_KP_SLASH,
    LMFW_KEY_PRINTSCREEN,
    LMFW_KEY_RIGHTALT,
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
    LMFW_KEY_LEFTMETA,
    LMFW_KEY_RIGHTMETA,
    LMFW_KEY_ENUM_MAX,
};

typedef uint8_t lmfw_mouse_button; enum lmfw_mouse_button_enum {
    LMFW_MOUSE_BUTTON_0, /**< Miscellaneous Mouse Button 0 */
    LMFW_MOUSE_BUTTON_1, /**< Miscellaneous Mouse Button 1 */
    LMFW_MOUSE_BUTTON_2, /**< Miscellaneous Mouse Button 2 */
    LMFW_MOUSE_BUTTON_3, /**< Miscellaneous Mouse Button 3 */
    LMFW_MOUSE_BUTTON_4, /**< Miscellaneous Mouse Button 4 */
    LMFW_MOUSE_BUTTON_5, /**< Miscellaneous Mouse Button 5 */
    LMFW_MOUSE_BUTTON_6, /**< Miscellaneous Mouse Button 6 */
    LMFW_MOUSE_BUTTON_7, /**< Miscellaneous Mouse Button 7 */
    LMFW_MOUSE_BUTTON_8, /**< Miscellaneous Mouse Button 8 */
    LMFW_MOUSE_BUTTON_9, /**< Miscellaneous Mouse Button 9 */

    LMFW_MOUSE_BUTTON_LEFT,
    LMFW_MOUSE_BUTTON_RIGHT,
    LMFW_MOUSE_BUTTON_MIDDLE,

    LMFW_MOUSE_BUTTON_FORWARD, /**< Forward Mouse Button */
    LMFW_MOUSE_BUTTON_BACK,    /**< Back Mouse Button */

    LMFW_MOUSE_BUTTON_ENUM_MAX,
};

typedef uint8_t lmfw_gamepad_button; enum lmfw_gamepad_button_enum {
    LMFW_GP_DOWN,
    LMFW_GP_RIGHT,
    LMFW_GP_UP,
    LMFW_GP_LEFT,

    LMFW_GP_LB, /**< Left Bumper */
    LMFW_GP_RB, /**< Right Bumper */
    LMFW_GP_LT, /**< Left Trigger */
    LMFW_GP_RT, /**< Right Trigger */

    LMFW_GP_CENTER_LEFT, /**< Button to the left of the central button */

    LMFW_GP_XBOX_VIEW    = LMFW_GP_CENTER_LEFT, /**< Alias for LMFW_GP_CENTER_LEFT */
    LMFW_GP_PS_SHARE     = LMFW_GP_CENTER_LEFT, /**< Alias for LMFW_GP_CENTER_LEFT */
    LMFW_GP_SWITCH_MINUS = LMFW_GP_CENTER_LEFT, /**< Alias for LMFW_GP_CENTER_LEFT */

    LMFW_GP_CENTER_RIGHT, /**< Button to the right of the central button */

    LMFW_GP_XBOX_MENU   = LMFW_GP_CENTER_RIGHT, /**< Alias for LMFW_GP_CENTER_RIGHT */
    LMFW_GP_PS_OPTIONS  = LMFW_GP_CENTER_RIGHT, /**< Alias for LMFW_GP_CENTER_RIGHT */
    LMFW_GP_SWITCH_PLUS = LMFW_GP_CENTER_RIGHT, /**< Alias for LMFW_GP_CENTER_RIGHT */

    LMFW_GP_CENTER, /**< Central Gamepad Button */

    LMFW_GP_XBOX_HOME   = LMFW_GP_CENTER, /**< Alias for LMFW_GP_CENTER */
    LMFW_GP_PS_HOME     = LMFW_GP_CENTER, /**< Alias for LMFW_GP_CENTER */
    LMFW_GP_SWITCH_HOME = LMFW_GP_CENTER, /**< Alias for LMFW_GP_CENTER */

    LMFW_GP_STICK_LEFT,  /**< Left Joystick Pressed */
    LMFW_GP_STICK_RIGHT, /**< Right Joystick Pressed */

    LMFW_GP_ENUM_MAX,
};

typedef uint8_t lmfw_window_backend;

#define LMFW_WINDOW_BACKEND_NONE       ((lmfw_window_backend)0b00000000)
#define LMFW_WINDOW_BACKEND_WL         ((lmfw_window_backend)0b00000001)
#define LMFW_WINDOW_BACKEND_XCB        ((lmfw_window_backend)0b00000010)
#define LMFW_WINDOW_BACKEND_WIN32      ((lmfw_window_backend)0b00000011)
#define LMFW_WINDOW_BACKEND_COCOA      ((lmfw_window_backend)0b00000100)

typedef uint32_t lmfw_window;

typedef uint8_t lmfw_event_type; enum lmfw_event_type_enum {
    LMFW_EVENT_TYPE_KEY_PRESSED,
    LMFW_EVENT_TYPE_KEY_RELEASED,

    LMFW_EVENT_TYPE_TEXT_INPUT,

    LMFW_EVENT_TYPE_MOUSE_BUTTON_PRESSED,
    LMFW_EVENT_TYPE_MOUSE_BUTTON_RELEASED,

    LMFW_EVENT_TYPE_MOUSE_SCROLL,
    LMFW_EVENT_TYPE_MOUSE_MOTION,
    LMFW_EVENT_TYPE_MOUSE_MOTION_RAW,

    LMFW_EVENT_TYPE_MOUSE_ENTER,
    LMFW_EVENT_TYPE_MOUSE_LEAVE,

    LMFW_EVENT_TYPE_WINDOW_FOCUSED,
    LMFW_EVENT_TYPE_WINDOW_UNFOCUSED,

    LMFW_EVENT_TYPE_CONTENT_SCALE_CHANGED,
    LMFW_EVENT_TYPE_WINDOW_RESIZED,
    LMFW_EVENT_TYPE_WINDOW_MOVED,

    LMFW_EVENT_TYPE_WINDOW_CLOSED,

    LMFW_EVENT_TYPE_ENUM_MAX,
};

#define LMFW_EVENT_QUEUE_STARTING_CAPACITY 32

typedef struct {
    uint8_t padding[7];
    lmfw_event_type eventType;
} lmfw_event_generic;

typedef struct {
    uint32_t sym;
    lmfw_key key;
    uint8_t padding[2];
    lmfw_event_type eventType;
} lmfw_key_pressed_event;

typedef struct {
    uint32_t sym;
    lmfw_key key;
    uint8_t padding[2];
    lmfw_event_type eventType;
} lmfw_key_released_event;

typedef struct {
    uint8_t chars[6]; /**< utf-8 chars */
    uint8_t textInputLength;
    lmfw_event_type eventType;
} lmfw_text_input_event;

typedef struct {
    lmfw_mouse_button mouseButton;
    uint8_t padding[6];
    lmfw_event_type eventType;
} lmfw_mouse_button_pressed_event;

typedef struct {
    lmfw_mouse_button mouseButton;
    uint8_t padding[6];
    lmfw_event_type eventType;
} lmfw_mouse_button_released_event;

typedef struct {
    uint8_t f24vec2[6]; /**< Vector of 2 quantized floats with 8 bits of mantissa removed */
    bool discrete;
    lmfw_event_type eventType;
} lmfw_mouse_scroll_event;

typedef struct {
    uint8_t i28vec2[7]; /**< Vector of 2 signed 28 bit integers (pixels relative to window origin) */
    lmfw_event_type eventType;
} lmfw_mouse_motion_event;

typedef struct {
    uint8_t f28vec2[7]; /**< Vector of 2 quantized floats with 4 bits of mantissa removed */
    lmfw_event_type eventType;
} lmfw_mouse_motion_raw_event;

typedef struct {
    uint8_t padding[7];
    lmfw_event_type eventType;
} lmfw_mouse_enter_event;

typedef struct {
    uint8_t padding[7];
    lmfw_event_type eventType;
} lmfw_mouse_leave_event;

typedef struct {
    uint8_t padding[7];
    lmfw_event_type eventType;
} lmfw_window_focused_event;

typedef struct {
    uint8_t padding[7];
    lmfw_event_type eventType;
} lmfw_window_unfocused_event;

typedef struct {
    float scale;
    uint8_t padding[3];
    lmfw_event_type eventType;
} lmfw_content_scale_changed_event;

typedef struct {
    uint8_t u28vec2[7]; /**< Vector of 2 unsigned 28 bit integers */
    lmfw_event_type eventType;
} lmfw_window_resized_event;

typedef struct {
    uint8_t i28vec2[7]; /**< Vector of 2 signed 28 bit integers */
    lmfw_event_type eventType;
} lmfw_window_moved_event;

typedef struct {
    uint8_t padding[7];
    lmfw_event_type eventType;
} lmfw_window_closed_event;

typedef union {
    lmfw_event_generic generic;
    lmfw_key_pressed_event keyPressed;
    lmfw_key_released_event keyReleased;
    lmfw_text_input_event textInput; //
    lmfw_mouse_button_pressed_event mouseButtonPressed;
    lmfw_mouse_button_released_event mouseButtonReleased;
    lmfw_mouse_scroll_event mouseScroll;
    lmfw_mouse_motion_event mouseMotion;
    lmfw_mouse_motion_raw_event mouseMotionRaw;
    lmfw_mouse_enter_event mouseEnter;
    lmfw_mouse_leave_event mouseLeave;
    lmfw_window_focused_event windowFocused;
    lmfw_window_unfocused_event windowUnfocused;
    lmfw_content_scale_changed_event contentScaleChanged; //
    lmfw_window_resized_event windowResized;
    lmfw_window_moved_event windowMoved;
    lmfw_window_closed_event windowClosed;
} lmfw_event;

#ifdef LMFW_WL
typedef struct {
    void* context;
    struct wl_surface* wlSurface;
    struct xdg_surface* xdgSurface;
    struct xdg_toplevel* xdgToplevel;
    struct zxdg_toplevel_decoration_v1* xdgDecorations;

    float pendingAxis[2];
    int32_t pendingAxisDiscrete[2];
    int32_t pendingAxisValue120[2];

    bool discrete;

    int32_t pendingWidthConfiguration;
    int32_t pendingHeightConfiguration;

    bool decorationsEnabled;
} lmfw_wl_window_data;
#endif

#ifdef LMFW_XCB
typedef struct {
    xcb_window_t xcbWindow;
} lmfw_xcb_window_data;
#endif

typedef struct {
    union {
        #ifdef LMFW_WL
        lmfw_wl_window_data* wlWindowData;
        #endif
        #ifdef LMFW_XCB
        lmfw_xcb_window_data* xcbWindowData;
        #endif
    } platformWindowData;

    struct {
        lmfw_event* events;
        uint32_t capacity;
        uint32_t head;
        uint32_t tail;
    } eventQueue;

    lmfw_window_backend windowBackend;
} lmfw_window_data;

typedef struct {
    lmfw_window_data* lmfwWindows;
    uint32_t lmfwWindowTail;
    uint32_t lmfwWindowCapacity;

    #ifdef LMFW_WL
    struct wl_compositor* wlCompositor;
    struct zwp_relative_pointer_manager_v1* wlRelativePointerManager;
    struct wl_display* wlDisplay;
    struct wl_registry* wlRegistry;
    struct xdg_wm_base* xdgShell;
    struct zxdg_decoration_manager_v1* xdgDecorationManager;

    struct xdg_surface_listener xdgSurfaceListener;
    struct xdg_toplevel_listener xdgToplevelListener;
    struct wl_keyboard_listener wlKeyboardListener;
    struct wl_pointer_listener wlPointerListener;
    struct zwp_relative_pointer_v1_listener wlRelativePointerListener;
    struct xdg_wm_base_listener xdgWmBaseListener;
    struct wl_seat_listener wlSeatListener;
    struct wl_registry_listener registryListener;

    #ifdef LMFW_SHM_ENABLED
    struct wl_shm* wlSharedMemory;
    #endif

    struct wl_seat* wlSeat;
    struct wl_keyboard* wlKeyboard;
    struct xkb_context* wlXkbContext;
    struct xkb_keymap* wlXkbKeymap;
    struct xkb_state* wlXkbState;
    struct wl_pointer* wlPointer;
    struct zwp_relative_pointer_v1* wlRelativePointer;
    lmfw_window wlKeyboardFocusedLmfwWindow;
    lmfw_window wlPointerFocusedLmfwWindow;
    #endif

    #ifdef LMFW_XCB
    xcb_connection_t* xcbConnection;
    xcb_screen_t* xcbScreen;
    struct xkb_context* xcbXkbContext;
    struct xkb_keymap* xcbXkbKeymap;
    struct xkb_state* xcbXkbState;
    lmfw_window xcbPointerFocusedLmfwWindow;
    bool xcbXInput2Supported;
    uint8_t xcbXInputMajorOpcode;
    #endif
} lmfw_context;

#ifdef __cplusplus
extern "C" {
#endif

lmfw_window_backend lmfw_get_window_backend(lmfw_context* context, lmfw_window window);
lmfw_event lmfw_get_next_event(lmfw_context* context, lmfw_window window);

void lmfw_unpack_i28vec2(const uint8_t packed[7], int32_t* a, int32_t* b);
void lmfw_unpack_u28vec2(const uint8_t packed[7], uint32_t* a, uint32_t* b);
void lmfw_unpack_f28vec2(const uint8_t packed[7], float* a, float* b);
void lmfw_unpack_f24vec2(const uint8_t packed[6], float* a, float* b);

void lmfw_shutdown(lmfw_context* context);

#ifdef LMFW_WL
void lmfw_wl_init(lmfw_context* context);
lmfw_window lmfw_wl_create_window(lmfw_context* context, uint32_t width, uint32_t height, const char* title, bool windowDecorations, bool inputPassthrough);
void lmfw_wl_poll_events(lmfw_context* context, bool blocking);
void lmfw_wl_close_window(lmfw_context* context, lmfw_window window);
void lmfw_wl_shutdown(lmfw_context* context);
#endif

#ifdef LMFW_XCB
void lmfw_xcb_init(lmfw_context* context);
lmfw_window lmfw_xcb_create_window(lmfw_context* context, int16_t x, int16_t y, uint16_t width, uint16_t height, const char* title, bool inputPassthrough);
void lmfw_xcb_poll_events(lmfw_context* context, bool blocking);
void lmfw_xcb_close_window(lmfw_context* context, lmfw_window window);
void lmfw_xcb_shutdown(lmfw_context* context);
#endif

#ifdef __cplusplus
}
#endif

#endif
