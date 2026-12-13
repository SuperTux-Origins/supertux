/* SPDX-FileCopyrightText: Ingo Ruhnke <grumbel@gmail.com> */
/* Adapted from the Stunt Island port, using the game’s GLAD dispatch. */

#include "vr.h"

#include <SDL.h>

#include <glad/gl.h>

#include <dlfcn.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The platform types of the graphics bindings, without the platforms'
 * headers. The handles come from the current context. */
struct _XDisplay;
typedef struct _XDisplay Display;
typedef struct __GLXFBConfigRec *GLXFBConfig;
typedef unsigned long GLXDrawable;
typedef struct __GLXcontextRec *GLXContext;
typedef void *EGLDisplay;
typedef void *EGLConfig;
typedef void *EGLContext;
typedef unsigned int EGLenum;
#define XR_USE_PLATFORM_XLIB
#define XR_USE_PLATFORM_EGL
#define XR_USE_GRAPHICS_API_OPENGL
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>

/* A simulated headset: square eyes, 100 degrees across, 64 mm apart. */
#define SIM_SIZE 800
#define SIM_HALF_ANGLE 0.8726646f
#define SIM_IPD 0.064f

typedef struct {
    int w, h;
    GLuint texture, fbo, depth;
    XrSwapchain chain;
    XrSwapchainImageOpenGLKHR *images;
    uint32_t image_count;
    GLuint chain_fbo;
} Eye;

struct Vr {
    int sim;
    Eye eye[2];
    char description[640];
    int recenter_pending;
    XrSpace local, head;
    XrInstance instance;
    XrSystemId system;
    XrSession session;
    XrSpace space;
    XrEnvironmentBlendMode blend;
    int running, exit_requested, frame_begun;
    XrTime display_time;
    XrView views[2];
};

/* SteamVR's runtime is not built for this program's library paths. It
 * needs libuuid and libEGL to load at all, and looks for the Vulkan
 * loader by name. A library that is already loaded is found by its
 * name, so load them from this program's own search path first (the
 * Nix package has them in its RUNPATH). Harmless where they are
 * missing or not needed. */
void vr_preload(void)
{
    static const char *const libs[] = {
        "libuuid.so.1", "libGL.so.1", "libEGL.so.1", "libvulkan.so.1",
    };
    for (size_t i = 0; i < sizeof libs / sizeof libs[0]; i++)
        dlopen(libs[i], RTLD_NOW | RTLD_GLOBAL);
}

/* A function of the library that made the current context. SDL loads
 * it privately, so it is not among the program's own symbols. */
static void *gl_library_symbol(const char *name)
{
    void *p = dlsym(RTLD_DEFAULT, name);
    if (p)
        return p;
    static const char *const libs[] = {"libGLX.so.0", "libGL.so.1", "libEGL.so.1"};
    for (size_t i = 0; i < sizeof libs / sizeof libs[0]; i++) {
        void *handle = dlopen(libs[i], RTLD_LAZY | RTLD_NOLOAD);
        if (!handle)
            continue;
        p = dlsym(handle, name);
        if (p)
            return p;
    }
    return NULL;
}

