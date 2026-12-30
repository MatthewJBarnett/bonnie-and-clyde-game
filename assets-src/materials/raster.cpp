// Looks straight down (-Z) on triangles and keeps the highest one at every pixel. Used by geo.py, compiled on demand.
#include <cmath>
#include <cstdint>
#include <vector>
#include <algorithm>
extern "C" {
// Vertex normals weighted by face area.
void normals(const float* v, int nv, const int32_t* t, int nt, float* n) {
  for (int i = 0; i < nv * 3; i++) n[i] = 0;
  for (int i = 0; i < nt; i++) { const float *a = v + 3 * t[3*i], *b = v + 3 * t[3*i+1], *c = v + 3 * t[3*i+2]; float e[3], f[3]; for (int k = 0; k < 3; k++) { e[k] = b[k] - a[k]; f[k] = c[k] - a[k]; }
    float m[3] = {e[1]*f[2] - e[2]*f[1], e[2]*f[0] - e[0]*f[2], e[0]*f[1] - e[1]*f[0]}; for (int j = 0; j < 3; j++) for (int k = 0; k < 3; k++) n[3 * t[3*i+j] + k] += m[k]; }
  for (int i = 0; i < nv; i++) { float l = std::sqrt(n[3*i]*n[3*i] + n[3*i+1]*n[3*i+1] + n[3*i+2]*n[3*i+2]) + 1e-20f; for (int k = 0; k < 3; k++) n[3*i+k] /= l; }
}
// One mesh drawn at ni places. M: 3x3 row major and position (12 floats). ox, oy: where in the pixel to look. owner/tri/bu/bv: what won.
void draw(const float* v, int nv, const int32_t* t, int nt, const float* M, int ni, int first, float W, int N, float ox, float oy, float* z, int32_t* owner, int32_t* tri, float* bu, float* bv) {
  std::vector<float> p(nv * 3); float s = N / W;
  for (int q = 0; q < ni; q++) { const float* m = M + 12 * q;
    for (int i = 0; i < nv; i++) { const float* a = v + 3*i; p[3*i] = (m[0]*a[0] + m[1]*a[1] + m[2]*a[2] + m[9]) * s - ox; p[3*i+1] = N - (m[3]*a[0] + m[4]*a[1] + m[5]*a[2] + m[10]) * s - oy; p[3*i+2] = m[6]*a[0] + m[7]*a[1] + m[8]*a[2] + m[11]; }
    for (int i = 0; i < nt; i++) { const float *a = &p[3 * t[3*i]], *b = &p[3 * t[3*i+1]], *c = &p[3 * t[3*i+2]];
      float x0 = std::min({a[0], b[0], c[0]}), x1 = std::max({a[0], b[0], c[0]}), y0 = std::min({a[1], b[1], c[1]}), y1 = std::max({a[1], b[1], c[1]}); if (x1 < 0 || y1 < 0 || x0 > N - 1 || y0 > N - 1) continue;
      int X0 = std::max(0, (int)std::ceil(x0)), X1 = std::min(N - 1, (int)std::floor(x1)), Y0 = std::max(0, (int)std::ceil(y0)), Y1 = std::min(N - 1, (int)std::floor(y1)); if (X0 > X1 || Y0 > Y1) continue;
      double d = (double)(b[0]-a[0])*(c[1]-a[1]) - (double)(c[0]-a[0])*(b[1]-a[1]); if (std::fabs(d) < 1e-12) continue; double g = 1 / d; const double e = -1e-6;
      for (int y = Y0; y <= Y1; y++) for (int x = X0; x <= X1; x++) { double u = ((x-a[0])*(c[1]-a[1]) - (c[0]-a[0])*(y-a[1])) * g, w = ((b[0]-a[0])*(y-a[1]) - (x-a[0])*(b[1]-a[1])) * g; if (u < e || w < e || u + w > 1 - e) continue;
        float h = (float)(a[2] + u*(b[2]-a[2]) + w*(c[2]-a[2])); size_t k = (size_t)y * N + x; if (h > z[k]) { z[k] = h; owner[k] = first + q; tri[k] = i; bu[k] = (float)u; bv[k] = (float)w; } } } }
}
// Looks up a per-vertex value (nc numbers) at the winning point of every pixel that belongs to instances first..first+ni of this mesh. R: turns directions (null = leave).
void fetch(const float* a, int nc, const int32_t* t, const float* M, int ni, int first, size_t n, const int32_t* owner, const int32_t* tri, const float* bu, const float* bv, int turn, float* out, int add) {
  for (size_t k = 0; k < n; k++) { int q = owner[k] - first; if (q < 0 || q >= ni) continue; const int32_t* f = t + 3 * (size_t)tri[k]; float u = bu[k], w = bv[k], r[4];
    for (int c = 0; c < nc; c++) r[c] = a[nc*f[0]+c] * (1-u-w) + a[nc*f[1]+c] * u + a[nc*f[2]+c] * w;
    if (turn) { const float* m = M + 12 * q; float s[3], l = 0; for (int c = 0; c < 3; c++) { s[c] = m[3*c]*r[0] + m[3*c+1]*r[1] + m[3*c+2]*r[2]; l += s[c]*s[c]; } l = 1 / (std::sqrt(l) + 1e-20f); if (s[2] < 0) l = -l; for (int c = 0; c < 3; c++) r[c] = s[c] * l; }
    for (int c = 0; c < nc; c++) if (add) out[nc*k+c] += r[c]; else out[nc*k+c] = r[c]; }
}
}
