#include "Texture.h"
#include "stb_image.h"
#include "glad/glad.h"
#include "Utils.h"
#include <algorithm>
#include <iostream>


bool Texture::IsNullData() {
    if (dataPtrUInt == nullptr
        && dataPtrFloat == nullptr) {
        return true;
        }
    return false;
}


void Texture::FreeData()
{
    if (dataPtrUInt != nullptr) {
        delete[] dataPtrUInt;
    }
    if (dataPtrFloat != nullptr) {
        delete[] dataPtrFloat;
    }
    dataPtrUInt = nullptr;
    dataPtrFloat = nullptr;

}

u8* Texture::GetBytePixelsPtr() {
    return dataPtrUInt;
}

f32* Texture::GetFloatDataPtr() {
    return dataPtrFloat;
}

void Texture::SetBytePixelsPtr(u8* ptr) {
    dataPtrUInt = ptr;
}

void Texture::SetFloatDataPtr(f32* ptr) {
    dataPtrFloat = ptr;
}

void Texture::SetPixelFormat(i32 format) {
    pixelFormat = format;
}

void Texture::SetChannelCount(i32 count) {
    channels = count;
}


void Texture::SetSize(i32 width, i32 height) {
    this->width = width;
    this->height = height;
}


void Texture::UploadTextureRows(i32 yMin, i32 yMax) {
    i32 deltaY = yMax - yMin + 1;
    if (deltaY <= 0)
        return;
    isUploaded = true;
    i32 startY = TrueMod(yMin, this->height);
    glBindTexture(GL_TEXTURE_2D, graphicsID);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, this->width);

    if (startY + deltaY > this->height) { // split if it overlaps
        i32 firstHalfH = this->height - startY;
        i32 secondHalfH = this->height - firstHalfH;
        switch (pixelFormat) {
            case Texture::TEX_FORMAT_SRGB8_A8: {
                const u8* ptr1 = &dataPtrUInt[(startY * this->width) * channels];
                const u8* ptr2 = &dataPtrUInt[0];
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, startY, width, firstHalfH, GL_RGBA, GL_UNSIGNED_BYTE, ptr1);
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, secondHalfH, GL_RGBA, GL_UNSIGNED_BYTE, ptr2);
                break;
            }
            case Texture::TEX_FORMAT_NORMAL_RGB8: {
                const u8* ptr1 = &dataPtrUInt[(startY * this->width) * channels];
                const u8* ptr2 = &dataPtrUInt[0];
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, startY, width, firstHalfH, GL_RGB, GL_UNSIGNED_BYTE, ptr1);
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, secondHalfH, GL_RGB, GL_UNSIGNED_BYTE, ptr2);
                break;
            }
            case Texture::TEX_FORMAT_R32: {
                const f32* ptr1 = &dataPtrFloat[startY * width];
                const f32* ptr2 = &dataPtrFloat[0];
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, startY, width, firstHalfH, GL_RED, GL_FLOAT, ptr1);
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, secondHalfH, GL_RED, GL_FLOAT, ptr2);
                break;
            }
        }
    } else {

        switch (pixelFormat) {
            case Texture::TEX_FORMAT_SRGB8_A8: {
                const u8* ptr = &dataPtrUInt[(startY * width) * channels];
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, startY, width, deltaY, GL_RGBA, GL_UNSIGNED_BYTE, ptr);
                break;
            }
            case Texture::TEX_FORMAT_NORMAL_RGB8: {
                const u8* ptr = &dataPtrUInt[(startY * width) * channels];
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, startY, width, deltaY, GL_RGB, GL_UNSIGNED_BYTE, ptr);
                break;
            }
            case Texture::TEX_FORMAT_R32: {
                const f32* ptr = &dataPtrFloat[startY * width];
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, startY, width, deltaY, GL_RED, GL_FLOAT, ptr);
                break;
            }
        }
    }
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
}

