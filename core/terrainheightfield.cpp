/**
 * @file terrainheightfield.cpp
 * @brief Implementation of TerrainHeightField.
 */

#include "terrainheightfield.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <random>
#include <utility>
#include <vector>

#include <QImage>
#include <QRandomGenerator>

#include "terrainmodel.h"
#include "terrainstylecatalog.h"

namespace {

/**
 * @brief Floor for a blurred-mask coverage sum before dividing by it.
 *
 * A weighted average `sum(mask_i * value_i) / sum(mask_i)` is only reliable
 * once the denominator represents genuine coverage; far out in a Gaussian
 * blur's tail, both sides of that ratio are dominated by the box blur's
 * running-sum floating-point error rather than signal, and flooring the
 * denominator at a near-zero epsilon (enough only to avoid a literal
 * division by zero) lets that noise blow up into a multi-level cliff right
 * at the edge of a painted area. Flooring at a value that actually means
 * "meaningful coverage" instead makes the ratio fall smoothly to zero as
 * true coverage does, with no such cliff.
 */
constexpr float kMinMeaningfulWeight = 0.02f;

/** @brief A square single-precision scalar field. */
struct Field
{
    int n = 0;
    std::vector<float> data;

    explicit Field(int size)
        : n(size)
        , data(static_cast<size_t>(size) * size, 0.0f)
    {
    }

