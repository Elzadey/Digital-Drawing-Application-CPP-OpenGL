
#include "RenderingEngine.h"
#include <iostream>
#include <algorithm>
#include <cmath>
#include "../../stb_image/stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../../stb_image/stb_image_write.h"


RenderingEngine::RenderingEngine()
    : initialized_(false),
      strokeVao_(nullptr),
      strokeVbo_(nullptr),
      strokeShader_(nullptr),
      fillShaderProgram_(0),
      quadVao_(0),
      quadVbo_(0) {
}


RenderingEngine::~RenderingEngine() {
    shutdown();
}


// Initialize Rendering Engine
bool RenderingEngine::initialize(
    const std::string& strokeVertPath,
    const std::string& strokeFragPath
) {
    if (initialized_) return true;


    // Create Stroke VAO and VBO
    strokeVao_ = new VAO();
    strokeVbo_ = new VBO();


    // Link VBO attributes to VAO
    strokeVao_->LinkVBO(
        *strokeVbo_,
        0,
        3,
        GL_FLOAT,
        8 * sizeof(float),
        (void*)0
    );

    strokeVao_->LinkVBO(
        *strokeVbo_,
        1,
        4,
        GL_FLOAT,
        8 * sizeof(float),
        (void*)(3 * sizeof(float))
    );

    strokeVao_->LinkVBO(
        *strokeVbo_,
        2,
        1,
        GL_FLOAT,
        8 * sizeof(float),
        (void*)(7 * sizeof(float))
    );


    // Fill Vertex Shader
    const char* fillVertSrc = R"(
        #version 330 core

        layout (location = 0) in vec2 aPos;
        layout (location = 1) in vec2 aTex;

        out vec2 TexCoord;

        void main() {
            gl_Position = vec4(aPos, 0.0, 1.0);
            TexCoord = aTex;
        }
    )";


    // Fill Fragment Shader
    const char* fillFragSrc = R"(
        #version 330 core

        in vec2 TexCoord;
        out vec4 FragColor;

        uniform sampler2D fillTex;
        uniform float layerOpacity;

        void main() {
            vec4 texCol = texture(fillTex, TexCoord);
            FragColor = vec4(texCol.rgb, texCol.a * layerOpacity);
        }
    )";


    GLint success;
    GLchar infoLog[1024];


    // Compile Fill Vertex Shader
    GLuint fv = glCreateShader(GL_VERTEX_SHADER);

    glShaderSource(fv, 1, &fillVertSrc, nullptr);
    glCompileShader(fv);

    glGetShaderiv(fv, GL_COMPILE_STATUS, &success);

    if (!success) {

        glGetShaderInfoLog(
            fv,
            1024,
            nullptr,
            infoLog
        );

        std::cerr
            << "Fill Vertex Shader Compilation Failed:\n"
            << infoLog
            << std::endl;

        glDeleteShader(fv);

        shutdown();

        return false;
    }


    // Compile Fill Fragment Shader
    GLuint ff = glCreateShader(GL_FRAGMENT_SHADER);

    glShaderSource(ff, 1, &fillFragSrc, nullptr);
    glCompileShader(ff);

    glGetShaderiv(ff, GL_COMPILE_STATUS, &success);

    if (!success) {

        glGetShaderInfoLog(
            ff,
            1024,
            nullptr,
            infoLog
        );

        std::cerr
            << "Fill Fragment Shader Compilation Failed:\n"
            << infoLog
            << std::endl;

        glDeleteShader(ff);
        glDeleteShader(fv);

        shutdown();

        return false;
    }


    // Create and Link Fill Shader Program
    fillShaderProgram_ = glCreateProgram();

    glAttachShader(fillShaderProgram_, fv);
    glAttachShader(fillShaderProgram_, ff);

    glLinkProgram(fillShaderProgram_);

    glGetProgramiv(
        fillShaderProgram_,
        GL_LINK_STATUS,
        &success
    );

    if (!success) {

        glGetProgramInfoLog(
            fillShaderProgram_,
            1024,
            nullptr,
            infoLog
        );

        std::cerr
            << "Fill Shader Program Linking Failed:\n"
            << infoLog
            << std::endl;

        glDeleteProgram(fillShaderProgram_);
        fillShaderProgram_ = 0;

        glDeleteShader(fv);
        glDeleteShader(ff);

        shutdown();

        return false;
    }


    // Delete Shaders after successful linking
    glDeleteShader(fv);
    glDeleteShader(ff);


    // Fullscreen Quad vertices
    float quadVerts[] = {
        -1.0f, -1.0f, 0.0f, 0.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 1.0f,

        -1.0f, -1.0f, 0.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
        -1.0f,  1.0f, 0.0f, 1.0f
    };


    // Create Fullscreen Quad VAO and VBO
    glGenVertexArrays(1, &quadVao_);
    glGenBuffers(1, &quadVbo_);

    glBindVertexArray(quadVao_);
    glBindBuffer(GL_ARRAY_BUFFER, quadVbo_);

    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(quadVerts),
        quadVerts,
        GL_STATIC_DRAW
    );

    glVertexAttribPointer(
        0,
        2,
        GL_FLOAT,
        GL_FALSE,
        4 * sizeof(float),
        (void*)0
    );

    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        1,
        2,
        GL_FLOAT,
        GL_FALSE,
        4 * sizeof(float),
        (void*)(2 * sizeof(float))
    );

    glEnableVertexAttribArray(1);

    glBindVertexArray(0);


    // Create Color By Number VAO and VBO
    glGenVertexArrays(1, &cbnVao_);
    glGenBuffers(1, &cbnVbo_);

    glBindVertexArray(cbnVao_);
    glBindBuffer(GL_ARRAY_BUFFER, cbnVbo_);

    glVertexAttribPointer(
        0,
        2,
        GL_FLOAT,
        GL_FALSE,
        4 * sizeof(float),
        (void*)0
    );

    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        1,
        2,
        GL_FLOAT,
        GL_FALSE,
        4 * sizeof(float),
        (void*)(2 * sizeof(float))
    );

    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);


    // Initialize Stroke Shader
    strokeShader_ = new Shader(
        strokeVertPath.c_str(),
        strokeFragPath.c_str()
    );

    if (!strokeShader_->IsValid()) {

        std::cerr
            << "RenderingEngine: "
            << "Stroke Shader initialization failed.\n";

        delete strokeShader_;
        strokeShader_ = nullptr;

        shutdown();

        return false;
    }


    initialized_ = true;

    std::cout
        << "RenderingEngine initialized successfully.\n";

    return true;
}



