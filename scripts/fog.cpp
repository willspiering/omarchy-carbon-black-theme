// Locked photographic plate with three advected depth slices.
// Positions in scene profiles are in original photograph pixels.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>
using namespace std;
constexpr int W = 1672, H = 942, w = W / 2, h = H / 2, N = 1024;
using Byte = unsigned char;
Byte plate[H][W][3], out[H][W][3];
float linearRGB[256], srgb[65536], tile[N][N];
struct Lamp {
  float x, y, power;
};
struct Profile {
  Lamp lamps[2];
  float roof, ground, center, radius;
};
Profile profiles[] = {
    {{{288, 466, .66}, {828, 480, 1}}, 227, 805, 865, 662},
    {{{608, 577, 1}, {1045, 578, 1}}, 388, 770, 829, 299},
    {{{317, 489, .52}, {742, 493, 1}}, 335, 735, 704, 448},
    {{{889, 423, 1.2}, {219, 408, .74}}, 120, 856, 1030, 875}};
Profile scene;
int id;
float sq(float a) { return a * a; }
float sat(float a) { return clamp(a, 0.f, 1.f); }
float smooth(float a, float b, float x) {
  float t = sat((x - a) / (b - a));
  return t * t * (3 - 2 * t);
}
float mix(float a, float b, float f) { return a + (b - a) * f; }

