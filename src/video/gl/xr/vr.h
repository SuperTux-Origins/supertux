/* SPDX-FileCopyrightText: Ingo Ruhnke <grumbel@gmail.com> */

#ifndef SUPERTUX_VR_H
#define SUPERTUX_VR_H

/* An OpenXR headset for SuperTux. Each eye is drawn into a
 * framebuffer of its own and copied into the runtime's swapchain. The
 * window shows a mirror. A simulated headset draws the same way with a
 * fixed pose and no runtime, for captures and tests.
 *
 * OpenXR axes: x right, y up, z backward, metres. The seat starts in
 * OpenXR LOCAL. Explicit recentering places it at VIEW with yaw only. */

#ifdef __cplusplus
extern "C" {
#endif
typedef struct Vr Vr;

typedef struct {
    /* Eye to seat, row-major. Column i is eye axis i in the seat. */
    float rot[9];
    /* The eye in the seat, metres. */
    float pos[3];
    /* Tangents of the half angles: left and down are negative. */
    float tan_left, tan_right, tan_down, tan_up;
    int width, height;
} VrEye;

enum {
    VR_IDLE,   /* No session is running. Draw the window as usual. */
    VR_SKIP,   /* The runtime wants no picture this frame. */
    VR_RENDER, /* Draw both eyes, then call vr_end_frame. */
};

/* Load the libraries SteamVR needs before the GL context exists. */
void vr_preload(void);

/* Uses the current GL context, which must be desktop OpenGL through
 * GLX or EGL. simulate skips the runtime. Prints the reason and
 * returns NULL on failure. */
Vr *vr_open(const char *app_name, int simulate);
void vr_close(Vr *vr);
const char *vr_description(const Vr *vr);

/* Handles the runtime's events, waits for the next frame, and fills
 * eye[0] (left) and eye[1] (right) for VR_RENDER. */
int vr_begin_frame(Vr *vr, VrEye eye[2]);
void vr_bind_eye(Vr *vr, int eye);
void vr_end_frame(Vr *vr);
void vr_mirror(Vr *vr, int width, int height);


void vr_recenter(Vr *vr);
/* The runtime asked the program to quit. */
int vr_exit_requested(const Vr *vr);
/* True while xrWaitFrame paces the frames. */
int vr_paced(const Vr *vr);
#ifdef __cplusplus
}
#endif

#endif