// Shutdown Rendering Engine
void RenderingEngine::shutdown() {

    // Delete Color By Number Dynamic Texture
    if (cbnDynTex_ != 0) {
        glDeleteTextures(1, &cbnDynTex_);
        cbnDynTex_ = 0;
    }

    cbnDynW_ = 0;
    cbnDynH_ = 0;


    // Delete Layer Textures
    for (size_t i = 0; i < layerTextures_.size(); ++i) {

        if (layerTextures_[i].textureId != 0) {
            glDeleteTextures(
                1,
                &layerTextures_[i].textureId
            );

            layerTextures_[i].textureId = 0;
        }
    }

    layerTextures_.clear();


    // Delete Fullscreen Quad VBO
    if (quadVbo_ != 0) {
        glDeleteBuffers(1, &quadVbo_);
        quadVbo_ = 0;
    }


    // Delete Fullscreen Quad VAO
    if (quadVao_ != 0) {
        glDeleteVertexArrays(1, &quadVao_);
        quadVao_ = 0;
    }


    // Delete Color By Number VAO
    if (cbnVao_ != 0) {
        glDeleteVertexArrays(1, &cbnVao_);
        cbnVao_ = 0;
    }


    // Delete Color By Number VBO
    if (cbnVbo_ != 0) {
        glDeleteBuffers(1, &cbnVbo_);
        cbnVbo_ = 0;
    }


    // Delete Fill Shader Program
    if (fillShaderProgram_ != 0) {
        glDeleteProgram(fillShaderProgram_);
        fillShaderProgram_ = 0;
    }


    // Delete Stroke Shader
    if (strokeShader_) {
        strokeShader_->Delete();

        delete strokeShader_;
        strokeShader_ = nullptr;
    }


    // Delete Stroke VAO
    if (strokeVao_) {
        strokeVao_->Delete();

        delete strokeVao_;
        strokeVao_ = nullptr;
    }


    // Delete Stroke VBO
    if (strokeVbo_) {
        strokeVbo_->Delete();

        delete strokeVbo_;
        strokeVbo_ = nullptr;
    }


    initialized_ = false;
}



