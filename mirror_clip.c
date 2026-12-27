/* AppRecipes.MirrorClip.asi 1.0.0: makes the mirrors of Open San Andreas (OSA) work with Proper Shaders, in GTA San Andreas 1.0 US.
 *
 * The picture in a mirror is drawn with a camera behind the wall. OSA changes the projection matrix of that camera, so that
 * everything between the camera and the mirror is clipped away. The formula in OSA is for the usual depth, 0 near the camera and
 * 1 far away. Proper Shaders has an option for reversed depth, 1 near the camera and 0 far away. With it, the formula clips away
 * the room and leaves only the back of the wall.
 *
 * We compute the matrix again for reversed depth, after OSA has changed it and before anything is drawn. OSA puts back the matrix
 * of the game afterwards.
 *
 * AppRecipes.MirrorClip.log, next to the .asi, contains whether this worked. */

#include <windows.h>
#include "plugin_log.h"
#include <math.h>
#include <stdint.h>
#include <string.h>

#define FIRST_CALL_IN_RENDER_SCENE 0x53DFCEu /* call CCarFXRenderer::PreRenderUpdate, before the first model is drawn */
#define IS_DRAWING_MIRROR (*(const uint8_t *)0xC7C728)
#define MIRROR_NORMAL ((const float *)0xC803D8)
#define MIRROR_DISTANCE (*(const float *)0xC7C61C) /* normal * point, for a point on the mirror */
#define PROJECTION_COPY ((float *)0x8E2458)        /* the game computes the matrices for its shaders from this copy */
#define CAMERA (*(uint8_t *const *)0xC1703C)
#define CAMERA_FAR 0x84

typedef struct { float m[4][4]; } Matrix; /* for row vectors, as in Direct3D 9 */
typedef int(__cdecl *GetTransform)(int kind, Matrix *out);
typedef int(__cdecl *SetTransform)(int kind, const Matrix *matrix);
#define GET_TRANSFORM ((GetTransform)0x7FA4F0)
#define SET_TRANSFORM ((SetTransform)0x7FA390)
enum { VIEW = 2, PROJECTION = 3 }; /* D3DTS_VIEW, D3DTS_PROJECTION */

typedef void(__cdecl *Function)(void);
typedef int(__cdecl *IsReversed)(void);

/* Whether depth 0 of this matrix is at the far plane of the camera, as in every reversed matrix without a mirror. */
static int ends_at_far_plane(const Matrix *p, float far_plane) {
    return p->m[0][2] == 0 && p->m[1][2] == 0 && fabsf(p->m[3][2] + far_plane * p->m[2][2]) < 0.01f * fabsf(p->m[3][2]);
}

/* Change the depth of the projection to 1 on the mirror and 0 at the far end of the view. Points on the camera side of the mirror
 * get a depth above 1, so they are clipped away. Return 0, without a change, for a matrix or a mirror that this cannot work with. */
static int clip_at_mirror(Matrix *p, const Matrix *view, const float normal[3], float distance, float far_plane) {
    if (p->m[0][3] != 0 || p->m[1][3] != 0 || p->m[2][3] != 1 || p->m[3][3] != 0 || !p->m[0][0] || !p->m[1][1]) return 0;
    float plane[4]; /* the mirror in the space of the camera */
    for (int j = 0; j < 3; j++) plane[j] = normal[0] * view->m[0][j] + normal[1] * view->m[1][j] + normal[2] * view->m[2][j];
    plane[3] = -distance - (plane[0] * view->m[3][0] + plane[1] * view->m[3][1] + plane[2] * view->m[3][2]);
    if (plane[3] > 0) for (int j = 0; j < 4; j++) plane[j] = -plane[j]; /* the camera is on the negative side */
    if (plane[3] > -0.01f) return 0;

    /* The corner of the far plane that is farthest in front of the mirror, divided by its distance. */
    float corner_x = (copysignf(1, plane[0] * p->m[0][0]) - p->m[2][0]) / p->m[0][0];
    float corner_y = (copysignf(1, plane[1] * p->m[1][1]) - p->m[2][1]) / p->m[1][1];
    float in_front = plane[0] * corner_x + plane[1] * corner_y + plane[2] + plane[3] / far_plane;
    if (in_front < 1e-4f) return 0;
    for (int i = 0; i < 4; i++) p->m[i][2] = p->m[i][3] - plane[i] / in_front;
    return 1;
}

