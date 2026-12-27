/* Tests mirror_clip.c with the real clip function of OSAScripts.asi, loaded without starting it: test_mirror_clip <path of the asi>.
 * The program is linked to the address of the game and contains an empty block where the game would be, so that we can put the few
 * variables and functions of the game at their own addresses. */
#include <stdio.h>
#define MIRROR_TEST
#include "mirror_clip.c"

#define OSA_CLIP 0x249C0u /* computes and sets the matrix, returns whether it did */
static const uint8_t OSA_CLIP_START[] = {0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x81, 0xEC, 0x5C, 0x01, 0x00, 0x00};
typedef uint8_t(__cdecl *OsaClip)(void);

typedef struct { const char *name; float normal[3], on_mirror[3], room; } Mirror;
static const Mirror MIRRORS[] = {
    {"BarberAngelPine", {0.77714f, -0.62933f, 0}, {-2126.875f, -2356.725f, 31.459f}, 6},
    {"WilshireWardrobe", {0, 1, 0}, {899.135f, -1608.44f, 19.745f}, 4},
    {"TruckStop", {-0.5661f, -0.8243f, 0}, {-1551.983f, -2725.555f, 49.292f}, 6},
};

static uint8_t g_game[0x8D0000];
static int failed;
static Matrix g_view, g_projection;
static void check(int ok, const char *what) { printf("%s: %s\n", ok ? "ok" : "FAILED", what); failed += !ok; }
static int __cdecl get_transform(int kind, Matrix *out) { *out = kind == VIEW ? g_view : g_projection; return 1; }
static int __cdecl set_transform(int kind, const Matrix *matrix) { *(kind == VIEW ? &g_view : &g_projection) = *matrix; return 1; }
static void jump(uintptr_t from, void *target) {
    *(uint8_t *)from = 0xE9;
    *(int32_t *)(from + 1) = (int32_t)((uintptr_t)target - (from + 5));
}
static float dot(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

/* A camera `behind` metres behind the mirror and `aside` metres along it, that looks at its middle. */
static void look(const Mirror *mirror, float behind, float aside, int reversed) {
    const float near_plane = 0.3f, far_plane = 1884;
    const float *n = mirror->normal;
    float along[3] = {-n[1], n[0], 0}, eye[3], z[3], length;
    for (int i = 0; i < 3; i++) eye[i] = mirror->on_mirror[i] - behind * n[i] + aside * along[i] + (i == 2 ? 0.3f : 0);
    for (int i = 0; i < 3; i++) z[i] = mirror->on_mirror[i] - eye[i];
    length = sqrtf(dot(z, z));
    for (int i = 0; i < 3; i++) z[i] /= length;
    float side = sqrtf(z[0] * z[0] + z[1] * z[1]);
    float x[3] = {z[1] / side, -z[0] / side, 0};
    float y[3] = {x[1] * z[2], -x[0] * z[2], x[0] * z[1] - x[1] * z[0]};
    memset(&g_view, 0, sizeof g_view);
    for (int i = 0; i < 3; i++) { g_view.m[i][0] = x[i]; g_view.m[i][1] = y[i]; g_view.m[i][2] = z[i]; }
    g_view.m[3][0] = -dot(eye, x); g_view.m[3][1] = -dot(eye, y); g_view.m[3][2] = -dot(eye, z); g_view.m[3][3] = 1;
    memset(&g_projection, 0, sizeof g_projection);
    g_projection.m[0][0] = 1.071111f; g_projection.m[1][1] = 1.904197f; g_projection.m[2][3] = 1;
    float range = far_plane - near_plane;
    g_projection.m[2][2] = reversed ? -near_plane / range : far_plane / range;
    g_projection.m[3][2] = (reversed ? 1 : -1) * near_plane * far_plane / range;
    memcpy(PROJECTION_COPY, &g_projection, sizeof g_projection);
    memcpy((void *)0xC803D8, n, 12);
    *(float *)0xC7C61C = dot(n, mirror->on_mirror);
    *(float *)(CAMERA + CAMERA_FAR) = far_plane;
}

/* The depth of the point `out` metres in front of the middle of the mirror. It is visible with a depth from 0 to 1. */
static float depth(const Mirror *mirror, float out) {
    float p[4] = {0, 0, 0, 1}, v[4] = {0}, z = 0, w = 0;
    for (int i = 0; i < 3; i++) p[i] = mirror->on_mirror[i] + out * mirror->normal[i];
    for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) v[j] += p[i] * g_view.m[i][j];
    for (int i = 0; i < 4; i++) { z += v[i] * g_projection.m[i][2]; w += v[i] * g_projection.m[i][3]; }
    return z / w;
}
static int visible(float d) { return d >= 0 && d <= 1; }