    float &at(int x, int y) { return data[static_cast<size_t>(y) * n + x]; }
    float at(int x, int y) const { return data[static_cast<size_t>(y) * n + x]; }
};

int clampi(int v, int lo, int hi)
{
    return std::max(lo, std::min(hi, v));
}

/**
 * @brief Cheap @c e^{-x} for @c x >= 0 via a linearly interpolated table.
 *
 * Used in the per-pixel dune inner loop, where the exact value is not needed —
 * it only shapes procedural noise.
 */
float fastExpNeg(float x)
{
    constexpr int kSize = 256;
    constexpr float kMax = 12.0f;
    static const std::array<float, kSize + 1> table = [] {
        std::array<float, kSize + 1> t{};
        for (int i = 0; i <= kSize; ++i) {
            t[i] = std::exp(-kMax * static_cast<float>(i) / kSize);
        }
        return t;
    }();
    if (x <= 0.0f) {
        return 1.0f;
    }
    if (x >= kMax) {
        return 0.0f;
    }
    const float f = x * (kSize / kMax);
    const int i = static_cast<int>(f);
    const float t = f - i;
    return table[i] * (1.0f - t) + table[i + 1] * t;
}

/**
 * @brief In-place clamp-extended running-mean over one line.
 * @param[in,out] line The samples.
 * @param[in] radius Half window width; a zero radius is a no-op.
 */
void boxBlurLine(std::vector<float> &line, int radius)
{
    if (radius < 1) {
        return;
    }
    const int len = static_cast<int>(line.size());
    std::vector<float> out(len);
    const double inv = 1.0 / (2.0 * radius + 1.0);

    double acc = 0.0;
    for (int i = -radius; i <= radius; ++i) {
        acc += line[clampi(i, 0, len - 1)];
    }
    for (int i = 0; i < len; ++i) {
        out[i] = static_cast<float>(acc * inv);
        acc += line[clampi(i + radius + 1, 0, len - 1)];
        acc -= line[clampi(i - radius, 0, len - 1)];
    }
    line.swap(out);
}

/**
 * @brief Box-blur radius that, applied @p passes times, approximates a Gaussian
 *        of the given sigma.
 *
 * @p passes boxes of full width @c w=2r+1 have variance @c passes*(w^2-1)/12;
 * solving for @c w to match @c sigma^2 keeps the port's blur strength in line
 * with the MATLAB @c imgaussfilt calls.
 */
int boxRadiusForGaussian(double sigma, int passes)
{
    if (sigma <= 0.0 || passes < 1) {
        return 0;
    }
    const double w = std::sqrt(12.0 * sigma * sigma / passes + 1.0);
    return std::max(0, static_cast<int>(std::lround((w - 1.0) / 2.0)));
}

/**
 * @brief Approximates a Gaussian blur with @p passes separable box passes.
 * @param[in,out] field The field to blur.
 * @param[in] sigma Target Gaussian sigma in pixels.
 * @param[in] passes Number of box passes (three is a close Gaussian).
 */
void boxBlur(Field &field, double sigma, int passes = 3)
{
    const int radius = boxRadiusForGaussian(sigma, passes);
    if (radius < 1) {
        return;
    }
    const int n = field.n;
    std::vector<float> line(n);

    for (int pass = 0; pass < passes; ++pass) {
        for (int y = 0; y < n; ++y) {
            for (int x = 0; x < n; ++x) {
                line[x] = field.at(x, y);
            }
            boxBlurLine(line, radius);
            for (int x = 0; x < n; ++x) {
                field.at(x, y) = line[x];
            }
        }
        for (int x = 0; x < n; ++x) {
            for (int y = 0; y < n; ++y) {
                line[y] = field.at(x, y);
            }
            boxBlurLine(line, radius);
            for (int y = 0; y < n; ++y) {
                field.at(x, y) = line[y];
            }
        }
    }
}

/**
 * @brief Standard-normal white noise.
 * @param[in] n Field edge.
 * @param[in,out] rng Generator.
 * @return The noise field.
 */
Field whiteNoise(int n, std::mt19937 &rng)
{
    Field f(n);
    std::normal_distribution<float> dist(0.0f, 1.0f);
    for (float &v : f.data) {
        v = dist(rng);
    }
    return f;
}

double maxAbs(const Field &f)
{
    double m = 0.0;
    for (float v : f.data) {
        m = std::max(m, static_cast<double>(std::fabs(v)));
    }
    return m;
}

/**
 * @brief Fractal Brownian noise, blurred white-noise octaves, normalised to [-1, 1].
 */
Field fbm(int n, double sigma0, int octaves, std::mt19937 &rng)
{
    Field acc(n);
    for (int oct = 1; oct <= octaves; ++oct) {
        Field octave = whiteNoise(n, rng);
        boxBlur(octave, std::max(1.0, sigma0 / oct));
        const float weight = std::pow(0.5f, oct - 1);
        for (size_t i = 0; i < acc.data.size(); ++i) {
            acc.data[i] += octave.data[i] * weight;
        }
    }
    const double m = maxAbs(acc) + 1e-8;
    for (float &v : acc.data) {
        v = static_cast<float>(v / m);
    }
    return acc;
}

/** @brief Bilinear sample of @p f at (x, y), edge-clamped. */
float sampleBilinear(const Field &f, float x, float y)
{
    const int x0 = clampi(static_cast<int>(std::floor(x)), 0, f.n - 1);
    const int y0 = clampi(static_cast<int>(std::floor(y)), 0, f.n - 1);
    const int x1 = std::min(x0 + 1, f.n - 1);
    const int y1 = std::min(y0 + 1, f.n - 1);
    const float fx = std::clamp(x - x0, 0.0f, 1.0f);
    const float fy = std::clamp(y - y0, 0.0f, 1.0f);
    const float top = f.at(x0, y0) * (1.0f - fx) + f.at(x1, y0) * fx;
    const float bot = f.at(x0, y1) * (1.0f - fx) + f.at(x1, y1) * fx;
    return top * (1.0f - fy) + bot * fy;
}

/** @brief Bilinear resize of a (square) field to a new resolution. */
Field resizeField(const Field &src, int newN)
{
    if (src.n == newN) {
        return src;
    }
    Field out(newN);
    const float scale = static_cast<float>(src.n - 1) / static_cast<float>(std::max(1, newN - 1));
    for (int y = 0; y < newN; ++y) {
        for (int x = 0; x < newN; ++x) {
            out.at(x, y) = sampleBilinear(src, x * scale, y * scale);
        }
    }
    return out;
}

/**
 * @brief Rotates a field about its centre by @p angle (nearest sample, edge
 *        clamped). Nearest is enough — the input is noise and it is blurred
 *        again afterwards.
 */
Field rotated(const Field &src, double angle)
{
    Field out(src.n);
    const float c = static_cast<float>(std::cos(angle));
    const float s = static_cast<float>(std::sin(angle));
    const float half = (src.n - 1) * 0.5f;
    for (int y = 0; y < src.n; ++y) {
        const float dy = y - half;
        for (int x = 0; x < src.n; ++x) {
            const float dx = x - half;
            int sx = static_cast<int>(half + dx * c - dy * s + 0.5f);
            int sy = static_cast<int>(half + dx * s + dy * c + 0.5f);
            sx = clampi(sx, 0, src.n - 1);
            sy = clampi(sy, 0, src.n - 1);
            out.at(x, y) = src.at(sx, sy);
        }
    }
    return out;
}

/**
 * @brief Directional ridge noise — a port of the MATLAB
 *        @c generateDirectionalRidgeNoise.
 *
 * Per octave: white noise smoothed by an anisotropic Gaussian (sigma @c 2*sigma
 * along the crest, @c sigma across it) oriented at @p angle, summed with halving
 * weights. The summed field is then domain-warped by a low-frequency
 * displacement of amplitude @p warpAmp and finally rectified with @c abs().
 *
 * @param[in] n Field edge.
 * @param[in] sigma0 First-octave cross-crest sigma, in pixels.
 * @param[in] warpAmp Domain-warp amplitude in pixels (0 disables the warp).
 * @param[in] octaves Octave count.
 * @param[in] angle Crest direction, in radians.
 * @param[in,out] rng Generator.
 * @return The ridge field, normalised to a peak of 1.
 */
Field directionalRidge(int n, double sigma0, double warpAmp, int octaves, double angle,
                       std::mt19937 &rng)
{
    // Sum the octaves axis-aligned (crest along x), then rotate the sum once —
    // rotation is linear, so this matches rotating each octave separately.
    Field acc(n);
    std::vector<float> line(n);
    for (int oct = 1; oct <= octaves; ++oct) {
        const double sigma = sigma0 / oct;

        Field octave = whiteNoise(n, rng);
        const int rAlong = boxRadiusForGaussian(sigma * 2.0, 3);
        const int rPerp = boxRadiusForGaussian(sigma, 3);
        for (int pass = 0; pass < 3; ++pass) {
            for (int y = 0; y < n; ++y) {
                for (int x = 0; x < n; ++x) {
                    line[x] = octave.at(x, y);
                }
                boxBlurLine(line, rAlong);
                for (int x = 0; x < n; ++x) {
                    octave.at(x, y) = line[x];
                }
            }
            for (int x = 0; x < n; ++x) {
                for (int y = 0; y < n; ++y) {
                    line[y] = octave.at(x, y);
                }
                boxBlurLine(line, rPerp);
                for (int y = 0; y < n; ++y) {
                    octave.at(x, y) = line[y];
                }
            }
        }

        const float weight = std::pow(0.5f, oct - 1);
        for (size_t i = 0; i < acc.data.size(); ++i) {
            acc.data[i] += octave.data[i] * weight;
        }
    }
    acc = rotated(acc, angle);

    if (warpAmp > 0.0) {
        Field dispX = whiteNoise(n, rng);
        Field dispY = whiteNoise(n, rng);
        boxBlur(dispX, sigma0 / 2.0);
        boxBlur(dispY, sigma0 / 2.0);
        const double dm = std::max({ maxAbs(dispX), maxAbs(dispY), 1e-8 });
        Field warped(n);
        for (int y = 0; y < n; ++y) {
            for (int x = 0; x < n; ++x) {
                const float sx = x + static_cast<float>(dispX.at(x, y) / dm * warpAmp);
                const float sy = y + static_cast<float>(dispY.at(x, y) / dm * warpAmp);
                warped.at(x, y) = sampleBilinear(acc, sx, sy);
            }
        }
        acc.data.swap(warped.data);
    }

    for (float &v : acc.data) {
        v = std::fabs(v);
    }
    const double m = maxAbs(acc) + 1e-8;
    for (float &v : acc.data) {
        v = static_cast<float>(v / m);
    }
    return acc;
}

/**
 * @brief Bridson Poisson-disc sampling — a port of the MATLAB @c poissonDisk.
 * @param[in] n Square domain edge, in pixels.
 * @param[in] radius Minimum spacing between samples, in pixels.
 * @param[in,out] rng Generator.
 * @return The sample points.
 */
std::vector<std::pair<float, float>> poissonDisk(int n, double radius, std::mt19937 &rng)
{
    std::vector<std::pair<float, float>> pts;
    if (radius < 1.0) {
        return pts;
    }
    std::uniform_real_distribution<float> u01(0.0f, 1.0f);

    const double cellSize = radius / std::sqrt(2.0);
    const int cols = static_cast<int>(std::ceil(n / cellSize)) + 1;
    const int rows = static_cast<int>(std::ceil(n / cellSize)) + 1;
    std::vector<int> grid(static_cast<size_t>(rows) * cols, -1);
    std::vector<int> active;

    auto addPoint = [&](float x, float y) {
        const int idx = static_cast<int>(pts.size());
        pts.emplace_back(x, y);
        active.push_back(idx);
        const int col = static_cast<int>(x / cellSize);
        const int row = static_cast<int>(y / cellSize);
        grid[static_cast<size_t>(row) * cols + col] = idx;
    };

    addPoint(u01(rng) * n, u01(rng) * n);

    const int maxAttempts = 30;
    while (!active.empty()) {
        const int ai = static_cast<int>(u01(rng) * active.size()) % static_cast<int>(active.size());
        const auto [px, py] = pts[active[ai]];
        bool found = false;
        for (int attempt = 0; attempt < maxAttempts && !found; ++attempt) {
            const double a = 2.0 * M_PI * u01(rng);
            const double rr = radius * (1.0 + u01(rng));
            const float nx = px + static_cast<float>(rr * std::cos(a));
            const float ny = py + static_cast<float>(rr * std::sin(a));
            if (nx < 0.0f || nx >= n || ny < 0.0f || ny >= n) {
                continue;
            }
            const int col = static_cast<int>(nx / cellSize);
            const int row = static_cast<int>(ny / cellSize);
            bool ok = true;
            for (int i = std::max(0, row - 2); i <= std::min(rows - 1, row + 2) && ok; ++i) {
                for (int j = std::max(0, col - 2); j <= std::min(cols - 1, col + 2) && ok; ++j) {
                    const int other = grid[static_cast<size_t>(i) * cols + j];
                    if (other >= 0) {
                        const float dx = nx - pts[other].first;
                        const float dy = ny - pts[other].second;
                        if (std::sqrt(dx * dx + dy * dy) < radius) {
                            ok = false;
                        }
                    }
                }
            }
            if (ok) {
                addPoint(nx, ny);
                found = true;
            }
        }
        if (!found) {
            active.erase(active.begin() + ai);
        }
    }
    return pts;
}

/**
 * @brief Scattered elongated dune crests — a port of the MATLAB
 *        @c generateDesertRidgeNoise.
 *
 * Poisson-disc scattered crests, each an elongated sine-warped ridge with a
 * Gaussian length falloff and an asymmetric width profile, accumulated and then
 * soft-clipped to @p amplitude.
 *
 * @param[in] n Field edge.
 * @param[in] minDist Minimum crest spacing, in pixels.
 * @param[in] maxPoints Hard cap on the number of crests.
 * @param[in] minLen,maxLen Crest length range, in pixels.
 * @param[in] minWid,maxWid Crest width range, in pixels.
 * @param[in] amplitude Peak crest height (0..1 terrain units).
 * @param[in] baseAngleDeg Nominal crest direction, in degrees.
 * @param[in] angleDeviationDeg Per-crest random angle spread, in degrees.
 * @param[in,out] rng Generator.
 * @return The dune field, values within [-amplitude, amplitude].
 */
Field desertRidgeNoise(int n, double minDist, int maxPoints, double minLen, double maxLen,
                       double minWid, double maxWid, float amplitude, double baseAngleDeg,
                       double angleDeviationDeg, std::mt19937 &rng)
{
    Field noise(n);
    if (amplitude <= 0.0f) {
        return noise;
    }

    std::vector<std::pair<float, float>> points = poissonDisk(n, minDist, rng);
    if (static_cast<int>(points.size()) > maxPoints && maxPoints > 0) {
        std::shuffle(points.begin(), points.end(), rng);
        points.resize(maxPoints);
    }

    std::uniform_real_distribution<float> u01(0.0f, 1.0f);
    const float modAmp = amplitude * 0.35f;

    for (const auto &[cx, cy] : points) {
        const float L = static_cast<float>(minLen + u01(rng) * (maxLen - minLen));
        const float W = static_cast<float>(minWid + u01(rng) * (maxWid - minWid));

        const double angleDev = (u01(rng) * 2.0 - 1.0) * angleDeviationDeg;
        const double angleRad = (baseAngleDeg + angleDev) * M_PI / 180.0;
        const float cosA = static_cast<float>(std::cos(angleRad));
        const float sinA = static_cast<float>(std::sin(angleRad));

        const float lambda = L * (0.6f + 0.4f * u01(rng));
        const float aSin = W * (0.01f + 0.05f * u01(rng));
        const float lambdaMod = L * (0.8f + 0.4f * u01(rng));
        const float phase = u01(rng) * 2.0f * static_cast<float>(M_PI);
        const float baseAmp = amplitude * (0.8f + 0.4f * u01(rng));

        const float invGentle = 1.0f / (W * 0.4f);
        const float invSteep = 1.0f / (W * 0.3f);
        const float invLenVar = 1.0f / (2.0f * (L * 0.5f) * (L * 0.5f));
        const float kTwoPi = 2.0f * static_cast<float>(M_PI);
        const float wLambda = kTwoPi / lambda;
        const float wLambdaMod = kTwoPi / lambdaMod;

        // Only the neighbourhood of the crest contributes meaningfully. The
        // length falloff dies past ~1.7 L; the width past ~4 W.
        const int margin = static_cast<int>(std::ceil(1.7f * L + 4.0f * W)) + 2;
        const int x0 = clampi(static_cast<int>(cx) - margin, 0, n - 1);
        const int x1 = clampi(static_cast<int>(cx) + margin, 0, n - 1);
        const int y0 = clampi(static_cast<int>(cy) - margin, 0, n - 1);
        const int y1 = clampi(static_cast<int>(cy) + margin, 0, n - 1);

        for (int y = y0; y <= y1; ++y) {
            // u and vPerp are affine in x, so step them along the scanline.
            float u = (x0 - cx) * cosA + (y - cy) * sinA;
            float vPerp = -(x0 - cx) * sinA + (y - cy) * cosA;
            for (int x = x0; x <= x1; ++x, u += cosA, vPerp -= sinA) {
                const float vCenter = aSin * std::sin(wLambda * u);
                const float vCurved = vPerp - vCenter;

                const float widthProfile = vCurved >= 0.0f ? fastExpNeg(vCurved * invGentle)
                                                           : fastExpNeg(-vCurved * invSteep);
                const float lengthProfile = fastExpNeg(u * u * invLenVar);
                if (widthProfile * lengthProfile < 1e-4f) {
                    continue;
                }
                const float heightMap = baseAmp + modAmp * std::cos(wLambdaMod * u + phase);

                noise.at(x, y) += heightMap * widthProfile * lengthProfile;
            }
        }
    }

    for (float &v : noise.data) {
        v = amplitude * std::tanh(v / amplitude);
    }
    return noise;
}

/**
 * @brief Resamples a grayscale mask to an n x n field in [0, 1].
 */
Field maskField(const QImage &mask, int n)
{
    const QImage scaled = mask.scaled(n, n, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                              .convertToFormat(QImage::Format_Grayscale8);
    Field f(n);
    for (int y = 0; y < n; ++y) {
        const uchar *row = scaled.constScanLine(y);
        for (int x = 0; x < n; ++x) {
            f.at(x, y) = row[x] / 255.0f;
        }
    }
    return f;
}

/**
 * @brief Warps each layer's coverage mask along a low-frequency displacement
 *        field before the main blur — a port of MATLAB's @c borderNoise step.
 *
 * The displacement is strongest where two differently-tall layers meet (a
 * quick low-res relief estimate gates it), so a razor-straight brushed edge
 * on a plain becomes an organic, wiggly coastline where it actually forms a
 * boundary, while an isolated layer's edge is left alone.
 *
 * @param[in] layers The terrain layers (masks read at their native
 *            TerrainModel::kMinimapSize resolution).
 * @param[in] enabled When false, the raw masks are returned unchanged.
 * @param[in,out] rng Generator.
 * @return One mask per layer, at TerrainModel::kMinimapSize.
 */
std::vector<Field> wavyBorderMasks(const QVector<TerrainLayer> &layers, bool enabled,
                                   std::mt19937 &rng)
{
    const int kMini = TerrainModel::kMinimapSize;
    const int numLayers = layers.size();

    std::vector<Field> raw;
    raw.reserve(numLayers);
    for (const TerrainLayer &layer : layers) {
        raw.push_back(maskField(layer.mask, kMini));
    }
    if (!enabled) {
        return raw;
    }

    bool anyDiff = false;
    for (int i = 0; i < numLayers && !anyDiff; ++i) {
        for (int j = i + 1; j < numLayers; ++j) {
            if (std::fabs(layers.at(i).height - layers.at(j).height) > 1e-4) {
                anyDiff = true;
                break;
            }
        }
    }
    if (!anyDiff) {
        return raw;
    }

    std::vector<Field> blurredPre = raw;
    for (Field &f : blurredPre) {
        boxBlur(f, 5.0);
    }
    Field sumWPre(kMini);
    for (const Field &f : blurredPre) {
        for (size_t k = 0; k < sumWPre.data.size(); ++k) {
            sumWPre.data[k] += f.data[k];
        }
    }
    for (float &v : sumWPre.data) {
        // A floor near zero (rather than a genuinely "meaningful coverage"
        // floor) lets the box blur's running-sum floating-point noise in the
        // far tail of a mask dominate the ratio below — see the identical fix
        // on the main sumW for the full story.
        v = std::max(v, kMinMeaningfulWeight);
    }

    Field reliefPre(kMini);
    for (int i = 0; i < numLayers; ++i) {
        for (int j = i + 1; j < numLayers; ++j) {
            const float diff =
                static_cast<float>(std::fabs(layers.at(i).height - layers.at(j).height));
            if (diff < 1e-4f) {
                continue;
            }
            for (size_t k = 0; k < reliefPre.data.size(); ++k) {
                const float wi = blurredPre[i].data[k] / sumWPre.data[k];
                const float wj = blurredPre[j].data[k] / sumWPre.data[k];
                reliefPre.data[k] += wi * wj * diff;
            }
        }
    }
    const double reliefMax = maxAbs(reliefPre) + 1e-8;
    for (float &v : reliefPre.data) {
        v = static_cast<float>(v / reliefMax);
    }

    const Field noiseX = fbm(kMini, 10.0, 3, rng);
    const Field noiseY = fbm(kMini, 10.0, 3, rng);
    constexpr float kWarpScale = 35.0f;

    std::vector<Field> warped;
    warped.reserve(numLayers);
    for (int i = 0; i < numLayers; ++i) {
        Field out(kMini);
        for (int y = 0; y < kMini; ++y) {
            for (int x = 0; x < kMini; ++x) {
                const float dx = noiseX.at(x, y) * reliefPre.at(x, y) * kWarpScale;
                const float dy = noiseY.at(x, y) * reliefPre.at(x, y) * kWarpScale;
                const float sx = std::clamp(x + dx, 0.0f, static_cast<float>(kMini - 1));
                const float sy = std::clamp(y + dy, 0.0f, static_cast<float>(kMini - 1));
                out.at(x, y) = sampleBilinear(raw[i], sx, sy) > 0.5f ? 1.0f : 0.0f;
            }
        }
        warped.push_back(std::move(out));
    }
    return warped;
}

/**
 * @brief Normalised gradient magnitude of @p h.
 */
Field slopeMagnitude(const Field &h)
{
    Field s(h.n);
    for (int y = 0; y < h.n; ++y) {
        for (int x = 0; x < h.n; ++x) {
            const float gx = h.at(std::min(x + 1, h.n - 1), y) - h.at(std::max(x - 1, 0), y);
            const float gy = h.at(x, std::min(y + 1, h.n - 1)) - h.at(x, std::max(y - 1, 0));
            s.at(x, y) = std::sqrt(gx * gx + gy * gy);
        }
    }
    const double m = maxAbs(s) + 1e-8;
    for (float &v : s.data) {
        v = static_cast<float>(v / m);
    }
    return s;
}

}  // namespace

namespace TerrainHeightField {

int rasterSizeFor(int mapSize)
{
    const int size = static_cast<int>(std::lround(256.0 * (mapSize / 16.0 + 2.0)));
    return std::min(4096, std::max(64, size));
}

QImage generate(const TerrainModel &terrain, int mapSize)
{
    const int outSize = rasterSizeFor(mapSize);

    // The noise pipeline runs at a capped working resolution — the box-blur
    // ridges and rotations are O(n^2) per octave, so a 4096 raster would be
    // needlessly slow. The heightfield is upscaled to the export size at the end.
    const int n = std::min(outSize, 512);
    const double pxPerCell = static_cast<double>(n) / std::max(1, mapSize);
    const TerrainGenerationParams &params = terrain.params();

    // The user tunes baseSigma against the full export raster; rescale it to the
    // working resolution so the result does not depend on the map size.
    const double resScale = static_cast<double>(n) / outSize;
    const double baseSigmaPx = std::max(1.0, params.baseSigma * resScale);

    std::mt19937 rng(QRandomGenerator::global()->generate());

    const QVector<TerrainLayer> &layers = terrain.layers();
    const int numLayers = layers.size();

    // Wavy borders (optional): warp the masks at their native resolution
    // before anything else touches them.
    const std::vector<Field> mask256 = wavyBorderMasks(layers, params.wavyBorders, rng);

    // Blur each layer's coverage mask; combine into a weight sum and base height.
    std::vector<Field> maskBlur;
    maskBlur.reserve(numLayers);
    Field sumW(n);
    for (int i = 0; i < numLayers; ++i) {
        double maxDiff = 0.0;
        for (int j = 0; j < numLayers; ++j) {
            if (j != i) {
                maxDiff = std::max(maxDiff, std::fabs(layers.at(i).height - layers.at(j).height));
            }
        }
        const double sigma =
            layers.at(i).autoSigma
                ? std::max(2.0, baseSigmaPx
                                    + params.slopeExpansionK * std::pow(maxDiff, 1.5) * 100.0
                                          * resScale)
                : std::max(0.0, layers.at(i).sigma * resScale);

        Field m = resizeField(mask256[i], n);
        boxBlur(m, sigma);
        for (size_t k = 0; k < sumW.data.size(); ++k) {
            sumW.data[k] += m.data[k];
        }
        maskBlur.push_back(std::move(m));
    }
    for (float &v : sumW.data) {
        v = std::max(v, kMinMeaningfulWeight);
    }

    Field baseHeight(n);
    Field superflat(n);
    for (int i = 0; i < numLayers; ++i) {
        const float h = static_cast<float>(layers.at(i).height);
        const bool isSuperflat = layers.at(i).style == QLatin1String("superflat");
        for (size_t k = 0; k < baseHeight.data.size(); ++k) {
            const float w = maskBlur[i].data[k] / sumW.data[k];
            baseHeight.data[k] += maskBlur[i].data[k] * h;
            if (isSuperflat) {
                superflat.data[k] = std::min(1.0f, superflat.data[k] + w);
            }
        }
    }
    for (size_t k = 0; k < baseHeight.data.size(); ++k) {
        baseHeight.data[k] /= sumW.data[k];
    }

    if (params.globalNoise) {
        Field g = fbm(n, 12.0 * pxPerCell, 3, rng);
        for (size_t k = 0; k < baseHeight.data.size(); ++k) {
            baseHeight.data[k] =
                std::clamp(baseHeight.data[k] + g.data[k] * 0.1f, 0.0f, 1.0f);
        }
    }

    // Which styles are actually in use — noise for absent styles is skipped.
    auto styleUsed = [&](const char *styleId) {
        for (const TerrainLayer &layer : layers) {
            if (layer.style == QLatin1String(styleId)) {
                return true;
            }
        }
        return false;
    };
    // Per-style coverage weight (blurred mask fraction), only for a used style.
    auto styleWeight = [&](const char *styleId) {
        Field w(n);
        for (int i = 0; i < numLayers; ++i) {
            if (layers.at(i).style == QLatin1String(styleId)) {
                for (size_t k = 0; k < w.data.size(); ++k) {
                    w.data[k] += maskBlur[i].data[k] / sumW.data[k];
                }
            }
        }
        return w;
    };
    // First ridge angle set on a layer of the given style, in degrees.
    auto styleAngleDeg = [&](const char *styleId) {
        for (const TerrainLayer &layer : layers) {
            if (layer.style == QLatin1String(styleId)) {
                return layer.ridgeAngle;
            }
        }
        return 0.0;
    };

    Field styleNoise(n);
    auto addStyleNoise = [&](const Field &weight, const Field &noise, float scale) {
        for (size_t k = 0; k < styleNoise.data.size(); ++k) {
            styleNoise.data[k] += noise.data[k] * scale * weight.data[k];
        }
    };

    if (styleUsed("plain")) {
        // MATLAB uses 0.50 here, but that makes "plain" roll more than a plain
        // should (it is 25x the volcanic weight and 4x the mountain weight).
        addStyleNoise(styleWeight("plain"), fbm(n, (80.0 / 24.0) * pxPerCell, 3, rng), 0.10f);
    }
    if (styleUsed("hill")) {
        Field hillN = fbm(n, (120.0 / 24.0) * pxPerCell, 3, rng);
        Field hillDetail = fbm(n, (20.0 / 24.0) * pxPerCell, 2, rng);
        for (size_t k = 0; k < hillN.data.size(); ++k) {
            hillN.data[k] = hillN.data[k] * 2.80f + hillDetail.data[k] * 0.05f;
        }
        addStyleNoise(styleWeight("hill"), hillN, 1.0f);
    }
    const double ridgeSigma = (50.0 / 24.0) * pxPerCell;
    const double ridgeWarp = (10.0 / 24.0) * pxPerCell;

    if (styleUsed("mountain")) {
        Field mountN(n);
        for (int d = 0; d < 5; ++d) {
            const double a = QRandomGenerator::global()->generateDouble() * M_PI;
            Field r = directionalRidge(n, ridgeSigma, ridgeWarp, 4, a, rng);
            for (size_t k = 0; k < mountN.data.size(); ++k) {
                mountN.data[k] += r.data[k];
            }
        }
        const double m = maxAbs(mountN) + 1e-8;
        for (float &v : mountN.data) {
            v = static_cast<float>(v / m);
        }
        addStyleNoise(styleWeight("mountain"), mountN, 0.12f);
    }
    if (styleUsed("basin")) {
        addStyleNoise(styleWeight("basin"), fbm(n, (70.0 / 24.0) * pxPerCell, 3, rng), -0.12f);
    }
    if (styleUsed("volcanic")) {
        addStyleNoise(styleWeight("volcanic"), fbm(n, (30.0 / 24.0) * pxPerCell, 3, rng), 0.02f);
    }
    // Desert dunes: crest length/width are in game cells (10-16 x 5-8), spacing
    // 4 cells (desert) / 8 cells (desert_ridge), point counts scaled by area.
    const int desertMaxPoints = std::max(1, static_cast<int>(std::lround(
                                                std::pow(mapSize / 64.0, 2.0) * 60.0)));
    const int ridgeMaxPoints = std::max(1, static_cast<int>(std::lround(
                                               std::pow(mapSize / 64.0, 2.0) * 30.0)));
    if (styleUsed("desert")) {
        Field d = desertRidgeNoise(n, 4.0 * pxPerCell, desertMaxPoints, 10.0 * pxPerCell,
                                   16.0 * pxPerCell, 5.0 * pxPerCell, 8.0 * pxPerCell, 0.06f,
                                   styleAngleDeg("desert"), 5.0, rng);
        addStyleNoise(styleWeight("desert"), d, 1.0f);
    }
    if (styleUsed("desert_ridge")) {
        Field d = desertRidgeNoise(n, 8.0 * pxPerCell, ridgeMaxPoints, 10.0 * pxPerCell,
                                   16.0 * pxPerCell, 5.0 * pxPerCell, 8.0 * pxPerCell, 0.30f,
                                   styleAngleDeg("desert_ridge"), 3.0, rng);
        addStyleNoise(styleWeight("desert_ridge"), d, 1.0f);
    }
    for (size_t k = 0; k < styleNoise.data.size(); ++k) {
        styleNoise.data[k] *= (1.0f - superflat.data[k]);
    }

    // Passage mask, blurred.
    Field passBlur = maskField(terrain.passMask(), n);
    boxBlur(passBlur, baseSigmaPx);
    for (float &v : passBlur.data) {
        v = std::min(1.0f, v);
    }

    // Relief: pairwise weighted height contrast between differing layers.
    // Alongside it, accumulate a relief-weighted "which of the pair is
    // taller" signal (ceilingRaw) using the exact same wi*wj*diff weights —
    // it is a ratio of two sums with no threshold of its own, so it stays
    // defined and continuous everywhere relief is nonzero, and naturally
    // fades together with relief at the edges of a boundary's influence
    // instead of snapping to a fallback. (A hard "does this layer's weight
    // exceed X%" cutoff here previously produced a real, if small, step in
    // the ridge ceiling — and hence in the final height — right at that
    // threshold, wherever a fading layer's contribution was still nonzero
    // past the cutoff.)
    Field relief(n);
    Field ceilingRaw(n);
    bool hasRelief = false;
    for (int i = 0; i < numLayers; ++i) {
        for (int j = i + 1; j < numLayers; ++j) {
            const float hi = static_cast<float>(layers.at(i).height);
            const float hj = static_cast<float>(layers.at(j).height);
            const float diff = std::fabs(hi - hj);
            if (diff < 1e-4f) {
                continue;
            }
            hasRelief = true;
            const float pairMax = std::max(hi, hj);
            for (size_t k = 0; k < relief.data.size(); ++k) {
                const float wi = maskBlur[i].data[k] / sumW.data[k];
                const float wj = maskBlur[j].data[k] / sumW.data[k];
                const float contribution = wi * wj * diff;
                relief.data[k] += contribution;
                ceilingRaw.data[k] += contribution * pairMax;
            }
        }
    }
    // Ceiling for the boundary ridge: the relief-weighted taller-layer height
    // where any pair of layers actually blends here, baseHeight (a no-op,
    // since slopeNoise is gated to ~0 there anyway) everywhere else.
    Field maxLayerHeight(n);
    for (size_t k = 0; k < maxLayerHeight.data.size(); ++k) {
        maxLayerHeight.data[k] =
            relief.data[k] > 1e-6f ? ceilingRaw.data[k] / relief.data[k] : baseHeight.data[k];
    }
    if (hasRelief) {
        const double m = maxAbs(relief) + 1e-8;
        for (float &v : relief.data) {
            v = static_cast<float>(v / m);
        }
    }

    // Slope-driven ridge noise (only where two layers of different height meet)
    // — this is what makes a boundary between a low and a high layer read as a
    // mountain range rather than a ramp.
    Field slope = slopeMagnitude(baseHeight);
    Field slopeRidge(n);
    if (hasRelief) {
        for (int d = 0; d < 6; ++d) {
            const double a = QRandomGenerator::global()->generateDouble() * M_PI;
            Field r = directionalRidge(n, ridgeSigma * 0.8, ridgeWarp * 0.8, 3, a, rng);
            for (size_t k = 0; k < slopeRidge.data.size(); ++k) {
                slopeRidge.data[k] += r.data[k];
            }
        }
        const double m = maxAbs(slopeRidge) + 1e-8;
        for (float &v : slopeRidge.data) {
            v = static_cast<float>(v / m);
        }
    }

    // Gate the ridge texture to the transition band (relief alone — slope is
    // applied separately below, via suppression), then re-peak it to its own
    // maximum and gamma-lift it. slopeRidge's raw peak is unrelated random
    // noise that can land anywhere in the image, and it is a sparse field
    // (a ridge network is mostly valley, occasionally a crest); gating before
    // normalising — and brightening the result — is what makes an actual layer
    // boundary read as a rugged mountain range along its whole length instead
    // of a smooth ramp with the odd faint fleck.
    Field ridgeBand(n);
    if (hasRelief) {
        for (size_t k = 0; k < ridgeBand.data.size(); ++k) {
            ridgeBand.data[k] = slopeRidge.data[k] * relief.data[k];
        }
        const double m = maxAbs(ridgeBand) + 1e-8;
        for (float &v : ridgeBand.data) {
            v = static_cast<float>(std::pow(std::max(0.0, v / m), 0.45));
        }
    }

    const float ridgeStrength = static_cast<float>(std::clamp(params.ridgeStrength, 0.0, 1.0));

    // A boundary ridge may crest a little above the taller of the two layers
    // it joins, but a transition should still read as climbing INTO the upper
    // layer, not spiking well past it.
    constexpr float kBoundaryOvershoot = 0.10f;

    Field finalHeight(n);
    for (size_t k = 0; k < finalHeight.data.size(); ++k) {
        const float suppression = 1.0f - 0.2f * slope.data[k] * slope.data[k];
        const float rawSlopeNoise = ridgeBand.data[k] * 0.42f * ridgeStrength * suppression
                                    * (1.0f - passBlur.data[k]) * (1.0f - superflat.data[k]);

        const float ceiling =
            std::min(1.0f, maxLayerHeight.data[k] + kBoundaryOvershoot * ridgeStrength);
        const float headroom = std::max(0.0f, ceiling - baseHeight.data[k] - styleNoise.data[k]);

        // Soft-clip toward the headroom instead of hard-clamping to it: a hard
        // clamp flattens the whole crest to one identical value wherever the
        // raw ridge would have exceeded it, reading as a lopped-off mesa. The
        // exponential saturates smoothly — low ridge values pass through
        // nearly unchanged, tall ones ease toward the ceiling without ever
        // quite flattening out, so the peak stays rounded and keeps texture.
        const float slopeNoise = headroom > 1e-4f
                                     ? headroom * (1.0f - std::exp(-rawSlopeNoise / headroom))
                                     : 0.0f;

        finalHeight.data[k] =
            std::clamp(baseHeight.data[k] + styleNoise.data[k] + slopeNoise, 0.0f, 1.0f);
    }
    boxBlur(finalHeight, 0.5);

    QImage out(n, n, QImage::Format_Grayscale8);
    for (int y = 0; y < n; ++y) {
        uchar *row = out.scanLine(y);
        for (int x = 0; x < n; ++x) {
            row[x] = static_cast<uchar>(std::clamp(finalHeight.at(x, y), 0.0f, 1.0f) * 255.0f + 0.5f);
        }
    }
    if (outSize != n) {
        out = out.scaled(outSize, outSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                  .convertToFormat(QImage::Format_Grayscale8);
    }
    return out;
}

}  // namespace TerrainHeightField