/* Correct the matrix that OSA has set for the picture in a mirror. Return whether we changed it. */
static int correct_mirror(void) {
    Matrix projection, view;
    float far_plane = *(const float *)(CAMERA + CAMERA_FAR);
    GET_TRANSFORM(PROJECTION, &projection);
    /* OSA does not change the matrix for a mirror without its own [Mirror.] section. */
    if (ends_at_far_plane(&projection, far_plane)) return 0;
    GET_TRANSFORM(VIEW, &view);
    if (!clip_at_mirror(&projection, &view, MIRROR_NORMAL, MIRROR_DISTANCE, far_plane)) return 0;
    SET_TRANSFORM(PROJECTION, &projection);
    memcpy(PROJECTION_COPY, &projection, sizeof projection);
    return 1;
}

#ifndef MIRROR_TEST
static Function g_pre_render_update;
static char g_log[MAX_PATH];

static void log_line(const char *format, ...) {
    va_list args;
    va_start(args, format);
    plugin_log_v(g_log, format, args);
    va_end(args);
}

static int is_depth_reversed(void) {
    static IsReversed is_reversed;
    static int looked;
    if (!looked) {
        looked = 1;
        HMODULE shaders = GetModuleHandleA("ProperShaders.asi");
        if (shaders) is_reversed = (IsReversed)(void *)GetProcAddress(shaders, "PS_IsUsingReversedDepthBuffer");
        log_line(is_reversed ? "1.0.0: depth is %s." : "1.0.0: Proper Shaders is not there: off.",
                 is_reversed && is_reversed() ? "reversed, on" : "not reversed, nothing to do");
    }
    return is_reversed && is_reversed();
}

static void pre_render_update_hook(void) {
    static int logged;
    if (IS_DRAWING_MIRROR && is_depth_reversed() && correct_mirror() && !logged) {
        logged = 1;
        log_line("Corrected the first mirror: normal %.3f %.3f %.3f, distance %.2f.", MIRROR_NORMAL[0], MIRROR_NORMAL[1],
                 MIRROR_NORMAL[2], MIRROR_DISTANCE);
    }
    g_pre_render_update();
}

/* Replace the target of the call instruction at `at`. Return the old target, or NULL if there is no call there. */
static void *replace_call(uintptr_t at, void *target) {
    uint8_t *code = (uint8_t *)at;
    DWORD protection;
    if (code[0] != 0xE8 || !VirtualProtect(code, 5, PAGE_EXECUTE_READWRITE, &protection)) return NULL;
    int32_t *offset = (int32_t *)(code + 1);
    void *old_target = code + 5 + *offset;
    *offset = (int32_t)((uint8_t *)target - (code + 5));
    VirtualProtect(code, 5, protection, &protection);
    FlushInstructionCache(GetCurrentProcess(), code, 5);
    return old_target;
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(self);
        DWORD n = GetModuleFileNameA(self, g_log, MAX_PATH);
        char *dot = strrchr(g_log, '.');
        if (!n || n >= MAX_PATH || !dot) return TRUE;
        strcpy(dot, ".log");
        g_pre_render_update = (Function)replace_call(FIRST_CALL_IN_RENDER_SCENE, (void *)pre_render_update_hook);
        if (!g_pre_render_update) log_line("RenderScene is not as we expect it: off.");
    }
    return TRUE;
}
#endif