// Ensure Layer Textures
void RenderingEngine::ensureLayerTextures(int layerCount) {

    if (layerCount < 0) {
        layerCount = 0;
    }


    while (static_cast<int>(layerTextures_.size()) > layerCount) {

        GLuint texId = layerTextures_.back().textureId;

        if (texId != 0) {
            glDeleteTextures(1, &texId);
        }

        layerTextures_.pop_back();
    }


    while (static_cast<int>(layerTextures_.size()) < layerCount) {

        LayerGpuTexture gpuTex;

        glGenTextures(1, &gpuTex.textureId);

        glBindTexture(
            GL_TEXTURE_2D,
            gpuTex.textureId
        );

        glTexParameteri(
            GL_TEXTURE_2D,
            GL_TEXTURE_MIN_FILTER,
            GL_NEAREST
        );

        glTexParameteri(
            GL_TEXTURE_2D,
            GL_TEXTURE_MAG_FILTER,
            GL_NEAREST
        );

        glTexParameteri(
            GL_TEXTURE_2D,
            GL_TEXTURE_WRAP_S,
            GL_CLAMP_TO_EDGE
        );

        glTexParameteri(
            GL_TEXTURE_2D,
            GL_TEXTURE_WRAP_T,
            GL_CLAMP_TO_EDGE
        );

        glBindTexture(GL_TEXTURE_2D, 0);

        layerTextures_.push_back(gpuTex);
    }
}



// Upload Layer Fill If Dirty
void RenderingEngine::uploadLayerFillIfDirty(
    PaintLayer& layer,
    LayerGpuTexture& gpuTex
) {

    if (
        !layer.fillDirty ||
        layer.fillWidth <= 0 ||
        layer.fillHeight <= 0 ||
        layer.fillBuffer.empty()
    ) {
        return;
    }


    glBindTexture(
        GL_TEXTURE_2D,
        gpuTex.textureId
    );

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA,
        layer.fillWidth,
        layer.fillHeight,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        layer.fillBuffer.data()
    );

    glBindTexture(GL_TEXTURE_2D, 0);

    gpuTex.width = layer.fillWidth;
    gpuTex.height = layer.fillHeight;

    layer.fillDirty = false;
}



// Draw Single Stroke
void RenderingEngine::drawSingleStroke(
    const std::vector<Vector3>& pts,
    float opacityScale
) {

    if (pts.empty()) return;


    std::vector<Vector3> scaledPts = pts;

    for (size_t i = 0; i < scaledPts.size(); ++i) {

        scaledPts[i].A *= opacityScale;

        if (scaledPts[i].A < 0.0f) {
            scaledPts[i].A = 0.0f;
        }

        if (scaledPts[i].A > 1.0f) {
            scaledPts[i].A = 1.0f;
        }
    }


    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(Vector3) * scaledPts.size(),
        scaledPts.data(),
        GL_DYNAMIC_DRAW
    );


    if (scaledPts.size() == 1) {

        glDrawArrays(
            GL_POINTS,
            0,
            static_cast<GLsizei>(scaledPts.size())
        );
    }
    else {

        glLineWidth(scaledPts.front().PointSize);

        glDrawArrays(
            GL_LINE_STRIP,
            0,
            static_cast<GLsizei>(scaledPts.size())
        );
    }
}



// Draw Stroke List
void RenderingEngine::drawStrokeList(
    const std::vector<std::vector<Vector3>>& strokes,
    float layerOpacity
) {

    for (size_t s = 0; s < strokes.size(); ++s) {

        if (strokes[s].empty()) {
            continue;
        }

        drawSingleStroke(
            strokes[s],
            layerOpacity
        );
    }
}