int main(int argc, char **argv) {
    static uint8_t camera[0x200];
    if (argc < 2) return 1;
    DWORD protection;
    if ((uintptr_t)g_game > 0x7F0000 || (uintptr_t)(g_game + sizeof g_game) < 0xC90000) return 1;
    if (!VirtualProtect(g_game, sizeof g_game, PAGE_EXECUTE_READWRITE, &protection)) return 1;
    *(uint8_t **)0xC1703C = camera;
    jump(0x7FA4F0, (void *)get_transform);
    jump(0x7FA390, (void *)set_transform);
    uint8_t *osa = (uint8_t *)LoadLibraryExA(argv[1], NULL, DONT_RESOLVE_DLL_REFERENCES);
    check(osa && !memcmp(osa + OSA_CLIP, OSA_CLIP_START, sizeof OSA_CLIP_START), "the real clip function of OSA");
    if (failed) return failed;
    OsaClip osa_clip = (OsaClip)(void *)(osa + OSA_CLIP);

    static const float CAMERAS[][2] = {{4.82f, 1}, {3.61f, -2}, {1.47f, 2.5f}, {0.67f, 0.5f}, {4.7f, 0}};
    for (size_t i = 0; i < sizeof MIRRORS / sizeof *MIRRORS; i++) {
        const Mirror *mirror = &MIRRORS[i];
        for (size_t k = 0; k < sizeof CAMERAS / sizeof *CAMERAS; k++) {
            float behind = CAMERAS[k][0], aside = CAMERAS[k][1], wall = -0.3f * behind;
            printf("%s, camera %.2f m behind the mirror, %.1f m aside\n", mirror->name, behind, aside);

            look(mirror, behind, aside, 0);
            check(osa_clip() && visible(depth(mirror, 1)) && !visible(depth(mirror, wall)), "usual depth: OSA shows the room");

            look(mirror, behind, aside, 1);
            check(!correct_mirror(), "a matrix that OSA did not change stays as it is");
            check(osa_clip() && !visible(depth(mirror, 0.05f)) && !visible(depth(mirror, 1)) && !visible(depth(mirror, mirror->room)) &&
                      visible(depth(mirror, wall)), "reversed depth, without the add-on: OSA shows the wall and not the room");
            Matrix before = g_projection;
            check(correct_mirror(), "correct the matrix");
            float at = depth(mirror, 0), a = depth(mirror, 0.05f), b = depth(mirror, 1), c = depth(mirror, mirror->room);
            printf("   depth: mirror %.4f, 5 cm %.4f, 1 m %.4f, %.0f m %.4f, wall %.4f\n", at, a, b, mirror->room, c, depth(mirror, wall));
            check(fabsf(at - 1) < 0.001f && visible(a) && visible(b) && visible(c) && !visible(depth(mirror, wall)), "the room is visible, the wall is not");
            check(a > b && b > c, "nearer things cover things that are farther away");
            int same = 1;
            for (int r = 0; r < 4; r++) for (int s = 0; s < 4; s++) same &= s == 2 || before.m[r][s] == g_projection.m[r][s];
            check(same && !memcmp(PROJECTION_COPY, &g_projection, sizeof g_projection), "only the depth changes, also in the copy of the game");
        }
    }
    printf("%d failed\n", failed);
    return failed;
}