static int current_glx(XrGraphicsBindingOpenGLXlibKHR *b)
{
    GLXContext (*get_context)(void) = (GLXContext (*)(void))gl_library_symbol("glXGetCurrentContext");
    Display *(*get_display)(void) = (Display *(*)(void))gl_library_symbol("glXGetCurrentDisplay");
    GLXDrawable (*get_drawable)(void) = (GLXDrawable (*)(void))gl_library_symbol("glXGetCurrentDrawable");
    if (!get_context || !get_display || !get_drawable)
        return 0;
    memset(b, 0, sizeof *b);
    b->type = XR_TYPE_GRAPHICS_BINDING_OPENGL_XLIB_KHR;
    b->glxContext = get_context();
    if (!b->glxContext)
        return 0;
    b->xDisplay = get_display();
    b->glxDrawable = get_drawable();
    /* The context's framebuffer configuration and its visual. */
    int (*query)(Display *, GLXContext, int, int *) =
        (int (*)(Display *, GLXContext, int, int *))gl_library_symbol("glXQueryContext");
    GLXFBConfig *(*choose)(Display *, int, const int *, int *) =
        (GLXFBConfig *(*)(Display *, int, const int *, int *))gl_library_symbol("glXChooseFBConfig");
    void *(*visual)(Display *, GLXFBConfig) =
        (void *(*)(Display *, GLXFBConfig))gl_library_symbol("glXGetVisualFromFBConfig");
    int id = 0, screen = 0, n = 0;
    if (query && choose && query(b->xDisplay, b->glxContext, 0x8013 /* GLX_FBCONFIG_ID */, &id) == 0 &&
        query(b->xDisplay, b->glxContext, 0x800C /* GLX_SCREEN */, &screen) == 0) {
        const int attrs[] = {0x8013, id, 0};
        GLXFBConfig *list = choose(b->xDisplay, screen, attrs, &n);
        if (list && n > 0) {
            b->glxFBConfig = list[0];
            void *info = visual ? visual(b->xDisplay, b->glxFBConfig) : NULL;
            /* XVisualInfo starts with Visual *, then VisualID. */
            if (info)
                b->visualid = (uint32_t)((unsigned long *)info)[1];
        }
    }
    return 1;
}

static int current_egl(XrGraphicsBindingEGLMNDX *b)
{
    EGLContext (*get_context)(void) = (EGLContext (*)(void))gl_library_symbol("eglGetCurrentContext");
    EGLDisplay (*get_display)(void) = (EGLDisplay (*)(void))gl_library_symbol("eglGetCurrentDisplay");
    PFN_xrEglGetProcAddressMNDX get_proc =
        (PFN_xrEglGetProcAddressMNDX)gl_library_symbol("eglGetProcAddress");
    if (!get_context || !get_display || !get_proc)
        return 0;
    memset(b, 0, sizeof *b);
    b->type = XR_TYPE_GRAPHICS_BINDING_EGL_MNDX;
    b->context = get_context();
    if (!b->context)
        return 0;
    b->display = get_display();
    b->getProcAddress = get_proc;
    unsigned (*query)(EGLDisplay, EGLContext, int, int *) =
        (unsigned (*)(EGLDisplay, EGLContext, int, int *))gl_library_symbol("eglQueryContext");
    unsigned (*choose)(EGLDisplay, const int *, EGLConfig *, int, int *) =
        (unsigned (*)(EGLDisplay, const int *, EGLConfig *, int, int *))gl_library_symbol("eglChooseConfig");
    int id = 0, n = 0;
    if (query && choose && query(b->display, b->context, 0x3028 /* EGL_CONFIG_ID */, &id)) {
        const int attrs[] = {0x3028, id, 0x3038 /* EGL_NONE */};
        choose(b->display, attrs, &b->config, 1, &n);
    }
    return 1;
}

/* vrclient takes a pending GL error for one of its own. */
static void drain_gl_errors(void)
{
    for (int i = 0; i < 64 && glGetError() != GL_NO_ERROR; i++)
        ;
}

static void xr_fail(const Vr *vr, const char *what, XrResult r)
{
    char name[XR_MAX_RESULT_STRING_SIZE] = "";
    if (vr->instance == XR_NULL_HANDLE || XR_FAILED(xrResultToString(vr->instance, r, name)))
        snprintf(name, sizeof name, "%d", (int)r);
    fprintf(stderr, "SuperTux: VR: %s: %s\n", what, name);
}

