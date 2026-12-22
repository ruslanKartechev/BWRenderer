#define __LOG_UNIFORM_ERRORS

#include "Shader.h"
#include <iostream>
#include "AssetManager.h"
#include "Engine.h"
#include "ProjectDefines.h"
#include "Utils.h"
static constexpr i32 TYPE_VERTEX = 0;
static constexpr i32 TYPE_FRAGMENT = 1;
static constexpr i32 TYPE_PROGRAM = 2;

Shader::Shader() : m_isCompiled(false), m_hasErrors(false), m_ShaderID(0) {
}

bool Shader::IsCompute() const
{
    return m_isCompute;
}


void Shader::GetVertexFragmentPath(const char* shaderName, std::string& out_vertexPath, std::string& out_fragmentPath) {
    std::string path = ProjectSettings::ResourcesAbsPath + "/Shaders/" + std::string(shaderName);
    out_vertexPath = (path + ".vert");
    out_fragmentPath = (path + ".frag");
}

Shader::Shader(const char* shaderName) : m_ShaderID(0), m_isCompiled(false), m_hasErrors(false)
{
    m_name = shaderName;
    SetName(shaderName);
}

void Shader::SetName(const char* shaderName) {
    m_name = shaderName;
    std::string a = m_mainPath.string();
    std::string b = m_fragmentPath.string();
    GetVertexFragmentPath(shaderName, a, b);
}

void Shader::SetNameAndPathSeparate(const char* shaderName, const char* vertex, const char* fragment) {
    m_name = shaderName;
    m_mainPath = ProjectSettings::ResourcesAbsPath  + "/Shaders/" + std::string(vertex) + ".vert";
    m_fragmentPath = ProjectSettings::ResourcesAbsPath  + "/Shaders/" + std::string(fragment) + ".frag";
}

void Shader::SetNameAndPath(const char* shaderName, const char* path) {
    m_name = shaderName;
    m_mainPath = ProjectSettings::ResourcesAbsPath  + "/Shaders/" + std::string(path);
    if (m_mainPath.extension().string() == std::string(".glsl")) {
        m_isCompute = true;
    }
    else {
        m_isCompute = false;
    }
}



Shader::Shader(const char* vertPath, const char* fragPath)
        : m_ShaderID(0),  m_isCompiled(false), m_hasErrors(false)
{
    m_name = vertPath;
    m_mainPath = (ProjectSettings::ResourcesAbsPath + "/Shaders/" + std::string(vertPath));
    m_fragmentPath = (ProjectSettings::ResourcesAbsPath + "/Shaders/" + std::string(fragPath));
}

Shader::~Shader() {
    if (m_ShaderID != 0) {
        glDeleteProgram(m_ShaderID);
    }
}

void Shader::Use() const {
    glUseProgram(m_ShaderID);
}

bool Shader::IsCompiled() const {
    return m_isCompiled;
}

u32 Shader::GetShaderId() const {
    return m_ShaderID;
}

std::string Shader::GetName(){
    return m_name;
}

i32 Shader::Recompile() {
    std::string content;
    bool didRead = AssetManager::ReadStringContent(content, m_mainPath);
    if (!didRead) {
        std::cerr << "Failed to load shader! " << m_mainPath.string() << std::endl;
        return COMPILE_CODE_FAILED_TO_READ_VERTEX;
    }

    u32 newShaderId = 0;
    i32 code = 0;
    if (m_isCompute) {
        InjectDefines(content, m_defines);
        code = CompileComputeGLSL(newShaderId, content);
        if (code != 0) {
            m_hasErrors = true;
            return code;
        }
    } else {
        std::string outVert {};
        std::string outFrag {};
        code = ParseShaderToGLSL(outVert, outFrag, content);
        if (code != 0) {
            std::cout << "[Shader] Failed to parse shader code!" << std::endl;
            m_hasErrors = true;
            return code;
        }
        InjectDefines(outVert, m_defines);
        InjectDefines(outFrag, m_defines);
        code = CompileVertexAndFragmentGLSL(newShaderId, outVert, outFrag);
        if (code != 0) {
            m_hasErrors = true;
            return code;
        }
    }

    if (newShaderId != 0) {
#ifdef LOG_SHADER_RECOMPILATION
        std::cout << "\nShader Recompiled! " << newShaderId << " [OldID " << m_ShaderID << "]" << std::endl;
#endif
        if (m_ShaderID != 0 && m_ShaderID != newShaderId) {
            glDeleteProgram(m_ShaderID);
        }
        m_ShaderID = newShaderId;
        m_isCompiled = true;
        m_hasErrors = false;
    } else {
        std::cerr << "Compile success, but newShaderID is 0!" << std::endl;
    }
    return code;
}

