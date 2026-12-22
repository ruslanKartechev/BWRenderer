#pragma once
#include <string>
#include "MyTypes.h"
#include "TerrainHeightData.h"



class Texture {
public:
    static constexpr i32 TEX_FORMAT_SRGB8_A8 = 0;
    static constexpr i32 TEX_FORMAT_R32 = 1;
    static constexpr i32 TEX_FORMAT_NORMAL_RGB8 = 2;
    static constexpr i32 TEX_FORMAT_CUBEMAP_RGB8 = 3;
    static constexpr i32 TEX_FORMAT_CUBEMAP_HDR = 4;
    static constexpr i32 TEX_FORMAT_LINEAR_RGBA8 = 5;
    static constexpr i32 TEX_FORMAT_LINEAR_RGB8 = 6;

    static constexpr i32 FILE_FORMAT_PNG = 0;
    static constexpr i32 FILE_FORMAT_JPG = 1;
    static constexpr i32 FILE_FORMAT_TGA = 2;

    i32 width = 0;
    i32 height = 0;
    i32 channels = 0;
    /// Data format stored in texture
    /// 0 - regular sRGB 32
    /// 1 - R32F single float data
    i32 pixelFormat = 0;

    u32 graphicsID = 0;

    i32 mipMapLimit = 4;

    bool isUploaded = false;
    bool isArray = false;

    std::string name{};

    bool IsNullData();

    /// Frees pixel data memory allocated on the cpu
    void FreeData();

    bool UploadNewTextureToGL(bool freeResource = true);

    bool ReuploadTextureToGL(bool freeResource = true);


    f32* GetFloatDataPtr();
    u8* GetBytePixelsPtr();

    /// Generates [size, size] white RGBA white texture and uploads it gpu
    /// Does NOT store pixel data in cpu ram
    void GenerateDefaultWhiteTexture(i32 size, bool upload);

    /// Generates [size, size] default up-facing normal and uploads it gpu
    /// Does NOT store pixel data in cpu ram
    void GenerateDefaultNormalTexture(i32 size, i32 channels, bool upload);


    void SetPixelFormat(i32 format);
    void SetSize(i32 width, i32 height);
    void SetChannelCount(i32 channelCount);


    void SetMultiChannelData(u8* data, i32 numOfChannels, i32 sizeX, i32 sizeY);
    void SetMultiChannelDataOfFormat(u8* data, i32 numOfChannels, i32 sizeX, i32 sizeY, i32 format);

    void SetSingleChannelFloatData(f32* dataPtr, i32 sizeX, i32 sizeY);
    void SetSingleChannelFloatDataOfFormat(f32* dataPtr, i32 sizeX, i32 sizeY, i32 format);


    void UploadTextureColumns(i32 xMin, i32 xMax);
    void UploadTextureRows(i32 xMin, i32 xMax);
    void LoadTextureArray2D(std::vector<Texture>& textures, f32 anisoLevel, bool generateMipmaps);

    void CombineTexturesIntoAtlas(std::vector<Texture>& textures, i32 rows);

    static i32 StringToFormat(const std::string& str);
    static i32 StringViewToFormat(const std::string_view& str);

    /// Generates a [dim, dim] linear ORM texture (default: AO=255, Roughness=255, Metallic=255)
    void GenerateDefaultORMTexture(i32 dim, bool upload = true,
                                   u8 defaultAO = 255, u8 defaultRoughness = 255, u8 defaultMetallic = 255);

    /// Combines optional AO (R), Roughness (G), and Metallic (B) textures into a 3-channel linear ORM texture.
    /// Any nullptr texture the respective channel with its neutral default (AO=255, Roughness=255, Metallic=0).
    bool CombineORM(const Texture* aoTex, const Texture* roughnessTex, const Texture* metallicTex);

    /// Writes a single source texture into its respective ORM channel (WILL create a new 3-channel ORM buffer if empty).
    bool SetAOChannel(const Texture& aoTex);
    bool SetRoughnessChannel(const Texture& roughnessTex);
    bool SetMetallicChannel(const Texture& metallicTex);

    ~Texture();

private:
    /// Saves pixel data ptr as its own pixel data
    /// If the texture already had a pixel array, if will be FREEd before reassignment!
    void SetFloatDataPtr(f32* ptr);
    /// Saves pixel data ptr as its own pixel data
    /// If the texture already had a pixel array, if will be FREEd before reassignment!
    void SetBytePixelsPtr(u8* ptr);

    bool WriteORMChannel(const Texture& src, i32 targetChannel);

    u8* dataPtrUInt = nullptr;
    f32* dataPtrFloat = nullptr;
};
