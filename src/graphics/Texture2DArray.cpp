// Texture2DArray.cpp
#include "Texture2DArray.h"
#include <algorithm>
#include <stdexcept>

namespace {

// Levels from full size down to 1 by 1, the larger side halving each time.
int fullLevelCount(int width, int height) {
    int levels{1};
    for (int size{std::max(width, height)}; size > 1; size /= 2) ++levels;
    return levels;
}

}  // namespace

Texture2DArray::Texture2DArray(const TextureArraySpec& spec)
    : Texture{GL_TEXTURE_2D_ARRAY},
      m_width{spec.m_width},
      m_height{spec.m_height},
      m_layerCount{spec.m_layers.empty() ? spec.m_emptyLayers
                                         : static_cast<int>(spec.m_layers.size())},
      m_levelCount{spec.m_generateMipmaps ? fullLevelCount(spec.m_width, spec.m_height) : 1},
      m_layout{textureLayout(spec.m_format)} {
    if (spec.m_width <= 0 || spec.m_height <= 0) {
        throw std::runtime_error("Texture2DArray: width and height must be positive");
    }
    if (!spec.m_layers.empty() && spec.m_emptyLayers != 0) {
        throw std::runtime_error("Texture2DArray: either layers of pixels or empty layers");
    }
    if (m_layerCount <= 0) {
        throw std::runtime_error("Texture2DArray: no layers to upload");
    }
    for (const void* layer : spec.m_layers) {
        if (!layer) throw std::runtime_error("Texture2DArray: a layer has no pixels to upload");
    }

    const TextureLayout& layout{m_layout};
    const GLint filter{spec.m_filter == TextureFilter::Linear ? GL_LINEAR : GL_NEAREST};
    const GLsizei layerCount{static_cast<GLsizei>(m_layerCount)};

    glGenTextures(1, &m_id);
    glBindTexture(GL_TEXTURE_2D_ARRAY, m_id);

    if (spec.m_layers.empty()) {
        // Every level of every layer set aside at once and for good, so writing
        // one later never reallocates or moves the rest.
        glTexStorage3D(GL_TEXTURE_2D_ARRAY, m_levelCount, layout.m_internalFormat,
                       spec.m_width, spec.m_height, layerCount);
    } else {
        // Rows are packed with no padding, which the default alignment of 4 would
        // mis-read for any format whose row length is not a multiple of it.
        GLint previousAlignment{4};
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &previousAlignment);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, static_cast<GLint>(layout.m_internalFormat),
                     spec.m_width, spec.m_height, layerCount, 0, layout.m_pixelFormat,
                     layout.m_pixelType, nullptr);
        for (GLsizei layer{0}; layer < layerCount; ++layer) {
            glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, layer, spec.m_width, spec.m_height,
                            1, layout.m_pixelFormat, layout.m_pixelType, spec.m_layers[layer]);
        }

        glPixelStorei(GL_UNPACK_ALIGNMENT, previousAlignment);
    }

    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, filter);

    if (spec.m_generateMipmaps) {
        // empty layers have nothing to generate from; their levels are written later
        if (!spec.m_layers.empty()) glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER,
                        spec.m_filter == TextureFilter::Linear
                            ? GL_LINEAR_MIPMAP_LINEAR
                            : GL_NEAREST_MIPMAP_NEAREST);
    } else {
        // Without this the default minification filter expects mip levels that
        // were never uploaded, and the texture samples as black.
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, filter);
    }

    glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
}

void Texture2DArray::setLevel(int layer, int level, const void* pixels) {
    if (layer < 0 || layer >= m_layerCount) {
        throw std::out_of_range("Texture2DArray: no such layer");
    }
    if (level < 0 || level >= m_levelCount) {
        throw std::out_of_range("Texture2DArray: no such mip level");
    }
    if (!pixels) throw std::runtime_error("Texture2DArray: no pixels to upload");

    const GLsizei width{std::max(1, m_width >> level)};
    const GLsizei height{std::max(1, m_height >> level)};

    // Rows are packed with no padding, as at construction.
    GLint previousAlignment{4};
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &previousAlignment);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    // Whatever was bound is bound again after, so TextureStore's record of what
    // is bound to each unit stays true.
    GLint previousTexture{0};
    glGetIntegerv(GL_TEXTURE_BINDING_2D_ARRAY, &previousTexture);
    glBindTexture(GL_TEXTURE_2D_ARRAY, m_id);
    glTexSubImage3D(GL_TEXTURE_2D_ARRAY, level, 0, 0, layer, width, height, 1,
                    m_layout.m_pixelFormat, m_layout.m_pixelType, pixels);
    glBindTexture(GL_TEXTURE_2D_ARRAY, static_cast<GLuint>(previousTexture));

    glPixelStorei(GL_UNPACK_ALIGNMENT, previousAlignment);
}