// A seamless octave pyramid sampled along continuously deformed trajectories.
float sample(float x, float y) {
  x += 4096;
  y += 4096;
  int i = int(x) & 1023, j = int(y) & 1023, k = (i + 1) & 1023,
      l = (j + 1) & 1023;
  float a = x - int(x), b = y - int(y);
  return mix(mix(tile[j][i], tile[j][k], a), mix(tile[l][i], tile[l][k], a), b);
}
void turbulence() {
  mt19937 gen(819 + id);
  static float grid[N][N];
  for (int n = 8; n <= N; n *= 2) {
    for (int j = 0; j < n; j++)
      for (int i = 0; i < n; i++)
        grid[j][i] = uniform_real_distribution<float>(-1, 1)(gen);
    float amp = powf(8.f / n, .84f);
    for (int y = 0; y < N; y++)
      for (int x = 0; x < N; x++) {
        float u = x * n / float(N), v = y * n / float(N);
        int i = u, j = v, k = (i + 1) % n, l = (j + 1) % n;
        float a = smooth(i, i + 1, u), b = smooth(j, j + 1, v);
        tile[y][x] += amp * mix(mix(grid[j][i], grid[j][k], a),
                                mix(grid[l][i], grid[l][k], a), b);
      }
  }
}
float cloud(float x, float y, float t, float speed) {
  float u = x - speed * t, v = y + 9 * t;
  // Curl of a moving stream function, followed by smaller eddies.
  float a = u * .54f + 12 * t, b = v * .69f - 6 * t;
  u += 46 * (sample(a, b + 29) - sample(a, b - 29));
  v -= 34 * (sample(a + 29, b) - sample(a - 29, b));
  float p = u + 21 * sample(u * 1.33f - 19 * t, v * 1.33f);
  float q = v + 21 * sample(u * 1.25f, v * 1.25f + 340 + 13 * t);
  return sample(p * .76f, q * .94f) +
         .21f * sample(p * 1.9f + 20 * t, q * 2.2f);
}
struct Mask {
  float body, emitter, spill, road, halo, streak;
};
Mask masks[H][W];
bool rear;
// Scene 3 looks down the street between the fender and a defocused post.
struct Street {
  float visible, wet;
};
Street street[H][W];
void streetMask(int x, int y, float gray) {
  if (x < 1100 || x > 1410)
    return;
  // Trace the outside of the nose, tire and contact patch in plate pixels.
  constexpr float edge[][2] = {{465, 1118}, {485, 1145}, {498, 1156},
                               {515, 1169}, {541, 1175}, {569, 1177},
                               {616, 1176}, {648, 1172}, {671, 1165},
                               {686, 1156}, {712, 1147}};
  float border = 1147;
  for (int i = 1; i < 11; i++)
    if (y <= edge[i][0]) {
      auto a = edge[i - 1], b = edge[i];
      border = mix(a[1], b[1], sat((y - a[0]) / (b[0] - a[0])));
      break;
    }
  float visible = smooth(border, border + 9, x) * smooth(1397, 1345, x);
  float footprint =
      expf(-sq((x - 1254) / 117.f) - sq((y - 629 + .32f * (x - 1254)) / 94));
  street[y][x] = {visible, footprint * smooth(555, 594, y + .08f * (x - 1254)) *
                               (.028f + smooth(10, 154, gray))};
}
// The far projector is foreshortened. Follow the sloping row of diodes,
// using the plate for individual highlights and keeping the bonnet dark.
float farLens(float x, float y, float gray) {
  float dx = x - 219, dy = y - 408;
  float u = .74f * dx - .67f * dy, v = .67f * dx + .74f * dy;
  float core = expf(-sq(u / 15) - sq(v / 8));
  float blade = smooth(5, 0, abs(v - 10 - .0015f * sq(u))) *
                smooth(-86, -68, u) * smooth(31, 12, u);
  float glass =
      smooth(20, 12, abs(v - .0016f * sq(u))) * smooth(89, 64, abs(u));
  return 1.18f * core + (.19f * blade + .88f * glass * smooth(32, 200, gray));
}
void prepare() {
  turbulence();
  for (int i = 0; i < 256; i++) {
    float c = i / 255.f;
    linearRGB[i] = c <= .04045f ? c / 12.92f : powf((c + .055f) / 1.055f, 2.4f);
  }
  for (int i = 0; i < 65536; i++) {
    float c = i / 65535.f;
    srgb[i] = 255 * (c <= .0031308f ? 12.92f * c
                                    : 1.055f * powf(c, 1 / 2.4f) - .055f);
  }
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      auto &m = masks[y][x];
      auto c = plate[y][x];
      if (rear)
        streetMask(x, y, c[1]);
      float r = abs(x - scene.center) / scene.radius;
      m.body = smooth(1.21, .85, r) *
               smooth(scene.roof - 96, scene.roof + 86, y - 170 * r * r) *
               smooth(scene.ground + 72, scene.ground - 20, y);
      for (auto l : scene.lamps) {
        if (!l.power)
          continue;
        float dx = x - l.x, dy = y - l.y;
        float width = id == 2 ? 78 : (l.x < 400 ? 46 : (id == 4 ? 163 : 115));
        float window = smooth(1.1, .75, abs(dx) / width) *
                       smooth(1.15, .77, abs(dy) / (rear ? 28 : 53));
        if (rear) {
          bool blade = x < 400 ? (y < 476 || y > 503)
                               : (y >= 466 && y < 510 && y <= 513 && x >= 636 &&
                                  x <= 812);
          m.emitter += window * blade * smooth(6, 87, c[0] - c[1]) *
                       (.32f + .68f * smooth(40, 180, c[0]));
        } else if (id == 4 && l.x < 400) {
          if (abs(dx) < 94 && abs(dy) < 94)
            m.emitter += farLens(x, y, c[1]);
        } else {
          // Exclude bonnet ridges and chrome outside the lamp housings.
          if (id == 1 && l.x < 400)
            window *= smooth(796, 778, x + y) * smooth(426, 448, y);
          else if (id == 1)
            window *= smooth(445, 456, y + .19f * dx) * smooth(935, 924, x);
          else if (id == 4)
            window *= smooth(384, 395, y + .23f * dx) * smooth(1035, 1020, x);
          else
            window *= smooth(534, 551, y) * smooth(616, 605, y) *
                      smooth(78, 61, abs(dx));
          float projector = expf(-sq(dx / 32) - sq(dy / 24));
          m.emitter +=
              window * smooth(66, 204, c[1]) * (.58f + .42f * projector);
        }
        float d = sq(dx / width) + sq(dy / 52);
        m.spill = max(m.spill, expf(-.45f * d));
        if (id == 1 && l.x < 400 && x < 300)
          m.spill = max(m.spill, expf(-sq((dy + .34f * dx) / 86)));
        float offset = id == 2 ? (x < 830 ? 55 : 22)
                               : (rear ? -42 : (l.x < 400 ? -43 : -275));
        float wet = smooth(scene.ground - 42, scene.ground + 34, y) *
                    expf(-sq((dx - offset) / (rear ? 93 : 147)));
        if (id == 4 && l.x < 400)
          wet = 5.3f * smooth(755, 801, y - .2f * (x - 170)) *
                expf(-sq((x - 139) / 151.f) - sq((y - 801) / 82.f));
        m.road +=
            wet * (.024f + smooth(2, rear ? 36 : (id == 4 ? 165 : 99), c[1]));
        m.halo += l.power / (1 + sq(dx / 40) + sq(dy / 31));
        m.streak += l.power * expf(-abs(dx) / 152 - sq(dy / 3.7f));
      }
    }
}
// Separable diffusion of the photographed LED silhouettes in the lens.
void bloom() {
  static float tmp[H][W];
  for (int radius : {4, 14, 35}) {
    for (int y = 0; y < H; y++) {
      float sum = 0;
      for (int x = -radius; x < W; x++) {
        if (x + radius < W)
          sum += masks[y][x + radius].emitter;
        if (x > radius)
          sum -= masks[y][x - radius - 1].emitter;
        if (x >= 0)
          tmp[y][x] = sum / (2 * radius + 1);
      }
    }
    for (int x = 0; x < W; x++) {
      float sum = 0;
      for (int y = -radius; y < H; y++) {
        if (y + radius < H)
          sum += tmp[y + radius][x];
        if (y > radius)
          sum -= tmp[y - radius - 1][x];
        if (y >= 0)
          masks[y][x].halo += (rear ? 3.4f : 1.f) * sum / (2 * radius + 1);
      }
    }
  }
}
struct Air {
  float density, shade, light, trans, forward;
};
Air air[h][w];
float phase(float cosine) {
  constexpr float g = .68f;
  return powf(sq(1 - g) / (1 + g * g - 2 * g * cosine), 1.5f);
}
float transmission(Lamp l, float dx, float dy, float d) {
  float depth = 0;
  constexpr int steps = 24;
  for (int i = 0; i < steps; i++) {
    float f = (i + .5f) / steps;
    depth += air[int((l.y + dy * f) * .5f)][int((l.x + dx * f) * .5f)].density;
  }
  return expf(-depth * d / (steps * 1030));
}
// Only scattered light is visible from the hidden forward-facing lamps.
float downStreet(float x, float y) {
  if (x < 1110 || x > 1400)
    return 0;
  float sum = 0;
  for (auto l : {Lamp{1151, 553, 1}, Lamp{1126, 531, .43f}}) {
    float dx = x - l.x, dy = y - l.y;
    if (dx <= 0)
      continue;
    float d = sqrtf(dx * dx + dy * dy);
    float v = (dy + .105f * dx) / (24 + .29f * dx);
    float cone = expf(-sq(v)) * phase(1 - .021f * sq(v));
    sum += l.power * smooth(0, 43, dx) * transmission(l, dx, dy, d) *
           (.18f * cone / (1 + sq(d / 211)) + .044f / (1 + sq(d / 83)));
  }
  return sum;
}
float transport(float x, float y, Lamp l) {
  float dx = x - l.x, dy = y - l.y;
  float d = sqrtf(dx * dx + dy * dy);
  float beam = 0;
  if (!rear) {
    float axis = id == 2 ? (l.x < 800 ? -1 : 1) * dx : -dx;
    float across = id == 2 ? dy - .55f * axis : dy - .235f * axis;
    float spread = 24 + max(axis, 0.f) * (id == 2 ? .71f : .21f);
    beam = smooth(-12, 65, axis) * expf(-sq(across / spread)) *
           phase(1 - .034f * sq(across / spread)) / (1 + sq(d / 436));
  }
  float diffuse = 1 / (1 + sq(d / (rear ? 69 : 83)));
  if (diffuse < .009f && beam < .002f)
    return 0;
  return l.power * transmission(l, dx, dy, d) *
         (.19f * diffuse * smooth(.009, .03, diffuse) +
          (id == 4 && l.x < 400 ? .285f : .146f) * beam);
}
float shoulder(float c) {
  return c < .76f ? c : 1 - .24f / (1 + (c - .76f) / .24f);
}
void frame(int index, bool loop) {
  float t = index / 24.f, start = loop ? 7.8f : 1.f;
  float amount = (loop ? smooth(0, 5.8, t) : 1) *
                 (1 - smooth(start + .32f, loop ? 15.55f : 5.86f, t));
  float on = (loop ? 1 - smooth(5.6, 5.92, t) : 0) +
             smooth(start - .04f, start + .085f, t);
  if (amount == 0) {
    fwrite(plate, 1, sizeof plate, stdout);
    return;
  }
  float fade = smooth(.02, .88, amount);
#pragma omp parallel
  {
#pragma omp for
    for (int j = 0; j < h; j++)
      for (int i = 0; i < w; i++) {
        float x = 2 * i, y = 2 * j;
        float back = cloud(.61f * x + 389, .9f * y, t, 14);
        float bank = cloud(.8f * x, 1.4f * y + 239, t, 42);
        float near = cloud(.58f * x + 702, 1.12f * y + 711, t, 65);
        float ground = expf(-sq((y - scene.ground + 105 + 96 * back) / 207));
        float low = smooth(scene.roof - 200, scene.roof + 210, y + 90 * near);
        float edge = abs(x - scene.center) / 900;
        float cover =
            sat(amount + (edge - .42f) * amount * (1 - amount) * 1.9f);
        float far = (1 - masks[j * 2][i * 2].body) *
                    (.24f + .82f * sq(max(0.f, .79f + back)));
        float mid = ground * (.3f + 1.63f * sq(max(0.f, .94f + bank)));
        float front =
            (.21f + .79f * low) * (.75f + 1.54f * sq(max(0.f, .84f + near)));
        auto &a = air[j][i];
        a.density = cover * (far + mid + front);
        a.trans = expf(-a.density);
        a.shade = (.0017f + .0051f * sq(max(.1f, .86f + .62f * back)) +
                   .0032f * ground * (1 + bank)) *
                  (.49f + .51f * low);
      }
#pragma omp for
    for (int j = 0; j < h; j++)
      for (int i = 0; i < w; i++) {
        auto &a = air[j][i];
        a.light = 0;
        a.forward = rear && on > 0 ? downStreet(i * 2, j * 2) : 0;
        if (on > 0)
          for (auto l : scene.lamps)
            if (l.power)
              a.light += transport(i * 2, j * 2, l);
      }
#pragma omp for
    for (int y = 0; y < H - 1; y++) {
      unsigned seed = 12347 + y * 67391u + index * 391u;
      auto random = [&]() {
        seed = 1664525 * seed + 1013904223;
        return (seed >> 8) * (1.f / 16777216);
      };
      for (int x = 0; x < W; x++) {
        int i = x / 2, j = y / 2, k = min(i + 1, w - 1), b = min(j + 1, h - 1);
        auto interp = [&](float Air::*member) {
          return mix(mix(air[j][i].*member, air[j][k].*member, (x & 1) * .5f),
                     mix(air[b][i].*member, air[b][k].*member, (x & 1) * .5f),
                     (y & 1) * .5f);
        };
        float trans = interp(&Air::trans), shade = interp(&Air::shade),
              light = interp(&Air::light);
        auto m = masks[y][x];
        float white = 0;
        if (rear && street[y][x].visible > 0) {
          auto road = street[y][x];
          white = on * road.visible *
                  ((1 - trans) * interp(&Air::forward) +
                   amount * .22f * road.wet * (.32f + .68f * sqrtf(trans)));
        }
        float grain = (random() - random()) * 1.64f * fade;
        float scatter = on * ((1 - trans) * light +
                              amount * (.16f * m.halo + .013f * m.streak +
                                        (rear ? .185f : .085f) * m.road *
                                            (.22f + .78f * sqrtf(trans))));
        for (int c = 0; c < 3; c++) {
          float base = linearRGB[plate[y][x][c]];
          float tint = rear ? (c == 0   ? 1.f
                               : c == 1 ? .012f
                                        : .004f)
                            : (.72f + .14f * c);
          float exposure =
              1 - fade * (.47f + m.body * (.50f - .14f * sqrtf(base)));
          float dark =
              1 - (1 - on) * sat(1.4f * m.spill + 2 * m.road + 5 * m.emitter);
          float value = base * trans * exposure * dark +
                        (1 - trans) * shade * (.8f + .12f * c);
          value +=
              tint * scatter + on * m.emitter * fade *
                                   (rear ? tint * 1.13f : base * 1.21f + .09f);
          value += white * (.72f + .14f * c);
          if (id == 4 && x < 325)
            value += on * fade * m.emitter * (.52f + .085f * c);
          value = mix(value, shoulder(value), fade);
          out[y][x][c] = clamp(
              srgb[int(sat(value) * 65535 + .5f)] + grain + .5f, 0.f, 255.f);
        }
      }
    }
  }
  copy_n(out[H - 2][0], W * 3, out[H - 1][0]);
  fwrite(out, 1, sizeof out, stdout);
}
int main(int argc, char **argv) {
  if (argc != 4)
    return 1;
  id = atoi(argv[1]);
  scene = profiles[id - 1];
  rear = id == 3;
  if (fread(plate, 1, (H - 1) * W * 3, stdin) != (H - 1) * W * 3)
    return 1;
  copy_n(plate[H - 2][0], W * 3, plate[H - 1][0]);
  prepare();
  bloom();
  bool loop = argv[2][0] == 'l';
  if (argv[3][0] == 'p') {
    for (int n : {10, 27, 59, 90, 115})
      frame(n + (loop ? 163 : 0), loop);
  } else
    for (int i = 0; i < (loop ? 384 : 156); i++)
      frame(i, loop);
}