// Render Scene
void RenderingEngine::renderScene(
    LayerEngine& layerEngine,
    const Color4& backgroundColor,
    const std::vector<Vector3>* previewStroke,
    float previewOpacity
) {

    if (!initialized_ || !strokeVao_ || !strokeVbo_) {
        return;
    }


    glClearColor(
        backgroundColor.R,
        backgroundColor.G,
        backgroundColor.B,
        backgroundColor.A
    );

    glClear(GL_COLOR_BUFFER_BIT);


    // Enable Alpha Blending
    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );


    int layerCount = layerEngine.getLayerCount();

    ensureLayerTextures(layerCount);


    for (int i = 0; i < layerCount; ++i) {

        PaintLayer* layer = layerEngine.getLayer(i);

        if (!layer) {
            continue;
        }


        uploadLayerFillIfDirty(
            *layer,
            layerTextures_[i]
        );


        if (!layer->visible) {
            continue;
        }


        // Render Layer Fill
        if (
            !layer->fillBuffer.empty() &&
            layer->fillWidth > 0 &&
            layer->fillHeight > 0
        ) {

            glUseProgram(fillShaderProgram_);

            glBindVertexArray(quadVao_);

            glActiveTexture(GL_TEXTURE0);

            glBindTexture(
                GL_TEXTURE_2D,
                layerTextures_[i].textureId
            );

            glUniform1i(
                glGetUniformLocation(
                    fillShaderProgram_,
                    "fillTex"
                ),
                0
            );

            glUniform1f(
                glGetUniformLocation(
                    fillShaderProgram_,
                    "layerOpacity"
                ),
                layer->opacity
            );

            glDrawArrays(
                GL_TRIANGLES,
                0,
                6
            );

            glBindTexture(GL_TEXTURE_2D, 0);

            glBindVertexArray(0);

            glUseProgram(0);
        }


        // Render Layer Strokes
        strokeVao_->Bind();

        strokeVbo_->Bind();

        if (strokeShader_) {
            strokeShader_->Activate();
        }

        drawStrokeList(
            layer->strokes,
            layer->opacity
        );

        strokeVbo_->Unbind();

        strokeVao_->Unbind();
    }


    // Render Preview Stroke
    if (previewStroke && !previewStroke->empty()) {

        strokeVao_->Bind();

        strokeVbo_->Bind();

        if (strokeShader_) {
            strokeShader_->Activate();
        }

        drawSingleStroke(
            *previewStroke,
            previewOpacity
        );

        strokeVbo_->Unbind();

        strokeVao_->Unbind();
    }
}



// Ensure Color By Number Dynamic Texture
void RenderingEngine::ensureCbnDynamicTexture(
    const ColorByNumberEngine& cbnEngine
) {

    const CbnTemplate& tpl = cbnEngine.getTemplate();

    const auto& rgba = cbnEngine.getRenderedRgbaBuffer();


    if (
        tpl.imageWidth <= 0 ||
        tpl.imageHeight <= 0 ||
        rgba.empty()
    ) {
        return;
    }


    if (cbnDynTex_ == 0) {
        glGenTextures(1, &cbnDynTex_);
    }


    if (
        cbnEngine.isRenderedRgbaDirty() ||
        cbnDynW_ != tpl.imageWidth ||
        cbnDynH_ != tpl.imageHeight
    ) {

        std::vector<uint8_t> flipped(
            static_cast<size_t>(tpl.imageWidth) *
            tpl.imageHeight * 4
        );


        for (int y = 0; y < tpl.imageHeight; ++y) {

            std::copy_n(
                rgba.data() +
                static_cast<size_t>(y) *
                tpl.imageWidth * 4,

                static_cast<size_t>(tpl.imageWidth) * 4,

                flipped.data() +
                static_cast<size_t>(tpl.imageHeight - 1 - y) *
                tpl.imageWidth * 4
            );
        }


        glBindTexture(
            GL_TEXTURE_2D,
            cbnDynTex_
        );

        glTexParameteri(
            GL_TEXTURE_2D,
            GL_TEXTURE_MIN_FILTER,
            GL_LINEAR
        );

        glTexParameteri(
            GL_TEXTURE_2D,
            GL_TEXTURE_MAG_FILTER,
            GL_LINEAR
        );

        glTexParameteri(
            GL_TEXTURE_2D,
            GL_TEXTURE_WRAP_S,
            GL_CLAMP_TO_EDGE
        );

        glTexParameteri(
            GL_TEXTURE_2D,
            GL_TEXTURE_WRAP_T,
            GL_CLAMP_TO_EDGE
        );

        glPixelStorei(
            GL_UNPACK_ALIGNMENT,
            1
        );

        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            GL_RGBA,
            tpl.imageWidth,
            tpl.imageHeight,
            0,
            GL_RGBA,
            GL_UNSIGNED_BYTE,
            flipped.data()
        );

        glBindTexture(GL_TEXTURE_2D, 0);


        cbnDynW_ = tpl.imageWidth;
        cbnDynH_ = tpl.imageHeight;

        cbnEngine.clearRenderedRgbaDirty();
    }
}



