/**
 * @file terrainheightfield.cpp
 * @brief Implementation of TerrainHeightField.
 */

#include "terrainheightfield.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

#include <QImage>
#include <QRandomGenerator>

#include "terrainmodel.h"
#include "terrainstylecatalog.h"

namespace {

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
 * @brief Approximates a Gaussian blur with three separable box passes.
 * @param[in,out] field The field to blur.
 * @param[in] sigma Target Gaussian sigma in pixels.
 */
void boxBlur(Field &field, double sigma, int passes = 2)
{
    const int radius = static_cast<int>(std::lround(sigma * 0.9));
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
 * @brief Directional ridge noise: white noise blurred long-along-x / short-in-y,
 *        rotated once to @p angle, rectified and octave-summed. A fast stand-in
 *        for the MATLAB rotated-kernel convolution.
 */
Field directionalRidge(int n, double sigma0, int octaves, double angle, std::mt19937 &rng)
{
    Field acc(n);
    std::vector<float> line(n);
    for (int oct = 1; oct <= octaves; ++oct) {
        const double sigma = sigma0 / oct;
        Field octave = whiteNoise(n, rng);

        const int rAlong = std::max(1, static_cast<int>(std::lround(sigma * 2.0 * 0.9)));
        const int rPerp = std::max(1, static_cast<int>(std::lround(sigma * 0.9)));
        for (int y = 0; y < n; ++y) {
            for (int x = 0; x < n; ++x) {
                line[x] = octave.at(x, y);
            }
            boxBlurLine(line, rAlong);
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

        octave = rotated(octave, angle);
        const float weight = std::pow(0.5f, oct - 1);
        for (size_t i = 0; i < acc.data.size(); ++i) {
            acc.data[i] += std::fabs(octave.data[i]) * weight;
        }
    }
    const double m = maxAbs(acc) + 1e-8;
    for (float &v : acc.data) {
        v = static_cast<float>(v / m);
    }
    return acc;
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

        Field m = maskField(layers.at(i).mask, n);
        boxBlur(m, sigma);
        for (size_t k = 0; k < sumW.data.size(); ++k) {
            sumW.data[k] += m.data[k];
        }
        maskBlur.push_back(std::move(m));
    }
    for (float &v : sumW.data) {
        v = std::max(v, 1e-6f);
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
    // First ridge angle set on a layer of the given style, in radians.
    auto styleAngle = [&](const char *styleId) {
        for (const TerrainLayer &layer : layers) {
            if (layer.style == QLatin1String(styleId)) {
                return layer.ridgeAngle * M_PI / 180.0;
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
        addStyleNoise(styleWeight("plain"), fbm(n, (80.0 / 24.0) * pxPerCell, 3, rng), 0.50f);
    }
    if (styleUsed("hill")) {
        Field hillN = fbm(n, (120.0 / 24.0) * pxPerCell, 3, rng);
        Field hillDetail = fbm(n, (20.0 / 24.0) * pxPerCell, 2, rng);
        for (size_t k = 0; k < hillN.data.size(); ++k) {
            hillN.data[k] = hillN.data[k] * 2.80f + hillDetail.data[k] * 0.05f;
        }
        addStyleNoise(styleWeight("hill"), hillN, 1.0f);
    }
    if (styleUsed("mountain")) {
        Field mountN(n);
        for (int d = 0; d < 3; ++d) {
            const double a = QRandomGenerator::global()->generateDouble() * M_PI;
            Field r = directionalRidge(n, (50.0 / 24.0) * pxPerCell, 3, a, rng);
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
    if (styleUsed("desert")) {
        Field d = directionalRidge(n, (80.0 / 24.0) * pxPerCell, 3, styleAngle("desert"), rng);
        addStyleNoise(styleWeight("desert"), d, 0.06f);
    }
    if (styleUsed("desert_ridge")) {
        Field d = directionalRidge(n, (50.0 / 24.0) * pxPerCell, 3, styleAngle("desert_ridge"), rng);
        addStyleNoise(styleWeight("desert_ridge"), d, 0.30f);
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
    Field relief(n);
    bool hasRelief = false;
    for (int i = 0; i < numLayers; ++i) {
        for (int j = i + 1; j < numLayers; ++j) {
            const float diff =
                static_cast<float>(std::fabs(layers.at(i).height - layers.at(j).height));
            if (diff < 1e-4f) {
                continue;
            }
            hasRelief = true;
            for (size_t k = 0; k < relief.data.size(); ++k) {
                const float wi = maskBlur[i].data[k] / sumW.data[k];
                const float wj = maskBlur[j].data[k] / sumW.data[k];
                relief.data[k] += wi * wj * diff;
            }
        }
    }
    if (hasRelief) {
        const double m = maxAbs(relief) + 1e-8;
        for (float &v : relief.data) {
            v = static_cast<float>(v / m);
        }
    }

    // Slope-driven ridge noise (only where two layers of different height meet).
    Field slope = slopeMagnitude(baseHeight);
    Field slopeRidge(n);
    if (hasRelief) {
        for (int d = 0; d < 3; ++d) {
            const double a = QRandomGenerator::global()->generateDouble() * M_PI;
            Field r = directionalRidge(n, (50.0 / 24.0) * pxPerCell * 0.8, 3, a, rng);
            for (size_t k = 0; k < slopeRidge.data.size(); ++k) {
                slopeRidge.data[k] += r.data[k];
            }
        }
        const double m = maxAbs(slopeRidge) + 1e-8;
        for (float &v : slopeRidge.data) {
            v = static_cast<float>(v / m);
        }
    }

    const float ridgeStrength = static_cast<float>(std::clamp(params.ridgeStrength, 0.0, 1.0));

    Field finalHeight(n);
    for (size_t k = 0; k < finalHeight.data.size(); ++k) {
        const float suppression = 1.0f - 0.2f * slope.data[k] * slope.data[k];
        const float slopeNoise = slopeRidge.data[k] * slope.data[k] * 0.32f * ridgeStrength
                                 * relief.data[k] * suppression * (1.0f - passBlur.data[k])
                                 * (1.0f - superflat.data[k]);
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
