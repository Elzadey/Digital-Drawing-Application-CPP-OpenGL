#pragma once

#include <vector>
#include <string>
#include <glad/glad.h>
#include "../../VAO.h"
#include "../../VBO.h"
#include "../../shaderClass.h"
#include "../../Vector3.h"
#include "../../Color4.h"
#include "../LayerEngine/LayerEngine.h"
#include "../ColorByNumberEngine/ColorByNumberEngine.h"

struct LayerGpuTexture {
    GLuint textureId = 0;
    int width = 0;
    int height = 0;
};

class RenderingEngine {
public:
    RenderingEngine();
    ~RenderingEngine();

    bool initialize(const std::string& strokeVertPath,
                    const std::string& strokeFragPath);
    void shutdown();

    void renderScene(LayerEngine& layerEngine,
                     const Color4& backgroundColor,
                     const std::vector<Vector3>* previewStroke = nullptr,
                     float previewOpacity = 1.0f);

    void renderColorByNumberScene(const ColorByNumberEngine& cbnEngine,
                                  const Color4& backgroundColor);

    bool saveFramebufferAsPng(int width, int height, const std::string& filePath) const;
    bool captureFramebufferRgb(int width, int height,
                               std::vector<unsigned char>& pixels) const;

private:
    void ensureLayerTextures(int layerCount);
    void uploadLayerFillIfDirty(PaintLayer& layer, LayerGpuTexture& gpuTex);
    void drawStrokeList(const std::vector<std::vector<Vector3>>& strokes, float layerOpacity);
    void drawSingleStroke(const std::vector<Vector3>& pts, float opacityScale);
    void ensureCbnDynamicTexture(const ColorByNumberEngine& cbnEngine);

    bool initialized_;
    VAO* strokeVao_;
    VBO* strokeVbo_;
    Shader* strokeShader_;

    GLuint fillShaderProgram_;
    GLuint quadVao_;
    GLuint quadVbo_;

    GLuint cbnDynTex_ = 0;
    int cbnDynW_ = 0;
    int cbnDynH_ = 0;

    std::vector<LayerGpuTexture> layerTextures_;
};