i32 Shader::CompileCustomShader() {
    std::string content;
    bool didRead = AssetManager::ReadStringContent(content, m_mainPath);
    if (!didRead) {
        std::cerr << "Failed to load shader! " << m_mainPath.string() << std::endl;
        return COMPILE_CODE_FAILED_TO_READ_VERTEX;
    }

    i32 code = 0;
#ifdef LOG_SHADER_RECOMPILATION
    printf("[Shader] Compiling IsCompute? %s \n", BOOL_TO_STR_IN_PLACE(m_isCompute));
#endif
    if (m_isCompute) {
        InjectDefines(content, m_defines);
        code = CompileComputeGLSL(m_ShaderID, content);
    } else {
        std::string outVert {};
        std::string outFrag {};
        code = ParseShaderToGLSL(outVert, outFrag, content);
        if (code != 0) {
            std::cout << "[Shader] Failed to parse shader code!" << std::endl;
            m_hasErrors = true;
            return code;
        }
        InjectDefines(outVert, m_defines);
        InjectDefines(outFrag, m_defines);
        code = CompileVertexAndFragmentGLSL(m_ShaderID, outVert, outFrag);
    }

    m_isCompiled = (code == 0);
    m_hasErrors  = (code != 0);

#ifdef LOG_SHADER_RECOMPILATION
    if (code == 0) {
        std::cout << "[Shader] compiled: " << m_name << " id: " << m_ShaderID << std::endl;
    } else {
        std::cout << "[Shader] Failed to compile: " << m_name << std::endl;
    }
#endif
    return code;
}

i32 Shader::CompileRawGLSL() {
    std::string vertexCode;
    std::string fragmentCode;
    bool didReadVert = AssetManager::ReadStringContent(vertexCode, m_mainPath);
    bool didReadFrag = AssetManager::ReadStringContent(fragmentCode, m_fragmentPath);
    if (!didReadVert) {
        std::cerr << "Failed to load vertex shader! " << m_mainPath.string() << std::endl;
        return COMPILE_CODE_FAILED_TO_READ_VERTEX;
    }
    if (!didReadFrag) {
        std::cerr << "Failed to load fragment shader! " << m_fragmentPath.string() << std::endl;
        return COMPILE_CODE_FAILED_TO_READ_FRAGMENT;
    }

    InjectDefines(vertexCode, m_defines);
    InjectDefines(fragmentCode, m_defines);
    const i32 code = CompileVertexAndFragmentGLSL(m_ShaderID, vertexCode, fragmentCode);
    m_isCompiled = (code == 0);
    m_hasErrors  = (code != 0);
    return code;
}



static bool FindIndexOfNextDigit(const char* string, imax startIdx, imax stringLen, imax& out_index) {
    for (imax i = startIdx; i < stringLen; i++) {
        if (string[i] >= 48 && string[i] < 58) {
            out_index = i;
            return true;
        }
    }
    return false;
}

static bool FindIndexOfNextChar(char targetChar, const char* string, imax startIdx, imax stringLen, imax& out_index) {
    for (imax i = startIdx; i < stringLen; i++) {
        if (string[i] == targetChar) {
            out_index = i;
            return true;
        }
    }
    return false;
}


static bool CheckWord(const char* string, imax startIdx, imax stringLen, std::string word) {
    imax wordLen = word.length();
    imax maxLen = min(stringLen, startIdx + wordLen);
    imax charPtr = 0;

    for (imax i = startIdx; i < maxLen && charPtr < wordLen; i++) {
        if (std::tolower(string[i]) != std::tolower(word[charPtr])) {
            return false;
        }
        charPtr++;
    }
    return true;
}


