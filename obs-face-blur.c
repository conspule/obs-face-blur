#include <stdio.h>
#include <windows.h>
extern IMAGE_DOS_HEADER __ImageBase;
static char model_path[32768];
static void *load_runtime(void) {
  wchar_t path[32768];
  DWORD n = GetModuleFileNameW((HMODULE)&__ImageBase, path, 32768);
  if (!n || n >= 32768)
    return NULL;
  wchar_t *file = wcsrchr(path, L'\\');
  if (!file || file - path > 32690)
    return NULL;
  wcscpy(file, L"\\..\\..\\data\\face.task");
  if (!WideCharToMultiByte(CP_UTF8, 0, path, -1, model_path, sizeof model_path,
                           NULL, NULL))
    return NULL;
  wcscpy(file, L"\\..\\..\\data\\libmediapipe.dll");
  return LoadLibraryExW(path, NULL, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
}
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned char B;
typedef struct {
  B *p[8];
  unsigned stride[8], w, h;
  uint64_t t;
  int fmt;
} Frame;
static int clamp(int x, int n) { return x < 0 ? 0 : x >= n ? n - 1 : x; }
static void box(B *src, B *dst, int w, int h, int channels, int r,
                int vertical) {
  int n = vertical ? h : w, lines = vertical ? w : h,
      step = vertical ? w * channels : channels;
  for (int y = 0; y < lines; y++)
    for (int c = 0; c < channels; c++) {
      int start = (vertical ? y : y * w) * channels + c, s = 0;
      B *a = src + start, *b = dst + start;
      for (int i = -r; i <= r; i++)
        s += a[clamp(i, n) * step];
      for (int i = 0; i < n; i++) {
        b[i * step] = (s + r) / (2 * r + 1);
        s += a[clamp(i + r + 1, n) * step] - a[clamp(i - r, n) * step];
      }
    }
}

static void polygon(B *m, int w, int h, float *x, float *y) {
  for (int j = 0; j < h; j++) {
    int a[36], n = 0;
    for (int k = 0, l = 35; k < 36; l = k++)
      if ((y[k] > j) != (y[l] > j)) {
        int v = clamp((int)(x[k] + (j - y[k]) * (x[l] - x[k]) / (y[l] - y[k])),
                      w + 1),
            i = n++;
        while (i && a[i - 1] > v) {
          a[i] = a[i - 1];
          i--;
        }
        a[i] = v;
      }
    for (int i = 1; i < n; i += 2)
      memset(m + j * w + a[i - 1], 255, a[i] - a[i - 1]);
  }
}
#define EXPORT __declspec(dllexport)

typedef struct {
  char *buf;
  unsigned size;
  char *path;
  int delegate;
} Base;
typedef struct {
  Base base;
  int mode, count;
  float a, b, c;
  B blend, matrix;
  void *cb;
} Options;
typedef struct {
  float x, y, z;
  B hv;
  float v;
  B hp;
  float p;
  char *name;
} Point;
typedef struct {
  Point *pts;
  unsigned n;
} Points;
typedef struct {
  Points *faces;
  unsigned n;
  void *b;
  unsigned bn;
  void *m;
  unsigned mn;
} Result;
static int (*create)(Options *, void **, char **),
    (*detect)(void *, void *, void *, int64_t, Result *, char **),
    (*closemp)(void *, char **),
    (*img)(int, int, int, B *, int, void **, char **);
static void (*release)(Result *), (*freeimg)(void *), (*errfree)(char *),
    (*logmsg)(int, const char *, ...);
typedef struct {
  void *task;
  int64_t time;
  B *buf;
  int size, seen, first, miss, lastw, lasth;
  int64_t lastok;
  _Atomic int cfg[6];
} State;
static void *(*props_new)(void),
    *(*list_new)(void *, const char *, const char *, int, int),
    *(*slider)(void *, const char *, const char *, int, int, int),
    *(*color_new)(void *, const char *, const char *);
static size_t (*item)(void *, const char *, int64_t);
static void (*def)(void *, const char *, int64_t);
static int64_t (*get)(void *, const char *);
enum { MODE, BLUR, BLOCK, PAD, SOFT, COLOR, COUNT };
static const char *keys[] = {"mode",    "blur", "block",
                             "padding", "soft", "fill"};
static int initial[] = {0, 10, 24, 0, 4, 0xff000000}, lo[] = {0, 2, 6, 0, 0},
           hi[] = {2, 32, 96, 80, 24};
static void defaults(void *d) {
  for (int i = 0; i < COUNT; i++)
    def(d, keys[i], initial[i]);
}
static void *properties(void *unused) {
  void *p = props_new(), *l = list_new(p, "mode", "Effect", 2, 1);
  item(l, "Blur", 0);
  item(l, "Pixelate", 1);
  item(l, "Solid color", 2);
  slider(p, "blur", "Blur strength", 2, 32, 1);
  slider(p, "block", "Pixel size (px)", 6, 96, 2);
  color_new(p, "fill", "Fill color");
  slider(p, "padding", "Mask padding (px)", 0, 80, 1);
  slider(p, "soft", "Edge softness (px)", 0, 24, 1);
  return p;
}
static void update(State *s, void *d) {
  for (int i = 0; i < COUNT; i++) {
    int v = d ? (int)get(d, keys[i]) : initial[i];
    if (i != COLOR)
      v = lo[i] + clamp(v - lo[i], hi[i] - lo[i] + 1);
    s->cfg[i] = v;
  }
}
static void mosaic(B *a, int w, int h, int size) {
  size &= ~1;
  for (int y = 0; y < h; y += size)
    for (int x = 0; x < w; x += size) {
      int endx = x + size < w ? x + size : w,
          endy = y + size < h ? y + size : h;
      int lum = 0, u = 0, v = 0, n = (endx - x) * (endy - y) / 2;
      for (int j = y; j < endy; j++)
        for (int i = x; i < endx; i += 2) {
          B *q = a + 2 * (j * w + i);
          lum += q[0] + q[2];
          u += q[1];
          v += q[3];
        }
      lum /= 2 * n;
      u /= n;
      v /= n;
      for (int j = y; j < endy; j++)
        for (int i = x; i < endx; i += 2) {
          B *q = a + 2 * (j * w + i);
          q[0] = q[2] = lum;
          q[1] = u;
          q[3] = v;
        }
    }
}
static void solid(B *a, int n, unsigned color) {
  int r = color & 255, g = (color >> 8) & 255, b = (color >> 16) & 255;
  B y = 16 + ((66 * r + 129 * g + 25 * b + 128) >> 8),
    u = 128 + ((-38 * r - 74 * g + 112 * b + 128) >> 8),
    v = 128 + ((112 * r - 94 * g - 18 * b + 128) >> 8);
  for (int i = 0; i < 2 * n; i += 4) {
    a[i] = a[i + 2] = y;
    a[i + 1] = u;
    a[i + 3] = v;
  }
}

static const char *name(void *p) { return "obs-face-blur"; }
static void *init(void *a, void *b) {
  State *s = calloc(1, sizeof(State));
  if (!s)
    return NULL;
  Options opt = {{0, 0, model_path, 0}, 2, 2, .48f, .5f, .5f, 0, 0, 0};
  char *e = 0;
  if (create(&opt, &s->task, &e)) {
    logmsg(100, "[obs-face-blur] init failed %s", e ? e : "");
    if (e)
      errfree(e);
  }
  update(s, a);
  return s;
}
static void destroy(State *s) {
  char *e = 0;
  if (s->task)
    closemp(s->task, &e);
  if (e)
    errfree(e);
  free(s->buf);
  free(s);
}
static int cover(B *m, int w, int h, Point *p, int pad) {
  float dx = (p[454].x - p[234].x) * w, dy = (p[454].y - p[234].y) * h;
  float span = hypotf(dx, dy), depth = fabsf(p[454].z - p[234].z) * w;
  float height = hypotf((p[10].x - p[152].x) * w, (p[10].y - p[152].y) * h);
  float nx = (p[1].x - (p[454].x + p[234].x) * .5f) * w,
        ny = (p[1].y - (p[454].y + p[234].y) * .5f) * h;
  if (!(span > 12 && height > 24 && height < 3 * h))
    return 0;
  float yaw = fmaxf(depth / hypotf(depth, span),
                    fabsf(nx * dx + ny * dy) * 1.65f / (span * span));
  if (!isfinite(yaw))
    return 0;
  if (span < height * .39f)
    yaw = fmaxf(yaw, .85f);
  float t = fminf(1.2f, fmaxf(0, (yaw - .14f) / .56f));
  float margin = 6 + pad + height * (.018f + .145f * t * t);
  for (int i = 0; i < 468; i++)
    if (!isfinite(p[i].x) || !isfinite(p[i].y) || fabsf(p[i].x) > 3 ||
        fabsf(p[i].y) > 3)
      return 0;
  float a[36], b[36], d[36], x[36], y[36];
  for (int j = 0; j < 36; j++) {
    float theta = j * .1745329252f;
    a[j] = cosf(theta);
    b[j] = sinf(theta);
    float lim = -1e8f;
    for (int i = 0; i < 468; i++)
      lim = fmaxf(lim, p[i].x * w * a[j] + p[i].y * h * b[j]);
    d[j] = lim + margin;
  }
  for (int j = 0; j < 36; j++) {
    int k = (j + 1) % 36;
    float det = a[j] * b[k] - a[k] * b[j];
    x[j] = (d[j] * b[k] - d[k] * b[j]) / det;
    y[j] = (a[j] * d[k] - a[k] * d[j]) / det;
  }
  polygon(m, w, h, x, y);
  return 1;
}

static Frame *process(State *s, Frame *f) {
  if (!f)
    return NULL;
  int w = f->w, h = f->h;
  if (f->fmt != 4 || !w || !h || w > 4096 || h > 4096 || w % 2 ||
      f->stride[0] < 2 * w || !s->task)
    return NULL;
  int n = w * h;
  if (s->size < n) {
    B *t = realloc(s->buf, 11 * n);
    if (!t)
      return NULL;
    s->buf = t;
    s->size = n;
  }
  B *rgb = s->buf, *mask = rgb + 3 * n, *temp = mask + n, *aa = temp + n,
    *bb = aa + 2 * n;
  for (int y = 0; y < h; y++) {
    B *p = f->p[0] + y * f->stride[0];
    memcpy(aa + 2 * w * y, p, 2 * w);
    for (int x = 0; x < w; x += 2, p += 4) {
      int u = p[1] - 128, v = p[3] - 128;
      for (int k = 0; k < 2; k++) {
        int l = 298 * (p[2 * k] - 16) + 128;
        B *q = rgb + 3 * (y * w + x + k);
        q[0] = clamp((l + 409 * v) >> 8, 256);
        q[1] = clamp((l - 100 * u - 208 * v) >> 8, 256);
        q[2] = clamp((l + 516 * u) >> 8, 256);
      }
    }
  }
  void *im = 0;
  char *e = 0;
  Result res = {0};
  int found = 0, unsafe = 0, soft = s->cfg[SOFT], mode = s->cfg[MODE];
  int64_t ts = f->t / 1000000;
  s->time = ts > s->time ? ts : s->time + 1;
  memset(mask, 0, n);
  if (!img(1, w, h, rgb, 3 * n, &im, &e) &&
      !detect(s->task, im, 0, s->time, &res, &e)) {
    for (int i = 0; i < res.n && i < 2; i++) {
      Points face = res.faces[i];
      if (face.n < 468 ||
          !cover(mask, w, h, face.pts, s->cfg[PAD] + (soft > 4 ? soft - 4 : 0)))
        unsafe = 1;
      else
        found++;
    }
    release(&res);
  }
  if (im)
    freeimg(im);
  if (e) {
    if (!s->first)
      logmsg(100, "[obs-face-blur] %s", e);
    errfree(e);
  }
  if (!s->first++)
    logmsg(300, "[obs-face-blur] processing YUY2 %dx%d", w, h);
  B *last = s->buf + 9 * n;
  if (unsafe)
    found = 0;
  if (!found && s->lastw == w && s->lasth == h && s->time - s->lastok <= 350 &&
      ++s->miss <= 10) {
    for (int y = 0; y < h; y++)
      memcpy(f->p[0] + y * f->stride[0], last + 2 * w * y, 2 * w);
    return f;
  }
  if (found) {
    if (!s->seen++)
      logmsg(300, "[obs-face-blur] contour applied");
    box(mask, temp, w, h, 1, soft, 0);
    box(temp, mask, w, h, 1, soft, 1);
  } else
    memset(mask, 255, n);
  int r = found ? s->cfg[BLUR] : 21;
  if (found && mode == 1)
    mosaic(aa, w, h, s->cfg[BLOCK]);
  else if (found && mode == 2)
    solid(aa, n, s->cfg[COLOR]);
  else
    for (int i = 0; i < 3; i++) {
      box(aa, bb, w / 2, h, 4, r, 0);
      box(bb, aa, w / 2, h, 4, r * 2, 1);
    }
  for (int y = 0; y < h; y++) {
    B *p = f->p[0] + y * f->stride[0];
    for (int x = 0; x < 2 * w; x++) {
      int m = mask[y * w + x / 2];
      p[x] = (m * aa[2 * y * w + x] + (255 - m) * p[x] + 127) / 255;
    }
  }
  if (found) {
    s->miss = 0;
    s->lastok = s->time;
    s->lastw = w;
    s->lasth = h;
    for (int y = 0; y < h; y++)
      memcpy(last + 2 * w * y, f->p[0] + y * f->stride[0], 2 * w);
  } else
    s->lastw = 0;
  return f;
}
static struct {
  char *id;
  int type, flags;
  void *cb[15];
} info = {"face-oval", // Keep the source ID for saved OBS scenes.
          1,
          5,
          {name, init, destroy, [5] = defaults, [6] = properties, [7] = update,
           [14] = process}};
EXPORT uint32_t obs_module_ver(void) { return (33 << 24) | 1; }
EXPORT void obs_module_set_pointer(void *p) {}
EXPORT _Bool obs_module_load(void) {
  void *obs = GetModuleHandleA("obs.dll");
  void (*reg)(void *, size_t) =
      (void *)GetProcAddress(obs, "obs_register_source_s");
  logmsg = (void *)GetProcAddress(obs, "blog");
  void *mp = load_runtime();
  if (!mp || !reg || !logmsg)
    return 0;
#define FN(f, n)                                                               \
  if (!(f = (void *)GetProcAddress(mp, #n)))                                   \
  return 0
  FN(create, MpFaceLandmarkerCreate);
  FN(detect, MpFaceLandmarkerDetectForVideo);
  FN(closemp, MpFaceLandmarkerClose);
  FN(release, MpFaceLandmarkerCloseResult);
  FN(img, MpImageCreateFromUint8Data);
  FN(freeimg, MpImageFree);
  FN(errfree, MpErrorFree);
#define OBSFN(f, n)                                                            \
  if (!(f = (void *)GetProcAddress(obs, #n)))                                  \
  return 0
  OBSFN(props_new, obs_properties_create);
  OBSFN(list_new, obs_properties_add_list);
  OBSFN(slider, obs_properties_add_int_slider);
  OBSFN(color_new, obs_properties_add_color);
  OBSFN(item, obs_property_list_add_int);
  OBSFN(def, obs_data_set_default_int);
  OBSFN(get, obs_data_get_int);
  reg(&info, sizeof(info));
  return 1;
}