void Texture::UploadTextureColumns(i32 xMin, i32 xMax) {
    i32 deltaX = xMax - xMin + 1;
    if (deltaX <= 0)
        return;
    isUploaded = true;

    i32 startX = TrueMod(xMin, this->width);
    glBindTexture(GL_TEXTURE_2D, graphicsID);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, this->width);

    if (startX + deltaX > this->width) {
        i32 leftWidth = this->width - startX;
        i32 rightWidth = this->width - leftWidth;

        switch (pixelFormat) {
            case Texture::TEX_FORMAT_SRGB8_A8: {
                const u8* ptr1 = &dataPtrUInt[startX * channels];
                const u8* ptr2 = &dataPtrUInt[0];
                glTexSubImage2D(GL_TEXTURE_2D, 0, startX, 0, leftWidth, height, GL_RGBA, GL_UNSIGNED_BYTE, ptr1);
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, rightWidth, height, GL_RGBA, GL_UNSIGNED_BYTE, ptr2);
                break;
            }
            case Texture::TEX_FORMAT_NORMAL_RGB8: {
                const u8* ptr1 = &dataPtrUInt[startX * channels];
                const u8* ptr2 = &dataPtrUInt[0];
                glTexSubImage2D(GL_TEXTURE_2D, 0, startX, 0, leftWidth, height, GL_RGB, GL_UNSIGNED_BYTE, ptr1);
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, rightWidth, height, GL_RGB, GL_UNSIGNED_BYTE, ptr2);
                break;
            }
            case Texture::TEX_FORMAT_R32: {
                const f32* ptr1 = &dataPtrFloat[startX];
                const f32* ptr2 = &dataPtrFloat[0];
                glTexSubImage2D(GL_TEXTURE_2D, 0, startX, 0, leftWidth, height, GL_RED, GL_FLOAT, ptr1);
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, rightWidth, height, GL_RED, GL_FLOAT, ptr2);
                break;
            }
        }
    } else {
        switch (pixelFormat) {
            case Texture::TEX_FORMAT_SRGB8_A8: {
                const u8* ptr = &dataPtrUInt[startX * channels];
                glTexSubImage2D(GL_TEXTURE_2D, 0, startX, 0, deltaX, height, GL_RGBA, GL_UNSIGNED_BYTE, ptr);
                break;
            }
            case Texture::TEX_FORMAT_NORMAL_RGB8: {
                const u8* ptr = &dataPtrUInt[startX * channels];
                glTexSubImage2D(GL_TEXTURE_2D, 0, startX, 0, deltaX, height, GL_RGB, GL_UNSIGNED_BYTE, ptr);
                break;
            }
            case Texture::TEX_FORMAT_R32: {
                const f32* ptr = &dataPtrFloat[startX];
                glTexSubImage2D(GL_TEXTURE_2D, 0, startX, 0, deltaX, height, GL_RED, GL_FLOAT, ptr);
                break;
            }
        }
    }
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
}



bool Texture::ReuploadTextureToGL(bool freeResource) {

    if (graphicsID == 0) {
        return UploadNewTextureToGL(freeResource);
    }
    isUploaded = true;

    const GLenum srcFormat = (channels == 4) ? GL_RGBA : GL_RGB;

    glBindTexture(GL_TEXTURE_2D, graphicsID);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    switch (pixelFormat) {
        case Texture::TEX_FORMAT_R32:
            glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_RED, GL_FLOAT, dataPtrFloat);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            break;
        case Texture::TEX_FORMAT_SRGB8_A8:
            glPixelStorei(GL_UNPACK_ALIGNMENT, (channels == 4) ? 4 : 1);
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, srcFormat, GL_UNSIGNED_BYTE, dataPtrUInt);

            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, mipMapLimit);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
            glGenerateMipmap(GL_TEXTURE_2D);

            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            break;
        case Texture::TEX_FORMAT_NORMAL_RGB8:
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, srcFormat, GL_UNSIGNED_BYTE, dataPtrUInt);

            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, mipMapLimit);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
            glGenerateMipmap(GL_TEXTURE_2D);

            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            break;
        default:
            std::cerr << "Texture type process error" << std::endl;
            break;
    }
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glBindTexture(GL_TEXTURE_2D, 0);

    if (freeResource) {
        FreeData();
    }
    return true;
}