static i32 ReadNumber(const char* string, imax startIdx, imax stringLen) {
    std::string letters;
    i32 outNumber = 0;
    i32 countBrakes = 0;
    for (imax i = startIdx; i < stringLen; i++) {
        char pp = string[i];
        if (string[i] == '\n' || string[i] == '\r') {
            countBrakes++;
            break;
        }
        if (string[i] == ' ')
            continue;
        // 0 and 9
        if (string[i] >= 48 && string[i] < 58) {
            letters.append(1, string[i]);
        }
    }
    std::string copy = std::string(letters);
    try {
        outNumber = std::stoi(letters);
    }
    catch (const std::invalid_argument& e) {
        std::cerr << "Invalid argument: Not a valid number.\n";
    }
    catch (const std::out_of_range& e) {
        std::cerr << "Out of range: Number too large for an int.\n";
    }
    return outNumber;
}


static imax SkipToNextLine(const char* string, imax startIdx, imax stringLen) {
    imax idx = startIdx;
    while (string[idx] != '\n') {
        idx++;
        if (idx >= stringLen) {
            return startIdx;
        }
    }
    return idx+1;
}



// Parses custom .shader format into separate GLSL vertex and fragments shader
// Will look for '///section Vertex' and '///section Fragment' sections inside the source 'fileContent'
int Shader::ParseShaderToGLSL(std::string& out_vert, std::string& out_frag, const std::string fileContent)
{
    i32 returnCode = 0;
    const imax len = fileContent.size();
    bool foundVertex = false;
    bool foundFragment = false;
    i32 version = 460; // read from top level declaration
    std::string wordVersion = "version";
    std::string wordSection = "section";
    std::string wordEndSection = "endsection";

    std::string wordVertex = "Vertex";
    std::string wordFragment = "Fragment";
    const char* strPtr = fileContent.c_str();
    out_vert.reserve(len);
    out_frag.reserve(len);

    i32 indexStartVertex = 0;
    i32 indexEndVertex = 0;
    i32 indexStartFragment = 0;
    i32 indexEndFragment = 0;
    i32 sectionMode = 0; // none, vertex, fragment

    for(imax i = 0; i < len; i++)
    {
        switch (fileContent[i]) {
            case '/':
                if (CheckWord(strPtr, i, len, std::string("///"))) {
                    i += 3;
                    // start of the ///section
                    if (CheckWord(strPtr, i, len, wordSection)) {
                        imax nwStart = i + wordSection.length();
                        while (nwStart < len && strPtr[nwStart] == ' ') { // skipping spaces
                            nwStart++;
                        }
                        // Vertex shader part
                        if (CheckWord(strPtr, nwStart, len, wordVertex)) {
                            sectionMode = 1;
                            foundVertex = true;
                            i = SkipToNextLine(strPtr, i, len);
                            indexStartVertex = i;
                        // Fragment shader part
                        } else if (CheckWord(strPtr, nwStart, len, wordFragment)) {
                            sectionMode = 2;
                            foundFragment = true;
                            i = SkipToNextLine(strPtr, i, len);
                            indexStartFragment = i;
                        }
                        else {
                            printf("[Shader.cpp] FAILED TO PARSE ///SECTION TYPE\n\r");
                            return COMPILE_CODE_ERROR;
                        }
                        i = SkipToNextLine(strPtr, i, len);
                    }
                    // ///endSection
                    else if (CheckWord(strPtr, i, len, wordEndSection)) {
                        switch (sectionMode) {
                            case 1:
                               indexEndVertex = i - 1;
                                break;
                            case 2:
                                indexEndFragment = i - 1;
                                break;
                        }

                    }
                }
                break;
            case '#':
                // shader version
                if (CheckWord(strPtr, i+1, len, wordVersion)) {

                    bool didFind = FindIndexOfNextDigit(strPtr, (i+wordVersion.length()), len, i);
                    if (!didFind) {
                        return COMPILE_CODE_NOT_FOUND_VERSION_DIGITS;
                    }
                    version = ReadNumber(strPtr, i, len);
                    out_vert = std::string("#version ") + std::to_string(version) + " core\n";
                    out_frag = std::string("#version ") + std::to_string(version) + " core\n";
                    i = SkipToNextLine(strPtr, i, len)-1;
                }
                break;
        }
    } // for loop end

    if (!foundVertex) {
        return COMPILE_CODE_NOT_FOUND_VERTEX;
    }
    if (!foundFragment) {
        return COMPILE_CODE_NOT_FOUND_FRAGMENT;
    }
    out_vert.insert(out_vert.size(), fileContent, indexStartVertex, indexEndVertex - indexStartVertex);
    out_frag.insert(out_frag.size(), fileContent, indexStartFragment, indexEndFragment - indexStartFragment);
    return returnCode;
}