static int make_eye(Vr *vr, Eye *e, int w, int h)
{
    e->w = w;
    e->h = h;
    glGenTextures(1, &e->texture);
    glBindTexture(GL_TEXTURE_2D, e->texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
    glGenRenderbuffers(1, &e->depth);
    glBindRenderbuffer(GL_RENDERBUFFER, e->depth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    glGenFramebuffers(1, &e->fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, e->fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, e->texture, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, e->depth);
    int ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    drain_gl_errors();
    if (!ok)
        fprintf(stderr, "SuperTux: VR: cannot create a %dx%d framebuffer for an eye\n", w, h);
    (void)vr;
    return ok;
}

static int has_extension(const XrExtensionProperties *exts, uint32_t n, const char *name)
{
    for (uint32_t i = 0; i < n; i++)
        if (strcmp(exts[i].extensionName, name) == 0)
            return 1;
    return 0;
}

static int open_runtime(Vr *vr, const char *app_name)
{
    XrGraphicsBindingOpenGLXlibKHR glx;
    XrGraphicsBindingEGLMNDX egl;
    int use_glx = current_glx(&glx);
    int use_egl = !use_glx && current_egl(&egl);
    if (!use_glx && !use_egl) {
        fprintf(stderr, "SuperTux: VR: the window's OpenGL context is neither GLX nor EGL\n");
        return 0;
    }

    uint32_t n = 0;
    XrResult r = xrEnumerateInstanceExtensionProperties(NULL, 0, &n, NULL);
    if (XR_FAILED(r)) {
        fprintf(stderr, "SuperTux: VR: no OpenXR runtime is active (start SteamVR, Monado, "
                        "or WiVRn, or set XR_RUNTIME_JSON)\n");
        return 0;
    }
    XrExtensionProperties *exts = calloc(n ? n : 1, sizeof *exts);
    if (!exts)
        return 0;
    for (uint32_t i = 0; i < n; i++)
        exts[i].type = XR_TYPE_EXTENSION_PROPERTIES;
    xrEnumerateInstanceExtensionProperties(NULL, n, &n, exts);
    const char *enable[2];
    uint32_t enable_n = 0;
    int ok = 1;
    if (!has_extension(exts, n, XR_KHR_OPENGL_ENABLE_EXTENSION_NAME)) {
        fprintf(stderr, "SuperTux: VR: the OpenXR runtime does not support OpenGL "
                        "(XR_KHR_opengl_enable)\n");
        ok = 0;
    }
    enable[enable_n++] = XR_KHR_OPENGL_ENABLE_EXTENSION_NAME;
    if (ok && use_egl) {
        if (!has_extension(exts, n, XR_MNDX_EGL_ENABLE_EXTENSION_NAME)) {
            fprintf(stderr, "SuperTux: VR: the window uses EGL, which this OpenXR runtime "
                            "does not support (XR_MNDX_egl_enable). Try SDL_VIDEODRIVER=x11.\n");
            ok = 0;
        }
        enable[enable_n++] = XR_MNDX_EGL_ENABLE_EXTENSION_NAME;
    }
    free(exts);
    if (!ok)
        return 0;

    XrInstanceCreateInfo ici = {.type = XR_TYPE_INSTANCE_CREATE_INFO};
    snprintf(ici.applicationInfo.applicationName, XR_MAX_APPLICATION_NAME_SIZE, "%s", app_name);
    ici.applicationInfo.applicationVersion = 1;
    snprintf(ici.applicationInfo.engineName, XR_MAX_ENGINE_NAME_SIZE, "SuperTux");
    ici.applicationInfo.apiVersion = XR_API_VERSION_1_0;
    ici.enabledExtensionCount = enable_n;
    ici.enabledExtensionNames = enable;
    r = xrCreateInstance(&ici, &vr->instance);
    if (XR_FAILED(r)) {
        xr_fail(vr, "xrCreateInstance", r);
        if (r == XR_ERROR_RUNTIME_FAILURE)
            fprintf(stderr, "SuperTux: VR: the runtime failed to start. Is it running? "
                            "SteamVR writes the reason to Steam's logs/xrclient_*.txt.\n");
        return 0;
    }
    XrInstanceProperties ip = {.type = XR_TYPE_INSTANCE_PROPERTIES};
    xrGetInstanceProperties(vr->instance, &ip);

    XrSystemGetInfo sgi = {.type = XR_TYPE_SYSTEM_GET_INFO};
    sgi.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
    r = xrGetSystem(vr->instance, &sgi, &vr->system);
    if (XR_FAILED(r)) {
        if (r == XR_ERROR_FORM_FACTOR_UNAVAILABLE)
            fprintf(stderr, "SuperTux: VR: no headset is connected (%s)\n", ip.runtimeName);
        else
            xr_fail(vr, "xrGetSystem", r);
        return 0;
    }
    XrSystemProperties sp = {.type = XR_TYPE_SYSTEM_PROPERTIES};
    xrGetSystemProperties(vr->instance, vr->system, &sp);

    /* Must be asked before a session is created. */
    PFN_xrGetOpenGLGraphicsRequirementsKHR requirements = NULL;
    xrGetInstanceProcAddr(vr->instance, "xrGetOpenGLGraphicsRequirementsKHR",
                          (PFN_xrVoidFunction *)&requirements);
    XrGraphicsRequirementsOpenGLKHR req = {.type = XR_TYPE_GRAPHICS_REQUIREMENTS_OPENGL_KHR};
    if (requirements)
        requirements(vr->instance, vr->system, &req);

    XrViewConfigurationView vcv[2] = {
        {.type = XR_TYPE_VIEW_CONFIGURATION_VIEW},
        {.type = XR_TYPE_VIEW_CONFIGURATION_VIEW},
    };
    r = xrEnumerateViewConfigurationViews(vr->instance, vr->system,
                                          XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 2, &n, vcv);
    if (XR_FAILED(r) || n != 2) {
        xr_fail(vr, "the headset has no stereo view configuration", r);
        return 0;
    }
    XrEnvironmentBlendMode modes[4];
    vr->blend = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
    if (XR_SUCCEEDED(xrEnumerateEnvironmentBlendModes(vr->instance, vr->system,
                                                      XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,
                                                      4, &n, modes)) && n > 0)
        vr->blend = modes[0];

    drain_gl_errors();
    XrSessionCreateInfo sci = {.type = XR_TYPE_SESSION_CREATE_INFO};
    sci.next = use_glx ? (const void *)&glx : (const void *)&egl;
    sci.systemId = vr->system;
    r = xrCreateSession(vr->instance, &sci, &vr->session);
    if (XR_FAILED(r)) {
        xr_fail(vr, "xrCreateSession", r);
        if (XR_VERSION_MAJOR(req.minApiVersionSupported) > 0) {
            const char *version = (const char *)glGetString(GL_VERSION);
            fprintf(stderr, "SuperTux: VR: the runtime asks for OpenGL %d.%d, the window has %s\n",
                    (int)XR_VERSION_MAJOR(req.minApiVersionSupported),
                    (int)XR_VERSION_MINOR(req.minApiVersionSupported), version ? version : "?");
        }
        return 0;
    }

    XrReferenceSpaceCreateInfo rsci = {.type = XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
    rsci.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL;
    rsci.poseInReferenceSpace.orientation.w = 1;
    r = xrCreateReferenceSpace(vr->session, &rsci, &vr->space);
    if (XR_FAILED(r)) {
        xr_fail(vr, "xrCreateReferenceSpace", r);
        return 0;
    }

    vr->local = vr->space;
    rsci.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_VIEW;
    r = xrCreateReferenceSpace(vr->session, &rsci, &vr->head);
    if (XR_FAILED(r)) {
        xr_fail(vr, "xrCreateReferenceSpace(VIEW)", r);
        return 0;
    }

    /* The palette's colors are sRGB values and are written as they
     * are, with GL_FRAMEBUFFER_SRGB off. */
    r = xrEnumerateSwapchainFormats(vr->session, 0, &n, NULL);
    int64_t *formats = calloc(n ? n : 1, sizeof *formats);
    if (!formats)
        return 0;
    if (XR_SUCCEEDED(r))
        r = xrEnumerateSwapchainFormats(vr->session, n, &n, formats);
    if (XR_FAILED(r) || n == 0) {
        free(formats);
        xr_fail(vr, "xrEnumerateSwapchainFormats", r);
        return 0;
    }
    int64_t format = formats[0];
    int have_rgba = 0, have_srgb = 0;
    for (uint32_t i = 0; i < n; i++) {
        have_rgba |= formats[i] == GL_RGBA8;
        have_srgb |= formats[i] == GL_SRGB8_ALPHA8;
    }
    free(formats);
    if (have_srgb)
        format = GL_SRGB8_ALPHA8;
    else if (have_rgba)
        format = GL_RGBA8;
    if (format != GL_SRGB8_ALPHA8)
        fprintf(stderr, "SuperTux: VR: the runtime offers no sRGB format (using 0x%llx). "
                        "Colors may be off.\n", (unsigned long long)format);

    for (int i = 0; i < 2; i++) {
        Eye *e = &vr->eye[i];
        XrSwapchainCreateInfo ci = {.type = XR_TYPE_SWAPCHAIN_CREATE_INFO};
        ci.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_SAMPLED_BIT;
        ci.format = format;
        ci.sampleCount = 1;
        ci.width = vcv[i].recommendedImageRectWidth;
        ci.height = vcv[i].recommendedImageRectHeight;
        ci.faceCount = 1;
        ci.arraySize = 1;
        ci.mipCount = 1;
        r = xrCreateSwapchain(vr->session, &ci, &e->chain);
        if (XR_SUCCEEDED(r))
            r = xrEnumerateSwapchainImages(e->chain, 0, &n, NULL);
        if (XR_SUCCEEDED(r)) {
            e->images = calloc(n ? n : 1, sizeof *e->images);
            if (!e->images)
                return 0;
            for (uint32_t k = 0; k < n; k++)
                e->images[k].type = XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_KHR;
            e->image_count = n;
            r = xrEnumerateSwapchainImages(e->chain, n, &n,
                                           (XrSwapchainImageBaseHeader *)e->images);
        }
        if (XR_FAILED(r)) {
            xr_fail(vr, "xrCreateSwapchain", r);
            return 0;
        }
        glGenFramebuffers(1, &e->chain_fbo);
        if (!make_eye(vr, e, (int)ci.width, (int)ci.height))
            return 0;
    }
    snprintf(vr->description, sizeof vr->description, "OpenXR, %s, %s, %dx%d per eye, %s",
             ip.runtimeName, sp.systemName, vr->eye[0].w, vr->eye[0].h, use_glx ? "GLX" : "EGL");
    return 1;
}

Vr *vr_open(const char *app_name, int simulate)
{
    const char *version = (const char *)glGetString(GL_VERSION);
    if (version && strncmp(version, "OpenGL ES", 9) == 0) {
        fprintf(stderr, "SuperTux: VR needs desktop OpenGL, the window has %s\n", version);
        return NULL;
    }
    Vr *vr = calloc(1, sizeof *vr);
    if (!vr)
        return NULL;
    vr->sim = simulate;
    if (simulate) {
        for (int i = 0; i < 2; i++) {
            if (!make_eye(vr, &vr->eye[i], SIM_SIZE, SIM_SIZE)) {
                vr_close(vr);
                return NULL;
            }
        }
        snprintf(vr->description, sizeof vr->description,
                 "simulated headset, %dx%d per eye", SIM_SIZE, SIM_SIZE);
        return vr;
    }
    if (!open_runtime(vr, app_name)) {
        vr_close(vr);
        return NULL;
    }
    return vr;
}

void vr_close(Vr *vr)
{
    if (!vr)
        return;
    for (int i = 0; i < 2; i++) {
        Eye *e = &vr->eye[i];
        if (e->chain != XR_NULL_HANDLE)
            xrDestroySwapchain(e->chain);
        free(e->images);
        if (e->fbo)
            glDeleteFramebuffers(1, &e->fbo);
        if (e->chain_fbo)
            glDeleteFramebuffers(1, &e->chain_fbo);
        if (e->depth)
            glDeleteRenderbuffers(1, &e->depth);
        if (e->texture)
            glDeleteTextures(1, &e->texture);
    }
    if (vr->head)
        xrDestroySpace(vr->head);
    if (vr->local && vr->local != vr->space)
        xrDestroySpace(vr->local);
    if (vr->space != XR_NULL_HANDLE)
        xrDestroySpace(vr->space);
    if (vr->session != XR_NULL_HANDLE)
        xrDestroySession(vr->session);
    if (vr->instance != XR_NULL_HANDLE)
        xrDestroyInstance(vr->instance);
    free(vr);
}

const char *vr_description(const Vr *vr)
{
    return vr->description;
}

static void poll_events(Vr *vr)
{
    XrEventDataBuffer ev = {.type = XR_TYPE_EVENT_DATA_BUFFER};
    while (xrPollEvent(vr->instance, &ev) == XR_SUCCESS) {
        if (ev.type == XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED) {
            const XrEventDataSessionStateChanged *sc = (const XrEventDataSessionStateChanged *)&ev;
            if (sc->state == XR_SESSION_STATE_READY) {
                XrSessionBeginInfo bi = {.type = XR_TYPE_SESSION_BEGIN_INFO};
                bi.primaryViewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
                drain_gl_errors();
                vr->running = XR_SUCCEEDED(xrBeginSession(vr->session, &bi));
            } else if (sc->state == XR_SESSION_STATE_STOPPING) {
                vr->running = 0;
                xrEndSession(vr->session);
            } else if (sc->state == XR_SESSION_STATE_EXITING ||
                       sc->state == XR_SESSION_STATE_LOSS_PENDING) {
                vr->running = 0;
                vr->exit_requested = 1;
            }
        } else if (ev.type == XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING) {
            vr->running = 0;
            vr->exit_requested = 1;
        }
        ev = (XrEventDataBuffer){.type = XR_TYPE_EVENT_DATA_BUFFER};
    }
}

/* Unit quaternion (x, y, z, w) as a row-major rotation. */
static void quat_matrix(const XrQuaternionf *q, float m[9])
{
    float x = q->x, y = q->y, z = q->z, w = q->w;
    float n = sqrtf(x * x + y * y + z * z + w * w);
    if (n < 1e-9f) {
        x = y = z = 0.f;
        w = n = 1.f;
    }
    x /= n; y /= n; z /= n; w /= n;
    m[0] = 1 - 2 * (y * y + z * z); m[1] = 2 * (x * y - z * w);     m[2] = 2 * (x * z + y * w);
    m[3] = 2 * (x * y + z * w);     m[4] = 1 - 2 * (x * x + z * z); m[5] = 2 * (y * z - x * w);
    m[6] = 2 * (x * z - y * w);     m[7] = 2 * (y * z + x * w);     m[8] = 1 - 2 * (x * x + y * y);
}

/* Always measure VIEW against the original LOCAL so repeated
 * resets do not accumulate offsets or depend on the eye geometry. */
static void recenter(Vr *vr)
{
    XrSpaceLocation head = {.type = XR_TYPE_SPACE_LOCATION};
    XrSpaceLocationFlags valid = XR_SPACE_LOCATION_POSITION_VALID_BIT |
                                 XR_SPACE_LOCATION_ORIENTATION_VALID_BIT;
    if (XR_FAILED(xrLocateSpace(vr->head, vr->local, vr->display_time, &head)) ||
        (head.locationFlags & valid) != valid)
        return;

    float m[9];
    quat_matrix(&head.pose.orientation, m);
    float yaw = atan2f(m[2], m[8]);
    XrReferenceSpaceCreateInfo info = {
        .type = XR_TYPE_REFERENCE_SPACE_CREATE_INFO,
        .referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL,
        .poseInReferenceSpace = {
            .position = head.pose.position,
            .orientation = {.y = sinf(yaw / 2), .w = cosf(yaw / 2)},
        },
    };
    XrSpace space;
    XrResult result = xrCreateReferenceSpace(vr->session, &info, &space);
    vr->recenter_pending = 0;
    if (XR_FAILED(result)) {
        xr_fail(vr, "recenter", result);
        return;
    }
    if (vr->space != vr->local)
        xrDestroySpace(vr->space);
    vr->space = space;
}

static void sim_eyes(VrEye eye[2])
{
    for (int i = 0; i < 2; i++) {
        VrEye *e = &eye[i];
        memset(e, 0, sizeof *e);
        e->rot[0] = e->rot[4] = e->rot[8] = 1.f;
        e->pos[0] = (i == 0 ? -0.5f : 0.5f) * SIM_IPD;
        float t = tanf(SIM_HALF_ANGLE);
        e->tan_left = -t;
        e->tan_right = t;
        e->tan_down = -t;
        e->tan_up = t;
        e->width = SIM_SIZE;
        e->height = SIM_SIZE;
    }
}

static void end_frame(Vr *vr, int with_layer);

int vr_begin_frame(Vr *vr, VrEye eye[2])
{
    if (vr->sim) {
        sim_eyes(eye);
        return VR_RENDER;
    }
    poll_events(vr);
    if (!vr->running || vr->exit_requested)
        return VR_IDLE;
    drain_gl_errors();
    XrFrameWaitInfo wi = {.type = XR_TYPE_FRAME_WAIT_INFO};
    XrFrameState fs = {.type = XR_TYPE_FRAME_STATE};
    if (XR_FAILED(xrWaitFrame(vr->session, &wi, &fs)))
        return VR_IDLE;
    XrFrameBeginInfo bi = {.type = XR_TYPE_FRAME_BEGIN_INFO};
    if (XR_FAILED(xrBeginFrame(vr->session, &bi)))
        return VR_IDLE;
    vr->frame_begun = 1;
    vr->display_time = fs.predictedDisplayTime;
    if (vr->recenter_pending && fs.shouldRender)
        recenter(vr);
    XrViewLocateInfo li = {.type = XR_TYPE_VIEW_LOCATE_INFO};
    li.viewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
    li.displayTime = vr->display_time;
    li.space = vr->space;
    XrViewState vs = {.type = XR_TYPE_VIEW_STATE};
    uint32_t n = 0;
    vr->views[0] = (XrView){.type = XR_TYPE_VIEW};
    vr->views[1] = (XrView){.type = XR_TYPE_VIEW};
    if (!fs.shouldRender ||
        XR_FAILED(xrLocateViews(vr->session, &li, &vs, 2, &n, vr->views)) || n != 2 ||
        !(vs.viewStateFlags & XR_VIEW_STATE_ORIENTATION_VALID_BIT) ||
        !(vs.viewStateFlags & XR_VIEW_STATE_POSITION_VALID_BIT)) {
        end_frame(vr, 0);
        return VR_SKIP;
    }
    for (int i = 0; i < 2; i++) {
        VrEye *e = &eye[i];
        const XrPosef *pose = &vr->views[i].pose;
        quat_matrix(&pose->orientation, e->rot);
        e->pos[0] = pose->position.x;
        e->pos[1] = pose->position.y;
        e->pos[2] = pose->position.z;
        e->tan_left = tanf(vr->views[i].fov.angleLeft);
        e->tan_right = tanf(vr->views[i].fov.angleRight);
        e->tan_down = tanf(vr->views[i].fov.angleDown);
        e->tan_up = tanf(vr->views[i].fov.angleUp);
        e->width = vr->eye[i].w;
        e->height = vr->eye[i].h;
    }
    return VR_RENDER;
}

void vr_bind_eye(Vr *vr, int eye)
{
    const Eye *e = &vr->eye[eye & 1];
    glBindFramebuffer(GL_FRAMEBUFFER, e->fbo);
    if (!vr->sim)
        glDisable(GL_FRAMEBUFFER_SRGB);
    glViewport(0, 0, e->w, e->h);
}

static int submit_eye(Vr *vr, Eye *e)
{
    XrSwapchainImageAcquireInfo ai = {.type = XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
    uint32_t index = 0;
    drain_gl_errors();
    XrResult result = xrAcquireSwapchainImage(e->chain, &ai, &index);
    if (XR_FAILED(result)) {
        xr_fail(vr, "xrAcquireSwapchainImage", result);
        return 0;
    }
    XrSwapchainImageWaitInfo wi = {.type = XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
    wi.timeout = XR_INFINITE_DURATION;
    result = xrWaitSwapchainImage(e->chain, &wi);
    if (XR_FAILED(result)) {
        xr_fail(vr, "xrWaitSwapchainImage", result);
        return 0;
    }
    if (index < e->image_count) {
        glBindFramebuffer(GL_READ_FRAMEBUFFER, e->fbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, e->chain_fbo);
        glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                               e->images[index].image, 0);
        glDisable(GL_FRAMEBUFFER_SRGB);
        glBlitFramebuffer(0, 0, e->w, e->h, 0, 0, e->w, e->h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
        glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, 0, 0);
    }
    drain_gl_errors();
    XrSwapchainImageReleaseInfo ri = {.type = XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
    result = xrReleaseSwapchainImage(e->chain, &ri);
    if (XR_FAILED(result))
        xr_fail(vr, "xrReleaseSwapchainImage", result);
    return XR_SUCCEEDED(result) && index < e->image_count;
}

/* A frame the runtime skipped still ends, with no layer. */
static void end_frame(Vr *vr, int with_layer)
{
    if (!vr->frame_begun)
        return;
    vr->frame_begun = 0;
    XrCompositionLayerProjectionView pv[2];
    for (int i = 0; i < 2; i++) {
        pv[i] = (XrCompositionLayerProjectionView){.type = XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW};
        pv[i].pose = vr->views[i].pose;
        pv[i].fov = vr->views[i].fov;
        pv[i].subImage.swapchain = vr->eye[i].chain;
        pv[i].subImage.imageRect.extent.width = vr->eye[i].w;
        pv[i].subImage.imageRect.extent.height = vr->eye[i].h;
    }
    XrCompositionLayerProjection layer = {.type = XR_TYPE_COMPOSITION_LAYER_PROJECTION};
    layer.space = vr->space;
    layer.viewCount = 2;
    layer.views = pv;
    const XrCompositionLayerBaseHeader *layers[] = {(const XrCompositionLayerBaseHeader *)&layer};
    XrFrameEndInfo fe = {.type = XR_TYPE_FRAME_END_INFO};
    fe.displayTime = vr->display_time;
    fe.environmentBlendMode = vr->blend;
    fe.layerCount = with_layer ? 1 : 0;
    fe.layers = with_layer ? layers : NULL;
    drain_gl_errors();
    XrResult result = xrEndFrame(vr->session, &fe);
    if (XR_FAILED(result))
        xr_fail(vr, "xrEndFrame", result);
}

void vr_end_frame(Vr *vr)
{
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (vr->sim || !vr->frame_begun)
        return;
    glDisable(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    int ready = submit_eye(vr, &vr->eye[0]) && submit_eye(vr, &vr->eye[1]);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    end_frame(vr, ready);
}

void vr_mirror(Vr *vr, int width, int height)
{
    glDisable(GL_SCISSOR_TEST);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    for (int i = 0; i < 2; ++i) {
        const Eye *eye = &vr->eye[i];
        double scale = fmin((width / 2) / (double)eye->w, height / (double)eye->h);
        int w = (int)lround(eye->w * scale);
        int h = (int)lround(eye->h * scale);
        int x = width / 2 + (i - 1) * w;
        int y = (height - h) / 2;
        glBindFramebuffer(GL_READ_FRAMEBUFFER, eye->fbo);
        glBlitFramebuffer(0, 0, eye->w, eye->h, x, y, x + w, y + h, GL_COLOR_BUFFER_BIT, GL_LINEAR);
    }
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
}

void vr_recenter(Vr *vr)
{
    vr->recenter_pending = 1;
}

int vr_exit_requested(const Vr *vr)
{
    return vr->exit_requested;
}

int vr_paced(const Vr *vr)
{
    return !vr->sim && vr->running && !vr->exit_requested;
}
