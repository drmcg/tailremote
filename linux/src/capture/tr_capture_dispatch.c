#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "tr_capture_internal.h"

#include <stdlib.h>
#include <string.h>

bool tr_capture_is_x11_session(void) {
    const char *session = getenv("XDG_SESSION_TYPE");
    if (session && strcmp(session, "x11") == 0) return true;
    return getenv("DISPLAY") != NULL && getenv("WAYLAND_DISPLAY") == NULL;
}

tr_capture_t *tr_capture_create(const char *display_id, int target_fps,
                                tr_frame_cb on_frame, tr_cursor_cb on_cursor,
                                void *userdata) {
#ifdef TAILREMOTE_HAS_X11
    if (tr_capture_is_x11_session()) {
        return tr_capture_create_x11(display_id, target_fps, on_frame, on_cursor, userdata);
    }
#else
    (void)tr_capture_is_x11_session;
#endif
    return tr_capture_create_wayland(display_id, target_fps, on_frame, on_cursor, userdata);
}

int tr_capture_start(tr_capture_t *cap) {
    if (!cap) return -1;
#ifdef TAILREMOTE_HAS_X11
    return cap->backend == 2 ? tr_capture_start_x11(cap) : tr_capture_start_wayland(cap);
#else
    return tr_capture_start_wayland(cap);
#endif
}

void tr_capture_stop(tr_capture_t *cap) {
    if (!cap) return;
#ifdef TAILREMOTE_HAS_X11
    if (cap->backend == 2) tr_capture_stop_x11(cap);
    else tr_capture_stop_wayland(cap);
#else
    tr_capture_stop_wayland(cap);
#endif
}

void tr_capture_set_show_cursor(tr_capture_t *cap, bool show) {
    if (!cap) return;
    if (cap->backend == 2) {
        atomic_store(&cap->show_cursor, show);
        return;
    }
    tr_capture_set_show_cursor_wayland(cap, show);
}

void tr_capture_disable_dmabuf(tr_capture_t *cap) {
    if (!cap) return;
    if (cap->backend == 2) atomic_store(&cap->dmabuf_disabled, true);
    else tr_capture_disable_dmabuf_wayland(cap);
}

void tr_capture_request_settle(tr_capture_t *cap) {
    if (!cap) return;
    if (cap->backend == 2) atomic_store(&cap->settle_req, true);
    else tr_capture_request_settle_wayland(cap);
}

void tr_capture_destroy(tr_capture_t *cap) {
    if (!cap) return;
#ifdef TAILREMOTE_HAS_X11
    if (cap->backend == 2) tr_capture_destroy_x11(cap);
    else tr_capture_destroy_wayland(cap);
#else
    tr_capture_destroy_wayland(cap);
#endif
}