i32 Shader::CompileComputeGLSL(u32& newId, const std::string& mainCode) {
    const char* strMain = mainCode.c_str();
    GLint codeLength = mainCode.length();
    GLuint idMain = glCreateShader(GL_COMPUTE_SHADER);
    glShaderSource(idMain, 1, &strMain, &codeLength);
    glCompileShader(idMain);
    if (!CheckCompileErrors(idMain, TYPE_VERTEX)) {
        glDeleteShader(idMain);
        return 3;
    }

    newId = glCreateProgram();
    glAttachShader(newId, idMain);
    glLinkProgram(newId);

    bool success = CheckCompileErrors(newId, TYPE_PROGRAM);
    if (!success) {
        glDeleteProgram(newId);
        newId = 0;
        return 10;
    }
    // Always detach and delete intermediate shader objects after linking
    glDeleteShader(idMain);
    return 0;
}

i32 Shader::CompileVertexAndFragmentGLSL(u32& newId, const std::string& vertexCode, const std::string& fragmentCode) {
    const char* strVert = vertexCode.c_str();
    const char* strFrag = fragmentCode.c_str();

    // Compile Vertex Shader
    GLint codeLength = vertexCode.length();
    GLuint idVert = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(idVert, 1, &strVert, &codeLength);
    glCompileShader(idVert);
    if (!CheckCompileErrors(idVert, TYPE_VERTEX)) {
        glDeleteShader(idVert);
        return 3;
    }

    // Compile Fragment Shader
    GLuint idFrag = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(idFrag, 1, &strFrag, nullptr);
    glCompileShader(idFrag);
    if (!CheckCompileErrors(idFrag, TYPE_FRAGMENT)) {
        glDeleteShader(idVert);
        glDeleteShader(idFrag);
        return 4;
    }

    newId = glCreateProgram();
    glAttachShader(newId, idVert);
    glAttachShader(newId, idFrag);
    glLinkProgram(newId);

    bool success = CheckCompileErrors(newId, TYPE_PROGRAM);
    if (!success) {
        glDeleteProgram(newId);
        newId = 0;
        return 10;
    }
    // Always detach and delete intermediate shader objects after linking
    glDeleteShader(idVert);
    glDeleteShader(idFrag);
    return 0;
}




bool Shader::CheckCompileErrors(GLuint shaderID, i32 type) {
    i32 success;
    glGetShaderiv(shaderID, GL_COMPILE_STATUS, &success);
    if (success == GL_FALSE) {
        GLint logLength = 0;
        glGetShaderiv(shaderID, GL_INFO_LOG_LENGTH, &logLength);
        std::string compilerLog;
        compilerLog.resize(logLength);
        glGetShaderInfoLog(shaderID, logLength, &logLength, compilerLog.data());
        fprintf(stderr, "Shader error found: %s\n", compilerLog.c_str());
        return false;
    }
    return true;
}


i32 Shader::GetUniformLocation(const char* name) {
    return glGetUniformLocation(m_ShaderID, name);
}

// region Basic Properties Set
void Shader::SetBool(const std::string& name, bool value) const {
    i32 loc = glGetUniformLocation(m_ShaderID, name.c_str());
    if (loc >= 0)
        glUniform1i(loc, (i32)value);
}

void Shader::SetInt(const std::string& name, i32 value) const {
    i32 loc = glGetUniformLocation(m_ShaderID, name.c_str());
    if (loc >= 0)
        glUniform1i(loc, value);
}

void Shader::SetFloat(const std::string& name, float value) const {
    i32 loc = glGetUniformLocation(m_ShaderID, name.c_str());
    if (loc >= 0)
        glUniform1f(loc, value);
    // else
        // std::cerr << "Failed to find Location: " << name << std::endl;
}
//endregion


