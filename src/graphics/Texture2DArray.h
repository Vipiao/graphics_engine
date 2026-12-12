// Texture2DArray.h
#pragma once

#include <vector>
#include "Texture.h"

/**
 * @brief What a Texture2DArray is made of. Pixels are read at construction only.
 *
 * Layers of one size and format. Each layer repeats on its own, so a shader can
 * pick the layer per vertex and keep its UVs as they were.
 */
struct TextureArraySpec {
    int m_width{0};
    int m_height{0};
    TextureFormat m_format{TextureFormat::RGBA8};
    TextureFilter m_filter{TextureFilter::Linear};
    bool m_generateMipmaps{false};
    // One per layer, tightly packed, row major, bottom row first. Borrowed for
    // the length of the constructor and not retained.
    std::vector<const void*> m_layers;
    // With no m_layers: this many layers set aside empty, their pixels undefined
    // until written with setLevel. There is nothing to generate mipmaps from, so
    // with m_generateMipmaps every level is set aside for the caller to write.
    int m_emptyLayers{0};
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
    int m_width;
    int m_height;
    int m_layerCount;
    int m_levelCount;
    TextureLayout m_layout;
};