// Render Color By Number Scene
void RenderingEngine::renderColorByNumberScene(
    const ColorByNumberEngine& cbnEngine,
    const Color4& backgroundColor
) {

    if (!initialized_) {
        return;
    }


    glClearColor(
        backgroundColor.R,
        backgroundColor.G,
        backgroundColor.B,
        backgroundColor.A
    );

    glClear(GL_COLOR_BUFFER_BIT);


    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );


    const CbnTemplate& tpl = cbnEngine.getTemplate();

    ensureCbnDynamicTexture(cbnEngine);


    if (
        cbnDynTex_ != 0 &&
        fillShaderProgram_ != 0 &&
        cbnVao_ != 0 &&
        cbnVbo_ != 0
    ) {

        float l = tpl.quadLeft;
        float r = tpl.quadRight;
        float t = tpl.quadTop;
        float b = tpl.quadBottom;


        float verts[] = {
            l, b, 0.0f, 0.0f,
            r, b, 1.0f, 0.0f,
            r, t, 1.0f, 1.0f,

            l, b, 0.0f, 0.0f,
            r, t, 1.0f, 1.0f,
            l, t, 0.0f, 1.0f
        };


        glBindVertexArray(cbnVao_);

        glBindBuffer(
            GL_ARRAY_BUFFER,
            cbnVbo_
        );

        glBufferData(
            GL_ARRAY_BUFFER,
            sizeof(verts),
            verts,
            GL_DYNAMIC_DRAW
        );


        glUseProgram(fillShaderProgram_);

        glActiveTexture(GL_TEXTURE0);

        glBindTexture(
            GL_TEXTURE_2D,
            cbnDynTex_
        );

        glUniform1i(
            glGetUniformLocation(
                fillShaderProgram_,
                "fillTex"
            ),
            0
        );

        glUniform1f(
            glGetUniformLocation(
                fillShaderProgram_,
                "layerOpacity"
            ),
            1.0f
        );


        glDrawArrays(
            GL_TRIANGLES,
            0,
            6
        );


        glBindTexture(GL_TEXTURE_2D, 0);

        glUseProgram(0);

        glBindVertexArray(0);

        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }
}



// Save Framebuffer As PNG
bool RenderingEngine::saveFramebufferAsPng(
    int width,
    int height,
    const std::string& filePath
) const {

    if (
        width <= 0 ||
        height <= 0 ||
        filePath.empty()
    ) {
        return false;
    }


    std::vector<unsigned char> pixels(
        static_cast<size_t>(width) * height * 3
    );


    glPixelStorei(
        GL_PACK_ALIGNMENT,
        1
    );

    glReadPixels(
        0,
        0,
        width,
        height,
        GL_RGB,
        GL_UNSIGNED_BYTE,
        pixels.data()
    );


    // Flip Image Vertically
    for (int y = 0; y < height / 2; ++y) {

        for (int x = 0; x < width * 3; ++x) {

            std::swap(
                pixels[y * width * 3 + x],
                pixels[(height - 1 - y) * width * 3 + x]
            );
        }
    }


    int written = stbi_write_png(
        filePath.c_str(),
        width,
        height,
        3,
        pixels.data(),
        width * 3
    );

    return (written != 0);
}



// Capture Framebuffer RGB
bool RenderingEngine::captureFramebufferRgb(
    int width,
    int height,
    std::vector<unsigned char>& pixels
) const {

    if (width <= 0 || height <= 0) {
        return false;
    }


    pixels.resize(
        static_cast<size_t>(width) * height * 3
    );


    glPixelStorei(
        GL_PACK_ALIGNMENT,
        1
    );

    glReadPixels(
        0,
        0,
        width,
        height,
        GL_RGB,
        GL_UNSIGNED_BYTE,
        pixels.data()
    );


    // Flip Image Vertically
    for (int y = 0; y < height / 2; ++y) {

        for (int x = 0; x < width * 3; ++x) {

            std::swap(
                pixels[y * width * 3 + x],
                pixels[(height - 1 - y) * width * 3 + x]
            );
        }
    }


    return glGetError() == GL_NO_ERROR;
}