// region CGLM
void Shader::SetVec2(const std::string& name, const vec2 v) const {
    i32 loc = glGetUniformLocation(m_ShaderID, name.c_str());
    if (loc >= 0) {
        glUniform2fv(loc, 1, (const float*)v);
    }
    else {
#ifdef LOG_UNIFORM_ERRORS
        std::cerr << "[Shader] Failed to set vec2: " << m_name << " " << name  << " [ID] " << m_ShaderID << "  [Path] " << m_mainPath << std::endl;
#endif
    }
}

void Shader::SetVec3(const std::string& name, const vec3 v) const {
    i32 loc = glGetUniformLocation(m_ShaderID, name.c_str());
    if (loc >= 0) {
        glUniform3fv(loc, 1, (const float*)v);
    }
    else {
#ifdef LOG_UNIFORM_ERRORS
        std::cerr << "[Shader] Failed to set vec3: " << m_name << " " << name  << " [ID] " << m_ShaderID << "  [Path] " << m_mainPath << std::endl;
#endif
    }
}


void Shader::SetVector4(const std::string& name, const vector4& v) const {
    i32 loc = glGetUniformLocation(m_ShaderID, name.c_str());
    if (loc >= 0) {
        glUniform4f(loc, v.x, v.y, v.z, v.w);
    }
    else {
#ifdef LOG_UNIFORM_ERRORS
        std::cerr << "[Shader] Failed set vec4: " << m_name << " " << name  << " [ID] " << m_ShaderID << "  [Path] " << m_mainPath << std::endl;
#endif
    }
}

void Shader::SetVec4(const std::string& name, const vec4 v) const {
    i32 loc = glGetUniformLocation(m_ShaderID, name.c_str());
    if (loc >= 0) {
        glUniform4fv(loc, 1, (const float*)v);
    }
    else {
#ifdef LOG_UNIFORM_ERRORS
         std::cerr << "[Shader] Failed set vec4: " << m_name << " " << name  << " [ID] " << m_ShaderID << "  [Path] " << m_mainPath << std::endl;
#endif
    }
}

void Shader::SetMat4(const std::string& name, const mat4 m) const {
    i32 loc = glGetUniformLocation(m_ShaderID, name.c_str());
    if (loc >= 0)
        glUniformMatrix4fv(loc, 1, GL_FALSE, (const float*)m);
}


void Shader::SetTexture(const std::string& name, const i32 textureID) const {
    i32 loc = glGetUniformLocation(m_ShaderID, name.c_str());
    glUniform1i(loc, textureID);
}

void Shader::SetAcceptsLighting(bool value) {
    m_acceptsLighting = value;
}


bool Shader::GetAcceptsLighting() const {
    return m_acceptsLighting;
}


std::string Shader::GetVertexPath() {
    return m_mainPath.string();
}

std::string Shader::GetFragmentPath() {
    return m_fragmentPath.string();
}

// endregion




void Shader::SetDefines(const std::vector<std::string>& defines) {
    m_defines = defines;
}

void Shader::AddDefine(const std::string& define) {
    if (!define.empty()) {
        m_defines.emplace_back(define);
    }
}

void Shader::ClearDefines() {
    m_defines.clear();
}

const std::vector<std::string>& Shader::GetDefines() const {
    return m_defines;
}

void Shader::InjectDefines(std::string& glslCode, const std::vector<std::string>& defines) {
    if (defines.empty()) {
        return;
    }

    std::string defineBlock;
    for (const std::string& raw : defines) {
        const size_t first = raw.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) {
            continue;
        }
        const size_t last = raw.find_last_not_of(" \t\r\n");
        const std::string_view entry(raw.data() + first, last - first + 1);

        if (entry.starts_with("#define")) {
            defineBlock.append(entry);
        } else {
            defineBlock.append("#define ");
            defineBlock.append(entry);
        }
        defineBlock.push_back('\n');
    }

    if (defineBlock.empty()) {
        return;
    }

    // GLSL requires #version to be the first directive; insert defines immediately after it
    size_t insertPos = 0;
    const size_t verPos = glslCode.find("#version");
    if (verPos != std::string::npos) {
        const size_t lineEnd = glslCode.find('\n', verPos);
        if (lineEnd != std::string::npos) {
            insertPos = lineEnd + 1;
        } else {
            glslCode.push_back('\n');
            insertPos = glslCode.size();
        }
    }

    glslCode.insert(insertPos, defineBlock);
}
