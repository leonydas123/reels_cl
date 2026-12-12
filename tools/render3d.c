// SDF raymarcher: 3D character typing on a laptop. Writes raw RGB24 frames to stdout.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { float x, y, z; } v3;
static inline v3 V(float x, float y, float z) { v3 r = {x, y, z}; return r; }
static inline v3 add(v3 a, v3 b) { return V(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline v3 sub(v3 a, v3 b) { return V(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline v3 mul(v3 a, float s) { return V(a.x * s, a.y * s, a.z * s); }
static inline v3 vmul(v3 a, v3 b) { return V(a.x * b.x, a.y * b.y, a.z * b.z); }
static inline float dot(v3 a, v3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline float len(v3 a) { return sqrtf(dot(a, a)); }
static inline v3 nrm(v3 a) { return mul(a, 1.0f / len(a)); }
static inline v3 cross(v3 a, v3 b) { return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline v3 mixv(v3 a, v3 b, float t) { return add(a, mul(sub(b, a), t)); }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float mixf(float a, float b, float t) { return a + (b - a) * t; }
static inline float smooth(float t) { t = clampf(t, 0, 1); return t * t * (3 - 2 * t); }

static float sdSphere(v3 p, v3 c, float r) { return len(sub(p, c)) - r; }
static float sdCapsule(v3 p, v3 a, v3 b, float r) {
    v3 pa = sub(p, a), ba = sub(b, a);
    float h = clampf(dot(pa, ba) / dot(ba, ba), 0, 1);
    return len(sub(pa, mul(ba, h))) - r;
}
static float sdRBox(v3 p, v3 c, v3 h, float r) {
    v3 q = sub(p, c);
    q = V(fabsf(q.x) - h.x + r, fabsf(q.y) - h.y + r, fabsf(q.z) - h.z + r);
    v3 m = V(fmaxf(q.x, 0), fmaxf(q.y, 0), fmaxf(q.z, 0));
    return len(m) + fminf(fmaxf(q.x, fmaxf(q.y, q.z)), 0) - r;
}
static float sdEllipsoid(v3 p, v3 c, v3 r) {
    v3 q = sub(p, c);
    v3 a = V(q.x / r.x, q.y / r.y, q.z / r.z);
    v3 b = V(q.x / (r.x * r.x), q.y / (r.y * r.y), q.z / (r.z * r.z));
    float k0 = len(a), k1 = len(b);
    if (k1 < 1e-6f) return -fminf(r.x, fminf(r.y, r.z));
    return k0 * (k0 - 1.0f) / k1;
}
static float sdCylY(v3 p, v3 c, float r, float h) {
    v3 q = sub(p, c);
    float dx = sqrtf(q.x * q.x + q.z * q.z) - r, dy = fabsf(q.y) - h;
    float ox = fmaxf(dx, 0), oy = fmaxf(dy, 0);
    return fminf(fmaxf(dx, dy), 0) + sqrtf(ox * ox + oy * oy);
}
static float smin(float a, float b, float k) {
    float h = clampf(0.5f + 0.5f * (b - a) / k, 0, 1);
    return mixf(b, a, h) - k * h * (1 - h);
}

// ---------- animation state (per frame) ----------
typedef struct {
    v3 headC; float yaw, pitch;   // head
    v3 sh[2], el[2], wr[2];      // arms
    float celebrate;
    float t;
} Pose;
static Pose P;

enum { M_BG, M_FLOOR, M_DESK, M_LAPTOP, M_KEYS, M_LID, M_SCREEN, M_SKIN, M_HAIR, M_HOODIE, M_PANTS,
       M_EYE, M_MOUTH, M_CHAIR, M_MUG, M_PLANTPOT, M_LEAF, M_SHOE, M_BOUND };

static const v3 HINGE = {0, 0.766f, -0.112f};
static float lidC, lidS; // lid tilt

static v3 headLocal(v3 p) {
    v3 q = sub(p, P.headC);
    float cy = cosf(P.yaw), sy = sinf(P.yaw);
    v3 r = V(cy * q.x - sy * q.z, q.y, sy * q.x + cy * q.z);
    float cp = cosf(P.pitch), sp = sinf(P.pitch);
    return V(r.x, cp * r.y - sp * r.z, sp * r.y + cp * r.z);
}

static float mapScene(v3 p, int *mat) {
    float d = 1e9f; int m = M_BG; float t;
    // floor
    t = p.y; if (t < d) { d = t; m = M_FLOOR; }

    // desk group bound
    float bd = sdRBox(p, V(0, 0.4f, 0), V(0.8f, 0.42f, 0.45f), 0);
    if (bd < 0.05f) {
        t = sdRBox(p, V(0, 0.72f, 0.0f), V(0.78f, 0.025f, 0.42f), 0.012f); if (t < d) { d = t; m = M_DESK; }
        for (int i = 0; i < 4; i++) {
            float lx = (i & 1) ? 0.72f : -0.72f, lz = (i & 2) ? 0.36f : -0.36f;
            t = sdRBox(p, V(lx, 0.35f, lz), V(0.025f, 0.35f, 0.025f), 0.008f); if (t < d) { d = t; m = M_DESK; }
        }
    } else if (bd < d) { d = bd; m = M_BOUND; }

    // laptop + desk props
    {
        float b = sdRBox(p, V(0, 0.86f, 0.0f), V(0.68f, 0.14f, 0.36f), 0);
        if (b < 0.05f) {
            t = sdRBox(p, V(0, 0.755f, 0.0f), V(0.17f, 0.0075f, 0.118f), 0.004f);
            if (t < d) { d = t; m = (p.y > 0.761f && fabsf(p.x) < 0.145f && p.z > -0.095f && p.z < 0.02f) ? M_KEYS : M_LAPTOP; }
            v3 q = sub(p, HINGE);
            // rotate into lid frame: lid up axis = (0, lidC, -lidS)
            v3 l = V(q.x, lidC * q.y - lidS * q.z, lidS * q.y + lidC * q.z);
            t = sdRBox(l, V(0, 0.112f, 0), V(0.17f, 0.112f, 0.0055f), 0.004f);
            if (t < d) { d = t; m = (l.z > 0.004f && fabsf(l.x) < 0.158f && l.y > 0.014f && l.y < 0.21f) ? M_SCREEN : M_LID; }
            // mug
            t = sdCylY(p, V(0.42f, 0.80f, -0.02f), 0.042f, 0.052f) - 0.004f;
            t = fmaxf(t, -sdCylY(p, V(0.42f, 0.83f, -0.02f), 0.034f, 0.05f));
            float hdl = sdCapsule(p, V(0.465f, 0.825f, -0.02f), V(0.465f, 0.785f, -0.02f), 0.012f);
            t = fminf(t, fmaxf(hdl, -(p.x - 0.462f)));
            if (t < d) { d = t; m = M_MUG; }
            // plant
            t = sdCylY(p, V(-0.56f, 0.80f, 0.22f), 0.06f, 0.055f) - 0.004f; if (t < d) { d = t; m = M_PLANTPOT; }
            for (int i = 0; i < 6; i++) {
                float a = i * 1.047f + 0.3f;
                v3 tip = V(-0.56f + 0.08f * cosf(a), 0.96f + 0.03f * (i & 1), 0.22f + 0.08f * sinf(a));
                t = sdCapsule(p, V(-0.56f, 0.85f, 0.22f), tip, 0.022f); if (t < d) { d = t; m = M_LEAF; }
            }
        } else if (b < d) { d = b; m = M_BOUND; }
    }

    // chair
    {
        float b = sdRBox(p, V(0, 0.6f, 0.62f), V(0.3f, 0.6f, 0.3f), 0);
        if (b < 0.05f) {
            t = sdRBox(p, V(0, 0.47f, 0.58f), V(0.23f, 0.035f, 0.21f), 0.03f); if (t < d) { d = t; m = M_CHAIR; }
            t = sdRBox(p, V(0, 0.88f, 0.80f), V(0.21f, 0.27f, 0.035f), 0.035f); if (t < d) { d = t; m = M_CHAIR; }
            t = sdCapsule(p, V(0, 0.44f, 0.6f), V(0, 0.08f, 0.6f), 0.03f); if (t < d) { d = t; m = M_CHAIR; }
            t = sdCylY(p, V(0, 0.05f, 0.6f), 0.25f, 0.015f); if (t < d) { d = t; m = M_CHAIR; }
        } else if (b < d) { d = b; m = M_BOUND; }
    }

    // person
    {
        float b = sdRBox(p, V(0, 0.95f, 0.30f), V(0.42f, 0.75f, 0.45f), 0);
        if (b < 0.05f) {
            // legs
            for (int s = -1; s <= 1; s += 2) {
                t = sdCapsule(p, V(s * 0.095f, 0.56f, 0.55f), V(s * 0.11f, 0.55f, 0.16f), 0.072f); if (t < d) { d = t; m = M_PANTS; }
                t = sdCapsule(p, V(s * 0.11f, 0.55f, 0.16f), V(s * 0.11f, 0.09f, 0.20f), 0.06f); if (t < d) { d = t; m = M_PANTS; }
                t = sdEllipsoid(p, V(s * 0.11f, 0.045f, 0.15f), V(0.055f, 0.045f, 0.1f)); if (t < d) { d = t; m = M_SHOE; }
            }
            // torso (hoodie) with smooth shoulders
            v3 pt = V(p.x / 1.3f, p.y, p.z);
            float tor = sdCapsule(pt, V(0, 0.64f, 0.55f), V(0, 1.02f, 0.5f), 0.13f) * 1.0f;
            tor = smin(tor, sdCapsule(p, P.sh[0], P.sh[1], 0.075f), 0.06f);
            // arms
            for (int s = 0; s < 2; s++) {
                tor = smin(tor, sdCapsule(p, P.sh[s], P.el[s], 0.062f), 0.03f);
                tor = smin(tor, sdCapsule(p, P.el[s], P.wr[s], 0.052f), 0.02f);
            }
            // hood ring behind neck
            tor = smin(tor, sdCapsule(p, V(-0.07f, 1.12f, 0.53f), V(0.07f, 1.12f, 0.53f), 0.055f), 0.05f);
            if (tor < d) { d = tor; m = M_HOODIE; }
            // hands
            for (int s = 0; s < 2; s++) {
                v3 dir = nrm(sub(P.wr[s], P.el[s]));
                v3 hc = add(P.wr[s], mul(dir, 0.045f));
                t = sdEllipsoid(p, hc, V(0.042f, 0.026f, 0.05f));
                if (P.celebrate > 0.01f) t = mixf(t, sdSphere(p, hc, 0.045f), P.celebrate);
                if (t < d) { d = t; m = M_SKIN; }
            }
            // neck
            t = sdCapsule(p, V(0, 1.08f, 0.49f), V(0, 1.22f, 0.47f), 0.048f); if (t < d) { d = t; m = M_SKIN; }
            // head group
            float hb = sdSphere(p, P.headC, 0.19f);
            if (hb >= 0.05f) { if (hb < d) { d = hb; m = M_BOUND; } } else {
                v3 q = headLocal(p);
                float hd = sdEllipsoid(q, V(0, 0, 0), V(0.118f, 0.13f, 0.125f));
                hd = smin(hd, sdEllipsoid(q, V(0, -0.06f, -0.03f), V(0.085f, 0.07f, 0.085f)), 0.04f); // jaw
                for (int s = -1; s <= 1; s += 2) hd = smin(hd, sdEllipsoid(q, V(s * 0.118f, -0.005f, 0.005f), V(0.018f, 0.032f, 0.022f)), 0.01f);
                hd = smin(hd, sdSphere(q, V(0, -0.012f, -0.128f), 0.019f), 0.015f); // nose
                if (hd < d) { d = hd; m = M_SKIN; }
                // hair
                v3 n = V(0, 0.82f, 0.57f);
                float hair = sdSphere(q, V(0, 0.018f, 0.012f), 0.134f);
                hair = fmaxf(hair, -(dot(q, n) - 0.005f));
                hair = smin(hair, sdEllipsoid(q, V(0.02f, 0.105f, -0.07f), V(0.07f, 0.035f, 0.05f)), 0.03f); // fringe tuft
                if (hair < d) { d = hair; m = M_HAIR; }
                // eyebrows
                for (int s = -1; s <= 1; s += 2) {
                    t = sdCapsule(q, V(s * 0.025f, 0.05f, -0.118f), V(s * 0.065f, 0.045f, -0.108f), 0.0085f);
                    if (t < d) { d = t; m = M_HAIR; }
                }
                // eyes
                for (int s = -1; s <= 1; s += 2) {
                    t = sdEllipsoid(q, V(s * 0.043f, 0.012f, -0.114f), V(0.016f, 0.021f, 0.012f));
                    if (t < d) { d = t; m = M_EYE; }
                }
                // smile
                {
                    float sm = 1e9f;
                    for (int i = 0; i < 4; i++) {
                        float a0 = -0.6f + i * 0.4f, a1 = a0 + 0.4f;
                        v3 A = V(0.032f * sinf(a0), -0.052f + 0.012f * (1 - cosf(a0)) * 2.0f, -0.127f);
                        v3 B = V(0.032f * sinf(a1), -0.052f + 0.012f * (1 - cosf(a1)) * 2.0f, -0.127f);
                        sm = fminf(sm, sdCapsule(q, A, B, 0.0065f));
                    }
                    if (sm < d) { d = sm; m = M_MOUTH; }
                }
            }
        } else if (b < d) { d = b; m = M_BOUND; }
    }
    *mat = m;
    return d;
}

static float mapD(v3 p) { int m; return mapScene(p, &m); }

static v3 calcNormal(v3 p) {
    const float e = 0.0006f;
    float a = mapD(V(p.x + e, p.y - e, p.z - e));
    float b = mapD(V(p.x - e, p.y - e, p.z + e));
    float c = mapD(V(p.x - e, p.y + e, p.z - e));
    float dd = mapD(V(p.x + e, p.y + e, p.z + e));
    v3 n = V(a - b - c + dd, -a - b + c + dd, -a + b - c + dd);
    return nrm(n);
}

static float softShadow(v3 ro, v3 rd, float k) {
    float res = 1.0f, t = 0.03f;
    for (int i = 0; i < 48 && t < 3.0f; i++) {
        int mm; float h = mapScene(add(ro, mul(rd, t)), &mm);
        if (mm != M_BOUND) res = fminf(res, k * h / t);
        if (res < 0.002f) break;
        t += clampf(h, 0.02f, 0.25f);
    }
    res = clampf(res, 0, 1);
    return res * res * (3 - 2 * res);
}

static float calcAO(v3 p, v3 n) {
    float occ = 0, sca = 1;
    for (int i = 0; i < 5; i++) {
        float h = 0.01f + 0.05f * i;
        float dd = mapD(add(p, mul(n, h)));
        occ += (h - dd) * sca; sca *= 0.75f;
    }
    return clampf(1.0f - 2.2f * occ, 0, 1);
}

static v3 bgColor(float v) { // v: 0 top .. 1 bottom (screen space)
    v3 top = V(0.012f, 0.012f, 0.04f), bot = V(0.035f, 0.02f, 0.07f);
    return mixv(top, bot, v);
}

static v3 matColor(int m, v3 p) {
    switch (m) {
        case M_FLOOR: {
            float r = sqrtf(p.x * p.x + (p.z - 0.2f) * (p.z - 0.2f));
            return mixv(V(0.10f, 0.08f, 0.18f), V(0.03f, 0.025f, 0.06f), smooth(r / 1.6f));
        }
        case M_DESK: {
            float g = 0.5f + 0.5f * sinf(p.x * 38.0f + sinf(p.z * 9.0f) * 2.0f);
            return mixv(V(0.42f, 0.24f, 0.12f), V(0.52f, 0.31f, 0.16f), g);
        }
        case M_LAPTOP: return V(0.62f, 0.64f, 0.70f);
        case M_KEYS: {
            float kx = fabsf(fmodf(p.x + 10.0f, 0.021f) - 0.0105f), kz = fabsf(fmodf(p.z + 10.0f, 0.021f) - 0.0105f);
            return (kx < 0.0085f && kz < 0.0085f) ? V(0.08f, 0.08f, 0.1f) : V(0.3f, 0.3f, 0.34f);
        }
        case M_LID: return V(0.60f, 0.62f, 0.68f);
        case M_SCREEN: return V(0.1f, 0.5f, 0.9f);
        case M_SKIN: return V(0.76f, 0.52f, 0.38f);
        case M_HAIR: return V(0.07f, 0.05f, 0.045f);
        case M_HOODIE: return V(0.95f, 0.45f, 0.12f);
        case M_PANTS: return V(0.12f, 0.16f, 0.30f);
        case M_EYE: return V(0.02f, 0.02f, 0.025f);
        case M_MOUTH: return V(0.35f, 0.08f, 0.08f);
        case M_CHAIR: return V(0.13f, 0.13f, 0.16f);
        case M_MUG: return V(0.95f, 0.95f, 0.95f);
        case M_PLANTPOT: return V(0.85f, 0.85f, 0.88f);
        case M_LEAF: return V(0.15f, 0.55f, 0.22f);
        case M_SHOE: return V(0.9f, 0.9f, 0.92f);
    }
    return V(1, 0, 1);
}

static v3 shade(v3 ro, v3 rd, float sv) {
    float t = 0.05f; int m = M_BG; int hit = 0;
    for (int i = 0; i < 160 && t < 12.0f; i++) {
        v3 p = add(ro, mul(rd, t));
        float d = mapScene(p, &m);
        if (d < 0.0004f * t) { hit = 1; break; }
        t += d * 0.9f;
    }
    if (!hit) return bgColor(sv);
    v3 p = add(ro, mul(rd, t));
    v3 n = calcNormal(p);
    v3 col = matColor(m, p);
    if (m == M_SCREEN) {
        // emissive screen with faux code lines
        v3 q = sub(p, HINGE);
        float ly = lidC * q.y - lidS * q.z;
        float line = fmodf(ly * 70.0f, 1.0f);
        float w = 0.5f + 0.5f * sinf(floorf(ly * 70.0f) * 2.3f);
        float on = (line > 0.35f && q.x < -0.13f + 0.22f * w) ? 1.0f : 0.0f;
        v3 base = V(0.06f, 0.08f, 0.16f);
        v3 code = (fmodf(floorf(ly * 70.0f), 3.0f) < 1.0f) ? V(1.0f, 0.82f, 0.25f) : V(0.35f, 0.75f, 1.0f);
        return mixv(base, code, on * 0.9f);
    }
    v3 lkey = nrm(V(-0.55f, 0.95f, -0.6f));
    v3 lrim = nrm(V(0.6f, 0.5f, 0.9f));
    v3 scrP = add(HINGE, V(0, 0.10f * lidC, -0.10f * lidS + 0.03f));
    v3 toS = sub(scrP, p); float dS = len(toS); v3 ls = mul(toS, 1.0f / dS);
    // screen faces +z (toward person) in lid frame normal = (0, lidS, lidC)
    float scrFacing = clampf(dot(mul(ls, -1), V(0, lidS, lidC)), 0, 1);

    float ao = calcAO(p, n);
    float dif = clampf(dot(n, lkey), 0, 1);
    float sh = dif > 0.001f ? softShadow(add(p, mul(n, 0.012f)), lkey, 7.0f) : 0.0f;
    float rim = clampf(dot(n, lrim), 0, 1);
    float scr = clampf(dot(n, ls), 0, 1) * scrFacing / (1.0f + 18.0f * dS * dS);
    float sky = 0.5f + 0.5f * n.y;
    v3 h = nrm(sub(lkey, rd));
    float gloss = (m == M_EYE || m == M_LAPTOP || m == M_LID || m == M_MUG) ? 120.0f : (m == M_SKIN ? 24.0f : 10.0f);
    float ks = (m == M_EYE) ? 1.4f : (m == M_LAPTOP || m == M_LID || m == M_MUG ? 0.6f : (m == M_SKIN ? 0.12f : 0.05f));
    float spec = powf(clampf(dot(n, h), 0, 1), gloss) * ks * sh;
    float fres = powf(1.0f - clampf(dot(n, mul(rd, -1)), 0, 1), 4.0f);
    // subsurface-ish wrap for skin
    float wrap = (m == M_SKIN) ? clampf((dot(n, lkey) + 0.35f) / 1.35f, 0, 1) * 0.25f : 0.0f;

    v3 lin = V(0, 0, 0);
    lin = add(lin, mul(V(1.25f, 1.05f, 0.88f), dif * sh * 1.25f));
    lin = add(lin, mul(V(1.0f, 0.6f, 0.45f), wrap));
    lin = add(lin, mul(V(0.18f, 0.2f, 0.42f), sky * ao * 0.6f));
    lin = add(lin, mul(V(0.7f, 0.35f, 1.0f), rim * ao * 0.7f));
    lin = add(lin, mul(V(0.3f, 0.75f, 1.4f), scr * 3.0f * ao));
    v3 c = vmul(col, lin);
    c = add(c, mul(V(1, 1, 1), spec));
    c = add(c, mul(V(0.5f, 0.35f, 0.9f), fres * 0.25f * ao));
    // fog into background
    float fog = 1.0f - expf(-0.012f * t * t);
    c = mixv(c, bgColor(sv), fog);
    return c;
}

static void setPose(float time) {
    P.t = time;
    float cel = smooth((time - 13.0f) / 0.6f);
    P.celebrate = cel;
    P.headC = V(0, 1.335f, 0.445f);
    // typing: small head motion, look at screen; celebrate: look up at camera
    P.yaw = 0.06f * sinf(time * 0.9f) * (1 - cel) + cel * 0.35f;
    P.pitch = (0.10f + 0.025f * sinf(time * 2.1f)) * (1 - cel) - cel * 0.12f;
    P.headC.y += 0.004f * sinf(time * 4.0f) * (1 - cel) + cel * 0.02f;
    for (int s = 0; s < 2; s++) {
        float sg = s == 0 ? 1.0f : -1.0f;
        v3 sh = V(sg * 0.165f, 1.07f, 0.48f);
        float ph = time * 13.0f + (s ? 1.7f : 0.0f);
        float tap = fmaxf(0, sinf(ph)) * fmaxf(0, sinf(time * 3.1f + s));
        v3 wrT = V(sg * (0.075f + 0.015f * sinf(time * 2.3f + s * 2.0f)), 0.795f + 0.018f * tap, 0.07f + 0.012f * sinf(time * 1.7f + s));
        v3 elT = V(sg * 0.215f, 0.87f, 0.33f);
        float wave = sinf(time * 9.0f + s * 3.14159f);
        v3 wrC = V(sg * 0.34f + 0.03f * wave, 1.47f, 0.40f);
        v3 elC = V(sg * 0.31f, 1.22f, 0.47f);
        P.sh[s] = sh;
        P.el[s] = mixv(elT, elC, cel);
        P.wr[s] = mixv(wrT, wrC, cel);
    }
}

int main(int argc, char **argv) {
    int W = 1080, H = 1920, fps = 30;
    int f0 = atoi(argv[1]), f1 = atoi(argv[2]);
    int ss = argc > 3 ? atoi(argv[3]) : 1;
    float tilt = 0.30f; lidC = cosf(tilt); lidS = sinf(tilt);
    unsigned char *buf = malloc(W * H * 3);
    for (int f = f0; f < f1; f++) {
        float time = f / (float)fps;
        setPose(time);
        // camera: slow orbit + push-in
        float intro = smooth(time / 3.0f);
        float ang = -2.45f + 0.35f * (1 - intro) + 0.10f * sinf(time * 0.25f);
        float dist = mixf(2.1f, 1.6f, intro) - 0.12f * smooth((time - 12.5f) / 2.0f);
        v3 tgt = V(0.02f, 1.06f, 0.24f);
        v3 ro = V(tgt.x + dist * cosf(ang), 1.42f + 0.05f * sinf(time * 0.4f), tgt.z + dist * sinf(ang));
        v3 ww = nrm(sub(tgt, ro));
        v3 uu = nrm(cross(ww, V(0, 1, 0)));
        v3 vv = cross(uu, ww);
        float fl = 1.0f / tanf(0.5f * 62.0f * 3.14159f / 180.0f);
        #pragma omp parallel for schedule(dynamic, 4)
        for (int y = 0; y < H; y++) {
            for (int x = 0; x < W; x++) {
                v3 acc = V(0, 0, 0);
                for (int sy = 0; sy < ss; sy++) for (int sx = 0; sx < ss; sx++) {
                    float px = x + (sx + 0.5f) / ss, py = y + (sy + 0.5f) / ss;
                    // vertical frame; shift subject: screen center offset
                    float u = (2 * px - W) / (float)H;
                    float v = -(2 * py - H) / (float)H - 0.17f;
                    v3 rd = nrm(add(add(mul(uu, u), mul(vv, v)), mul(ww, fl)));
                    acc = add(acc, shade(ro, rd, py / H));
                }
                acc = mul(acc, 1.0f / (ss * ss));
                // tonemap + gamma
                v3 c = V(acc.x / (1 + acc.x * 0.35f), acc.y / (1 + acc.y * 0.35f), acc.z / (1 + acc.z * 0.35f));
                c = V(powf(clampf(c.x, 0, 1), 0.4545f), powf(clampf(c.y, 0, 1), 0.4545f), powf(clampf(c.z, 0, 1), 0.4545f));
                unsigned char *o = buf + (y * W + x) * 3;
                o[0] = (unsigned char)(c.x * 255.0f + 0.5f); o[1] = (unsigned char)(c.y * 255.0f + 0.5f); o[2] = (unsigned char)(c.z * 255.0f + 0.5f);
            }
        }
        fwrite(buf, 1, W * H * 3, stdout);
        fflush(stdout);
    }
    return 0;
}