bool Texture::UploadNewTextureToGL(bool freeResource) {
    if (IsNullData() || width <= 0 || height <= 0) {
        return false;
    }
    isUploaded = true;
    if (graphicsID == 0) {
        glGenTextures(1, &graphicsID);
    }

    glBindTexture(GL_TEXTURE_2D, graphicsID);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);

    const GLenum srcFormat = (channels == 4) ? GL_RGBA : GL_RGB;
    switch (pixelFormat) {
        case Texture::TEX_FORMAT_R32:
            glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, width, height, 0, GL_RED, GL_FLOAT, dataPtrFloat);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            break;

        case Texture::TEX_FORMAT_SRGB8_A8:
            glPixelStorei(GL_UNPACK_ALIGNMENT, (channels == 4) ? 4 : 1);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8, width, height, 0, srcFormat, GL_UNSIGNED_BYTE, dataPtrUInt);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, mipMapLimit);
            glGenerateMipmap(GL_TEXTURE_2D);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            break;

        case Texture::TEX_FORMAT_NORMAL_RGB8:
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            // Linear GL_RGBA8 internal storage works for both 3- and 4-channel source data without sRGB gamma
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, srcFormat, GL_UNSIGNED_BYTE, dataPtrUInt);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, mipMapLimit);
            glGenerateMipmap(GL_TEXTURE_2D);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            break;
    }

    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glBindTexture(GL_TEXTURE_2D, 0);

    if (freeResource) {
        FreeData();
    }
    return true;
}


void Texture::GenerateDefaultWhiteTexture(i32 dim, bool upload) {
    i32 size = dim * dim;
    imax dataSize = size * 4; // 4 channels (RGBA) of 1 byte each
    dataPtrUInt = new u8[dataSize];
    std::memset(dataPtrUInt, 255, dataSize);
    width = dim;
    height = dim;
    SetPixelFormat(Texture::TEX_FORMAT_SRGB8_A8);
    SetChannelCount(4);
    if (upload)
        UploadNewTextureToGL(true);
}

void Texture::GenerateDefaultNormalTexture(i32 dim, i32 channels, bool upload) {
    if (dim < 4) {
        return;
    }
    if (channels < 1) {
        return;
    }
    width = dim;
    height = dim;
    SetPixelFormat(Texture::TEX_FORMAT_NORMAL_RGB8);
    SetChannelCount(channels);
    i32 size = dim * dim;
    imax dataSize = size * channels;
    dataPtrUInt = new u8[dataSize];
    switch (channels) {
        case 2:
            for (size_t i = 0; i < size; i++) {
                dataPtrUInt[i * channels + 0] = 128; // x
                dataPtrUInt[i * channels + 1] = 128; // y
            }
            break;
        case 3:
            for (size_t i = 0; i < size; i++) {
                dataPtrUInt[i * channels + 0] = 128; // x
                dataPtrUInt[i * channels + 1] = 128; // y
                dataPtrUInt[i * channels + 2] = 255; // z
            }
            break;
        case 4:
            for (size_t i = 0; i < size; i++) {
                dataPtrUInt[i * channels+ 0] = 125; // x
                dataPtrUInt[i * channels+ 1] = 125; // y
                dataPtrUInt[i * channels+ 2] = 255; // z
                dataPtrUInt[i * channels+ 3] = 255; // a
            }
            break;
    }
    if (upload)
        UploadNewTextureToGL(true);
}




void Texture::SetSingleChannelFloatData(f32* dataPtr, i32 sizeX, i32 sizeY) {
    SetPixelFormat(Texture::TEX_FORMAT_R32);
    SetSize(sizeX, sizeY);
    SetChannelCount(1);
    SetFloatDataPtr(dataPtr);
    isArray = false;
}

void Texture::SetSingleChannelFloatDataOfFormat(f32* dataPtr, i32 sizeX, i32 sizeY, i32 format) {
    SetPixelFormat(format);
    SetSize(sizeX, sizeY);
    SetChannelCount(1);
    SetFloatDataPtr(dataPtr);
    isArray = false;
    isUploaded = false;
}


void Texture::SetMultiChannelData(u8* data, i32 numOfChannels, i32 sizeX, i32 sizeY) {
    SetPixelFormat(Texture::TEX_FORMAT_SRGB8_A8);
    SetSize(sizeX, sizeY);
    SetChannelCount(numOfChannels);
    SetBytePixelsPtr(data);
    isArray = false;
    isUploaded = false;
}

