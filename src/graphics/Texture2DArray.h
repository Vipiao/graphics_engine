// Texture2DArray.h
#pragma once

#include <vector>
#include "Texture.h"

/**
 * @brief What a Texture2DArray is made of. Pixels are read at construction only.
 *
 * Layers of one size and format. Each layer wraps on its own, so a shader can
 * pick the layer per vertex and keep its UVs as they were.
 */
struct TextureArraySpec {
    int m_width{0};
    int m_height{0};
    TextureFormat m_format{TextureFormat::RGBA8};
    TextureWrap m_wrap{TextureWrap::Repeat};
    TextureFilter m_filter{TextureFilter::Linear};
    bool m_generateMipmaps{false};
    // One per layer, tightly packed, row major, bottom row first. Borrowed for
    // the length of the constructor and not retained.
    std::vector<const void*> m_layers;
};

/**
 * @brief A Texture2DArray whose layers are set aside empty, to be written with
 * setLevel, their pixels undefined until then.
 *
 * Everything is set aside up front and for good, so writing a layer never
 * reallocates or moves the rest. With m_mipmapped every level down to 1 by 1 is
 * set aside too; nothing generates them, so each layer's levels are the caller's
 * to write, and writing one layer never touches another.
 */
struct EmptyTextureArraySpec {
    int m_width{0};
    int m_height{0};
    int m_layerCount{0};
    TextureFormat m_format{TextureFormat::RGBA8};
    TextureWrap m_wrap{TextureWrap::Repeat};
    TextureFilter m_filter{TextureFilter::Linear};
    bool m_mipmapped{false};
};

/**
 * @brief One GL 2D array texture, sampled with the layer as the third coordinate.
 *
 * Owned by TextureStore, which is the only thing that makes them.
 *
 * One level of one layer can be written again at any time, touching no other:
 * a picture that changes while running costs only its own upload, never a pass
 * over the whole array. Not for compressed formats, which are uploaded whole.
 */
class Texture2DArray : public Texture {
public:
    explicit Texture2DArray(const TextureArraySpec& spec);
    explicit Texture2DArray(const EmptyTextureArraySpec& spec);

    int getWidth() const { return m_width; }
    int getHeight() const { return m_height; }
    int getLayerCount() const { return m_layerCount; }
    // 1 without mipmaps, else down to a level 1 by 1.
    int getLevelCount() const { return m_levelCount; }

    // Writes one mip level of one layer. Pixels as in TextureArraySpec, at the
    // size of that level: width and height halved per level, at least 1. Borrowed
    // for the length of the call. Leaves every texture binding as it was.
    void setLevel(int layer, int level, const void* pixels);

private:
    // Wrapping and filtering, the texture bound; minification uses the mip levels
    // when there are any.
    void applySampling(TextureWrap wrap, TextureFilter filter);

    int m_width;
    int m_height;
    int m_layerCount;
    int m_levelCount;
    TextureLayout m_layout;
};
