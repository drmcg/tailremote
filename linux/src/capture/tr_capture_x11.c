#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "tr_capture_internal.h"

#ifdef TAILREMOTE_HAS_X11
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <time.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef TAILREMOTE_HAS_XRANDR
#include <X11/extensions/Xrandr.h>
#endif

#define TR_DRM_FORMAT_XRGB8888 ((uint32_t)('X' | ('R' << 8) | ('2' << 16) | ('4' << 24)))

typedef struct {
    Display *dpy;
    Window root;
    pthread_t thread;
    bool started;
    atomic_bool stop;
} tr_x11_capture_ctx_t;

static int64_t x11_monotonic_us(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return 0;
    return (int64_t)ts.tv_sec * 1000000LL + (int64_t)ts.tv_nsec / 1000LL;
}

static void emit_x11_frame(tr_capture_t *cap, tr_x11_capture_ctx_t *ctx) {
    XImage *image = XGetImage(ctx->dpy, ctx->root, 0, 0,
                              (unsigned)DisplayWidth(ctx->dpy, DefaultScreen(ctx->dpy)),
                              (unsigned)DisplayHeight(ctx->dpy, DefaultScreen(ctx->dpy)),
                              AllPlanes, ZPixmap);
    if (!image) return;

    tr_frame_t frame;
    memset(&frame, 0, sizeof(frame));
    frame.width = (uint32_t)image->width;
    frame.height = (uint32_t)image->height;
    frame.stride = (uint32_t)image->bytes_per_line;
    frame.drm_format = TR_DRM_FORMAT_XRGB8888;
    frame.dmabuf_fd = -1;
    frame.shm_data = (const uint8_t *)image->data;
    frame.shm_size = (size_t)image->bytes_per_line * (size_t)image->height;
    frame.pts_us = x11_monotonic_us();
    frame.is_dmabuf = false;
    if (cap->on_frame) cap->on_frame(&frame, cap->userdata);
    XDestroyImage(image);
}

static void *x11_capture_thread(void *arg) {
    tr_capture_t *cap = arg;
    tr_x11_capture_ctx_t *ctx = cap->x11_ctx;
    int fps = cap->target_fps > 0 ? cap->target_fps : 30;
    useconds_t delay = (useconds_t)(1000000 / fps);
    while (!atomic_load(&ctx->stop)) {
        emit_x11_frame(cap, ctx);
        usleep(delay);
    }
    atomic_store(&cap->active, false);
    return NULL;
}

tr_capture_t *tr_capture_create_x11(const char *display_id, int target_fps,
                                    tr_frame_cb on_frame, tr_cursor_cb on_cursor,
                                    void *userdata) {
    if (!on_frame) return NULL;
    tr_capture_t *cap = calloc(1, sizeof(*cap));
    if (!cap) return NULL;
    tr_x11_capture_ctx_t *ctx = calloc(1, sizeof(*ctx));
    if (!ctx) { free(cap); return NULL; }
    atomic_init(&ctx->stop, false);

    ctx->dpy = XOpenDisplay(NULL);
    if (!ctx->dpy) { free(ctx); free(cap); return NULL; }
    ctx->root = DefaultRootWindow(ctx->dpy);

    cap->backend = 2;
    cap->x11_ctx = ctx;
    cap->target_fps = target_fps > 0 ? target_fps : 30;
    cap->on_frame = on_frame;
    cap->on_cursor = on_cursor;
    cap->userdata = userdata;
    if (display_id && display_id[0]) snprintf(cap->display_id, sizeof(cap->display_id), "%s", display_id);
    atomic_init(&cap->active, false);
    atomic_init(&cap->stop_req, false);
    atomic_init(&cap->settle_req, false);
    atomic_init(&cap->show_cursor, false);
    atomic_init(&cap->dmabuf_disabled, true);
    return cap;
}

int tr_capture_start_x11(tr_capture_t *cap) {
    if (!cap || cap->started) return -1;
    tr_x11_capture_ctx_t *ctx = cap->x11_ctx;
    atomic_store(&ctx->stop, false);
    atomic_store(&cap->active, true);
    if (pthread_create(&ctx->thread, NULL, x11_capture_thread, cap) != 0) {
        atomic_store(&cap->active, false);
        return -1;
    }
    cap->started = true;
    return 0;
}

void tr_capture_stop_x11(tr_capture_t *cap) {
    if (!cap || !cap->started) return;
    tr_x11_capture_ctx_t *ctx = cap->x11_ctx;
    atomic_store(&ctx->stop, true);
    pthread_join(ctx->thread, NULL);
    cap->started = false;
}

void tr_capture_destroy_x11(tr_capture_t *cap) {
    if (!cap) return;
    tr_capture_stop_x11(cap);
    tr_x11_capture_ctx_t *ctx = cap->x11_ctx;
    if (ctx) {
        if (ctx->dpy) XCloseDisplay(ctx->dpy);
        free(ctx);
    }
    free(cap);
}
#endif