void Texture::SetMultiChannelDataOfFormat(u8* data, i32 numOfChannels, i32 sizeX, i32 sizeY, i32 format) {
    SetPixelFormat(format);
    SetSize(sizeX, sizeY);
    SetChannelCount(numOfChannels);
    SetBytePixelsPtr(data);
    isArray = false;
    isUploaded = false;
}


void Texture::LoadTextureArray2D(std::vector<Texture>& textures, f32 anisoLevel, bool generateMipmaps) {
    if (textures.empty()) {
        return;
    }
    std::cout << "... ... ... LOADING TEXTURE ARRAY 2D" << std::endl;
    constexpr GLint BASE_MIP_LEVEL = 0;
    constexpr GLint OFFSET_ZERO = 0;
    constexpr GLsizei SINGLE_LAYER_DEPTH = 1;
    constexpr GLint TIGHT_ROW_ALIGNMENT = 1;
    constexpr GLint DEFAULT_ROW_ALIGNMENT = 4;

    auto& firstTex = textures[0];
    this->width = firstTex.width;
    this->height = firstTex.height;
    this->channels = firstTex.channels;
    this->pixelFormat = firstTex.pixelFormat;

    i32 uploadType = GL_UNSIGNED_BYTE;
    i32 internalFormat = GL_SRGB8_ALPHA8;
    GLenum uploadFormat = (this->channels == 3) ? GL_RGB : GL_RGBA;
    bool floatFormat = false;
    switch (firstTex.pixelFormat) {
        case TEX_FORMAT_R32:
            floatFormat = true;
            internalFormat = GL_R32F;
            uploadType = GL_FLOAT;
            uploadFormat = GL_RED;
            break;
        case TEX_FORMAT_NORMAL_RGB8:
            internalFormat = GL_RGBA8;
            break;
        default:
            internalFormat = GL_SRGB8_ALPHA8;
            break;

    }
    const auto maxDim = static_cast<uint32_t>(std::max(width, height));
    const GLsizei mipLevels = generateMipmaps ? std::bit_width(maxDim) : 1; // 1 + floor(log2(maxDim))

    GLuint textureId = 0;
    glCreateTextures(GL_TEXTURE_2D_ARRAY, 1, &textureId);
    glTextureStorage3D( textureId, mipLevels, internalFormat, this->width, this->height, textures.size() );

    i32 layerIdx = 0;
    glPixelStorei(GL_UNPACK_ALIGNMENT, TIGHT_ROW_ALIGNMENT); // disabling padding
    for (auto& texture : textures) {
        const void* pixelPtr = floatFormat ? static_cast<const void*>(texture.dataPtrFloat) : static_cast<const void*>(texture.dataPtrUInt);
        glTextureSubImage3D(textureId, BASE_MIP_LEVEL,
                    OFFSET_ZERO, OFFSET_ZERO, layerIdx++,
                    this->width, this->height, SINGLE_LAYER_DEPTH,
                    uploadFormat, uploadType,
                    pixelPtr
                );
    }
    glPixelStorei(GL_UNPACK_ALIGNMENT, DEFAULT_ROW_ALIGNMENT);

    glTextureParameteri(textureId, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTextureParameteri(textureId, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTextureParameteri(textureId, GL_TEXTURE_MIN_FILTER, generateMipmaps ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTextureParameteri(textureId, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    GLfloat maxAniso = 1.0f;
    glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY, &maxAniso);
    glTextureParameterf(textureId, GL_TEXTURE_MAX_ANISOTROPY, std::clamp(anisoLevel, 1.0f, maxAniso));
    if (generateMipmaps) {
        glGenerateTextureMipmap(textureId);
    }

    this->graphicsID = textureId;
    this->isArray = true;
    this->isUploaded = true;
}

void Texture::CombineTexturesIntoAtlas(std::vector<Texture>& textures, i32 rows) {
    if (textures.empty()) {
        return;
    }

    const Texture& first = textures[0];
    if (first.width <= 0 || first.height <= 0 || first.channels <= 0) {
        std::cerr << "[Texture] CombineTexturesIntoAtlas: invalid source texture dimensions." << std::endl;
        return;
    }

    const i32 tileW = first.width;
    const i32 tileH = first.height;
    const i32 ch = first.channels;
    const i32 format = first.pixelFormat;
    const i32 texCount = static_cast<i32>(textures.size());

    if (rows <= 0) {
        rows = static_cast<i32>(std::ceil(std::sqrt(static_cast<f32>(texCount))));
    }
    const i32 cols = std::max(rows, (texCount + rows - 1) / rows);

    const i32 atlasW = tileW * cols;
    const i32 atlasH = tileH * rows;

    FreeData();

    if (format == Texture::TEX_FORMAT_R32) {
        const size_t totalFloats = static_cast<size_t>(atlasW) * atlasH;
        f32* atlasData = new f32[totalFloats]();
        const size_t rowBytes = static_cast<size_t>(tileW) * sizeof(f32);

        for (i32 i = 0; i < texCount; i++) {
            const Texture& src = textures[i];
            if (src.dataPtrFloat == nullptr || src.width != tileW || src.height != tileH) {
                std::cerr << "[Texture] CombineTexturesIntoAtlas: skipping mismatched float tile " << i << std::endl;
                continue;
            }

            const i32 col = i % cols;
            const i32 row = i / cols;
            const i32 dstStartX = col * tileW;
            const i32 dstStartY = row * tileH;

            for (i32 y = 0; y < tileH; y++) {
                const f32* srcRow = src.dataPtrFloat + static_cast<size_t>(y) * tileW;
                f32* dstRow = atlasData + static_cast<size_t>(dstStartY + y) * atlasW + dstStartX;
                std::memcpy(dstRow, srcRow, rowBytes);
            }
        }

        SetSingleChannelFloatDataOfFormat(atlasData, atlasW, atlasH, format);
        return;
    }


    const size_t totalPixels = static_cast<size_t>(atlasW) * atlasH;
    const size_t totalBytes  = totalPixels * static_cast<size_t>(ch);
    u8* atlasData = new u8[totalBytes];

    // Pre-fill unused atlas cells with neutral flat normals (or black for color maps)
    if (format == Texture::TEX_FORMAT_NORMAL_RGB8) {
        for (size_t p = 0; p < totalPixels; p++) {
            const size_t idx = p * static_cast<size_t>(ch);
            atlasData[idx + 0] = 128;
            if (ch > 1) atlasData[idx + 1] = 128;
            if (ch > 2) atlasData[idx + 2] = 255;
            if (ch > 3) atlasData[idx + 3] = 255;
        }
    } else {
        std::memset(atlasData, 0, totalBytes);
    }

    const size_t rowBytes = static_cast<size_t>(tileW) * static_cast<size_t>(ch);

    for (i32 i = 0; i < texCount; i++) {
        const Texture& src = textures[i];
        if (src.dataPtrUInt == nullptr || src.width != tileW || src.height != tileH || src.channels != ch) {
            std::cerr << "[Texture] CombineTexturesIntoAtlas: skipping mismatched byte tile " << i << std::endl;
            continue;
        }

        const i32 col = i % cols;
        const i32 row = i / cols;
        const i32 dstStartX = col * tileW;
        const i32 dstStartY = row * tileH;

        for (i32 y = 0; y < tileH; y++) {
            const u8* srcRow = src.dataPtrUInt + static_cast<size_t>(y) * rowBytes;
            u8* dstRow = atlasData + (static_cast<size_t>(dstStartY + y) * atlasW + dstStartX) * static_cast<size_t>(ch);
            std::memcpy(dstRow, srcRow, rowBytes);
        }
    }

    SetMultiChannelDataOfFormat(atlasData, ch, atlasW, atlasH, format);
}


Texture::~Texture() {
    FreeData();
}



i32 Texture::StringViewToFormat(const std::string_view& str) {
    if (str.contains("default") || str.contains("sRGBA") || str.contains("srgba")) {
        return Texture::TEX_FORMAT_SRGB8_A8;
    }
    if (str.contains("linear") || str.contains("linear_rgba")) {
        return Texture::TEX_FORMAT_LINEAR_RGBA8;
    }
    if ( str.contains("linear_rgb")) {
        return Texture::TEX_FORMAT_LINEAR_RGB8;
    }
    if (str.contains("normal")) {
        return Texture::TEX_FORMAT_NORMAL_RGB8;
    }
    if (str.contains("cubemap_hdr")) {
        return Texture::TEX_FORMAT_CUBEMAP_HDR;
    }
    if (str.contains("cubemap")) {
        return Texture::TEX_FORMAT_CUBEMAP_RGB8;
    }
    if (str.contains("r32") || str.contains("R32")) {
        return Texture::TEX_FORMAT_R32;
    }

    return Texture::TEX_FORMAT_SRGB8_A8;
}

i32 Texture::StringToFormat(const std::string& str) {
    if (str.contains("default") || str.contains("sRGBA") || str.contains("srgba")) {
        return Texture::TEX_FORMAT_SRGB8_A8;
    }
    if (str.contains("linear") || str.contains("linear_rgba")) {
        return Texture::TEX_FORMAT_LINEAR_RGBA8;
    }
    if ( str.contains("linear_rgb")) {
        return Texture::TEX_FORMAT_LINEAR_RGB8;
    }
    if (str.contains("normal")) {
        return Texture::TEX_FORMAT_NORMAL_RGB8;
    }
    if (str.contains("cubemap_hdr")) {
        return Texture::TEX_FORMAT_CUBEMAP_HDR;
    }
    if (str.contains("cubemap")) {
        return Texture::TEX_FORMAT_CUBEMAP_RGB8;
    }
    if (str.contains("r32") || str.contains("R32")) {
        return Texture::TEX_FORMAT_R32;
    }
    return Texture::TEX_FORMAT_SRGB8_A8;
}


static inline u8 SampleFirstChannelByte(const u8* bytePtr, const f32* floatPtr, i32 srcChannels, size_t pixelIdx) {
    if (bytePtr != nullptr && srcChannels > 0) {
        return bytePtr[pixelIdx * static_cast<size_t>(srcChannels)];
    }
    if (floatPtr != nullptr) {
        const f32 v = std::clamp(floatPtr[pixelIdx], 0.0f, 1.0f);
        return static_cast<u8>(std::lround(v * 255.0f));
    }
    return 0;
}

void Texture::GenerateDefaultORMTexture(i32 dim, bool upload, u8 defaultAO, u8 defaultRoughness, u8 defaultMetallic) {
    if (dim < 1) {
        return;
    }

    FreeData();

    constexpr i32 CHANNELS = 3;
    const size_t pixelCount = static_cast<size_t>(dim) * static_cast<size_t>(dim);
    u8* data = new u8[pixelCount * CHANNELS];

    for (size_t i = 0; i < pixelCount; i++) {
        const size_t idx = i * CHANNELS;
        data[idx + 0] = defaultAO;
        data[idx + 1] = defaultRoughness;
        data[idx + 2] = defaultMetallic;
    }

    SetMultiChannelDataOfFormat(data, CHANNELS, dim, dim, Texture::TEX_FORMAT_LINEAR_RGB8);
    if (upload) {
        UploadNewTextureToGL(true);
    }
}

bool Texture::CombineORM(const Texture* aoTex, const Texture* roughnessTex, const Texture* metallicTex) {
    auto IsValidSrc = [](const Texture* t) -> bool {
        return t != nullptr && t->width > 0 && t->height > 0
            && (t->dataPtrUInt != nullptr || t->dataPtrFloat != nullptr);
    };

    const Texture* refTex = IsValidSrc(aoTex)        ? aoTex
                          : IsValidSrc(roughnessTex) ? roughnessTex
                          : IsValidSrc(metallicTex)  ? metallicTex
                          : nullptr;
    if (refTex == nullptr) {
        std::cerr << "[Texture] CombineORM: at least one valid source texture is required." << std::endl;
        return false;
    }

    const i32 targetW = refTex->width;
    const i32 targetH = refTex->height;

    auto MatchesDims = [&](const Texture* t, const char* label) -> bool {
        if (!IsValidSrc(t)) {
            return false;
        }
        if (t->width != targetW || t->height != targetH) {
            std::cerr << "[Texture] CombineORM: " << label << " dimensions ("
                      << t->width << "x" << t->height << ") do not match "
                      << targetW << "x" << targetH << "." << std::endl;
            return false;
        }
        return true;
    };

    const bool hasAO        = MatchesDims(aoTex, "AO");
    const bool hasRoughness = MatchesDims(roughnessTex, "Roughness");
    const bool hasMetallic  = MatchesDims(metallicTex, "Metallic");

    constexpr i32 CHANNELS = 3;
    const size_t pixelCount = static_cast<size_t>(targetW) * static_cast<size_t>(targetH);
    u8* ormData = new u8[pixelCount * CHANNELS];

    for (size_t i = 0; i < pixelCount; i++) {
        const size_t dstIdx = i * CHANNELS;
        ormData[dstIdx + 0] = hasAO        ? SampleFirstChannelByte(aoTex->dataPtrUInt,        aoTex->dataPtrFloat,        aoTex->channels,        i) : 255;
        ormData[dstIdx + 1] = hasRoughness ? SampleFirstChannelByte(roughnessTex->dataPtrUInt, roughnessTex->dataPtrFloat, roughnessTex->channels, i) : 255;
        ormData[dstIdx + 2] = hasMetallic  ? SampleFirstChannelByte(metallicTex->dataPtrUInt,  metallicTex->dataPtrFloat,  metallicTex->channels,  i) : 0;
    }

    FreeData();
    SetMultiChannelDataOfFormat(ormData, CHANNELS, targetW, targetH, Texture::TEX_FORMAT_LINEAR_RGB8);
    return true;
}



bool Texture::WriteORMChannel(const Texture& src, i32 targetChannel) {
    if (targetChannel < 0 || targetChannel > 2) {
        return false;
    }
    if (src.width <= 0 || src.height <= 0 || (src.dataPtrUInt == nullptr && src.dataPtrFloat == nullptr)) {
        std::cerr << "[Texture] WriteORMChannel: invalid source texture." << std::endl;
        return false;
    }
    if (dataPtrUInt == nullptr) {
        constexpr i32 CHANNELS = 3;
        const size_t pixelCount = static_cast<size_t>(src.width) * static_cast<size_t>(src.height);
        u8* ormData = new u8[pixelCount * CHANNELS];

        for (size_t i = 0; i < pixelCount; i++) {
            const size_t idx = i * CHANNELS;
            ormData[idx + 0] = 255; // Default AO: unoccluded
            ormData[idx + 1] = 255; // Default Roughness: 1.0 (uniform _ROUGHNESS)
            ormData[idx + 2] = 0;   // Default Metallic: (uniform _METALLIC)
        }

        FreeData();
        SetMultiChannelDataOfFormat(ormData, CHANNELS, src.width, src.height, Texture::TEX_FORMAT_LINEAR_RGB8);
    } else if (width != src.width || height != src.height || channels < 3) {
        std::cerr << "[Texture] WriteORMChannel: dimension/channel mismatch ("
                  << src.width << "x" << src.height << " into "
                  << width << "x" << height << ", ch=" << channels << ")." << std::endl;
        return false;
    }

    const size_t pixelCount = static_cast<size_t>(width) * static_cast<size_t>(height);
    const size_t dstStride  = static_cast<size_t>(channels);
    for (size_t i = 0; i < pixelCount; i++) {
        dataPtrUInt[i * dstStride + static_cast<size_t>(targetChannel)] =
            SampleFirstChannelByte(src.dataPtrUInt, src.dataPtrFloat, src.channels, i);
    }

    SetPixelFormat(Texture::TEX_FORMAT_LINEAR_RGB8);
    return true;
}

bool Texture::SetAOChannel(const Texture& aoTex) {
    return WriteORMChannel(aoTex, 0);
}

bool Texture::SetRoughnessChannel(const Texture& roughnessTex) {
    return WriteORMChannel(roughnessTex, 1);
}

bool Texture::SetMetallicChannel(const Texture& metallicTex) {
    return WriteORMChannel(metallicTex, 2);
}