#include "Texture.h"
#include "stb_image.h"
#include "glad/glad.h"
#include "Utils.h"



void Texture::FreeData()
{
    if (dataPtrRGBA32 != nullptr) {
        stbi_image_free(dataPtrRGBA32);
    }
    if (dataPtrFloat != nullptr) {
        stbi_image_free(dataPtrFloat);
    }
}

u8* Texture::GetBytePixelsPtr() {
    return dataPtrRGBA32;
}

f32* Texture::GetFloatDataPtr() {
    return dataPtrFloat;
}

void Texture::SetBytePixelsPtr(u8* ptr) {
    dataPtrRGBA32 = ptr;
    isLoaded = ptr != nullptr;
}

void Texture::SetFloatDataPtr(f32* ptr) {
    dataPtrFloat = ptr;
    isLoaded = ptr != nullptr;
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
    i32 startY = TrueMod(yMin, this->height);
    glBindTexture(GL_TEXTURE_2D, graphicsID);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, this->width);

    if (startY + deltaY > this->height) { // split if it overlaps
        i32 firstHalfH = this->height - startY;
        i32 secondHalfH = this->height - firstHalfH;
        switch (pixelFormat) {
            case Texture::TEX_FORMAT_sRGB32: {
                const u8* ptr1 = &dataPtrRGBA32[(startY * this->width) * channels];
                const u8* ptr2 = &dataPtrRGBA32[0];
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, startY, width, firstHalfH, GL_RGBA, GL_UNSIGNED_BYTE, ptr1);
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, secondHalfH, GL_RGBA, GL_UNSIGNED_BYTE, ptr2);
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
            case Texture::TEX_FORMAT_sRGB32: {
                const u8* ptr = &dataPtrRGBA32[(startY * width) * channels];
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, startY, width, deltaY, GL_RGBA, GL_UNSIGNED_BYTE, ptr);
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
    i32 startX = TrueMod(xMin, this->width);
    glBindTexture(GL_TEXTURE_2D, graphicsID);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, this->width);

    if (startX + deltaX > this->width) {
        i32 leftWidth = this->width - startX;
        i32 rightWidth = this->width - leftWidth;

        switch (pixelFormat) {
            case Texture::TEX_FORMAT_sRGB32: {
                const u8* ptr1 = &dataPtrRGBA32[startX * channels];
                const u8* ptr2 = &dataPtrRGBA32[0];
                glTexSubImage2D(GL_TEXTURE_2D, 0, startX, 0, leftWidth, height, GL_RGBA, GL_UNSIGNED_BYTE, ptr1);
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, rightWidth, height, GL_RGBA, GL_UNSIGNED_BYTE, ptr2);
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
            case Texture::TEX_FORMAT_sRGB32: {
                const u8* ptr = &dataPtrRGBA32[startX * channels];
                glTexSubImage2D(GL_TEXTURE_2D, 0, startX, 0, deltaX, height, GL_RGBA, GL_UNSIGNED_BYTE, ptr);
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
    glBindTexture(GL_TEXTURE_2D, graphicsID);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    switch (pixelFormat) {
        case Texture::TEX_FORMAT_R32:
            glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_RED, GL_FLOAT, dataPtrFloat);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            break;
        case Texture::TEX_FORMAT_sRGB32:
            glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, dataPtrRGBA32);

            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, mipMapLimit);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
            glGenerateMipmap(GL_TEXTURE_2D);

            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            break;
    }

    if (freeResource) {
        FreeData();
    }
    glBindTexture(GL_TEXTURE_2D, 0);
}


bool Texture::UploadNewTextureToGL(bool freeResource) {

    glGenTextures(1, &graphicsID);
    glBindTexture(GL_TEXTURE_2D, graphicsID);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);


    switch (pixelFormat) {
        case Texture::TEX_FORMAT_R32:
            glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, width, height, 0, GL_RED, GL_FLOAT, dataPtrFloat);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            break;
        case Texture::TEX_FORMAT_sRGB32:
            glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, dataPtrRGBA32);

            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, mipMapLimit);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
            glGenerateMipmap(GL_TEXTURE_2D);

            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            break;
    }

    if (freeResource) {
        FreeData();
    }
    glBindTexture(GL_TEXTURE_2D, 0);

    return true;
}


void Texture::GenerateDefaultWhiteTexture(i32 dim) {
    i32 size = dim * dim;
    imax dataSize = size * 4; // 4 channels (RGBA) of 1 byte each
    dataPtrRGBA32 = new u8[dataSize];
    std::memset(dataPtrRGBA32, 255, dataSize);
    width = dim;
    height = dim;
    SetPixelFormat(Texture::TEX_FORMAT_sRGB32);
    SetChannelCount(4);
    isLoaded = true;
    UploadNewTextureToGL(false);
    delete[] dataPtrRGBA32;
    dataPtrRGBA32 = nullptr;
}

void Texture::GenerateDefaultNormalTexture(i32 dim) {
    i32 size = dim * dim;
    imax dataSize = size * 4; // 4 channels (RGBA)
    dataPtrRGBA32 = new u8[dataSize];
    for (size_t i = 0; i < size; i++) {
        dataPtrRGBA32[i * 4 + 0] = 128; // x
        dataPtrRGBA32[i * 4 + 1] = 128; // y
        dataPtrRGBA32[i * 4 + 2] = 255; // z
        dataPtrRGBA32[i * 4 + 3] = 255; // a
    }
    width = dim;
    height = dim;
    SetPixelFormat(Texture::TEX_FORMAT_sRGB32);
    SetChannelCount(4);
    isLoaded = true;
    UploadNewTextureToGL(false);

    delete[] dataPtrRGBA32;
    dataPtrRGBA32 = nullptr;
}

void Texture::SetSingleChannelFloatData(f32* dataPtr, i32 sizeX, i32 sizeY) {
    SetPixelFormat(Texture::TEX_FORMAT_R32);
    SetSize(sizeX, sizeY);
    SetChannelCount(1);
    SetFloatDataPtr(dataPtr);
}

void Texture::SetHeightMapData(TerrainHeightData& data) {
    SetPixelFormat(Texture::TEX_FORMAT_R32);
    SetSize(data.sizeX, data.sizeY);
    SetChannelCount(1);
    SetFloatDataPtr(data.data.data());
}

void Texture::SetSplatMapData(SplatMapData& data) {
    SetPixelFormat(Texture::TEX_FORMAT_sRGB32);
    SetSize(data.sizeX, data.sizeY);
    SetChannelCount(data.stride);
    SetBytePixelsPtr(data.data.data());
}

bool Texture::IsNullData() {
    if (dataPtrRGBA32 == nullptr
        && dataPtrFloat == nullptr) {
        return true;
    }
    return false;
}
