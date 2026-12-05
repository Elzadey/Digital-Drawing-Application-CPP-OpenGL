#include "Application.h"
#include "../AnimationModule/GifEncoder.h"
#include "../UI/AppTheme.h"
#include "../UI/ThumbCache.h"
#include <iostream>
#include <cmath>
#include <windows.h>
#include <shellapi.h>
#pragma comment(lib, "shell32.lib")
#include <Imgui/imgui.h>
#include <Imgui/backends/imgui_impl_glfw.h>
#include <Imgui/backends/imgui_impl_opengl3.h>

namespace {
    void appendSavedPngs(const std::string& directory,
                         const std::string& modeLabel,
                         std::vector<WorkItem>& recentWorks) {
        const std::string searchPattern = directory + "\\*.png";
        WIN32_FIND_DATAA findData;
        HANDLE hFind = FindFirstFileA(searchPattern.c_str(), &findData);
        if (hFind == INVALID_HANDLE_VALUE) return;

        do {
            if (!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                const std::string fileName = findData.cFileName;
                const std::string relativePath = directory + "\\" + fileName;
                char fullPath[MAX_PATH] = { 0 };
                GetFullPathNameA(relativePath.c_str(), MAX_PATH, fullPath, nullptr);
                WorkItem item;
                item.title = fileName;
                item.filePath = fullPath;
                item.modeLabel = modeLabel;
                recentWorks.push_back(item);
            }
        } while (FindNextFileA(hFind, &findData));
        FindClose(hFind);
    }

    bool ensureDirectory(const char* path) {
        if (CreateDirectoryA(path, nullptr)) return true;
        const DWORD error = GetLastError();
        if (error != ERROR_ALREADY_EXISTS) return false;
        const DWORD attributes = GetFileAttributesA(path);
        return attributes != INVALID_FILE_ATTRIBUTES &&
            (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
    }

    bool strokesDiffer(const std::vector<Vector3>& a, const std::vector<Vector3>& b) {
        if (a.size() != b.size()) return true;
        for (size_t i = 0; i < a.size(); ++i) {
            if (std::fabs(a[i].x - b[i].x) > 1e-6f ||
                std::fabs(a[i].y - b[i].y) > 1e-6f ||
                std::fabs(a[i].z - b[i].z) > 1e-6f ||
                std::fabs(a[i].R - b[i].R) > 1e-6f ||
                std::fabs(a[i].G - b[i].G) > 1e-6f ||
                std::fabs(a[i].B - b[i].B) > 1e-6f ||
                std::fabs(a[i].A - b[i].A) > 1e-6f ||
                std::fabs(a[i].PointSize - b[i].PointSize) > 1e-6f) {
                return true;
            }
        }
        return false;
    }
}

Application::Application()
    : window_(nullptr),
      windowWidth_(1280),
      windowHeight_(720),
      isArabic_(false),
      currentScreen_(AppScreen::Home),
      selectedCbnTemplate_(0),
      historyEngine_(120),
      statusTimer_(0.0f),
      currentMode_(PENCIL),
      isDrawingFreehand_(false),
      freehandSampleCounter_(0),
      isDrawingShape_(false),
      shapeStartNdcX_(0.0f),
      shapeStartNdcY_(0.0f),
      isMovingStroke_(false),
      movingStrokeIdx_(-1),
      lastMoveNdcX_(0.0f),
      lastMoveNdcY_(0.0f),
      isEditingPoint_(false),
      editingStrokeIdx_(-1),
      editingPointIdx_(-1),
      transformScaleX_(1.0f),
      transformScaleY_(1.0f),
      transformRotateDeg_(0.0f),
      repositionTargetX_(0.0f),
      repositionTargetY_(0.0f),
      editPointIndex_(0),
      growAmountNdc_(0.05f) {
    fillOptions_.tolerance = 0;
    fillOptions_.contiguous = true;
    fillOptions_.eightConnected = false;
    fillOptions_.antiGapFill = false;
    fillOptions_.alphaLock = false;
    fillOptions_.pattern = PatternType::None;
    fillOptions_.patternScale = 8;

    gradientSettings_.type = GradientType::Linear;
    gradientSettings_.startX = 0.15f;
    gradientSettings_.startY = 0.5f;
    gradientSettings_.endX = 0.85f;
    gradientSettings_.endY = 0.5f;
    gradientSettings_.stops.push_back({ 0.0f, Color4(0.1f, 0.4f, 0.9f, 1.0f) });
    gradientSettings_.stops.push_back({ 0.5f, Color4(0.95f, 0.5f, 0.1f, 1.0f) });
    gradientSettings_.stops.push_back({ 1.0f, Color4(0.9f, 0.15f, 0.25f, 1.0f) });

    ensureDirectory("Saved");
    ensureDirectory("Saved\\Animations");
    ensureDirectory("Saved\\FreeCanvas");
    ensureDirectory("Saved\\Coloring");
    appendSavedPngs("Saved\\FreeCanvas", "Free Canvas", recentWorks_);
    appendSavedPngs("Saved\\Coloring", "Color by Number", recentWorks_);
    appendSavedPngs("SavedWorks", "Legacy Saved PNG", recentWorks_);
}

Application::~Application() {
    cleanup();
}

void Application::setStatusNotice(const std::string& msg, float durationSec) {
    statusMessage_ = msg;
    statusTimer_ = durationSec;
}

void Application::clearFrameInteractionState() {
    historyEngine_.clear();
    selectionEngine_.clearSelection();
    isDrawingFreehand_ = false;
    activeFreehandStroke_.clear();
    freehandSampleCounter_ = 0;
    isDrawingShape_ = false;
    previewStroke_.clear();
    isMovingStroke_ = false;
    movingStrokeIdx_ = -1;
    moveBeforeStroke_.clear();
    isEditingPoint_ = false;
    editingStrokeIdx_ = -1;
    editingPointIdx_ = -1;
    editBeforeStroke_.clear();
}

void Application::goHome() {
    if (currentScreen_ == AppScreen::ColorByNumber) {
        animationEngine_.stop(cbnEngine_);
    }
    else {
        leaveFreeCanvas();
    }
    currentScreen_ = AppScreen::Home;
    isDrawingFreehand_ = false;
    isDrawingShape_ = false;
    previewStroke_.clear();
    appState_.navigate(ui::Screen::Login);   // back to the play card
}

void Application::leaveFreeCanvas() {
    if (currentScreen_ != AppScreen::FreeCanvas) return;

    animationEngine_.stop(layerEngine_);
    clearFrameInteractionState();
}

void Application::openFreeCanvas() {
    animationEngine_.activateTimeline(layerEngine_);
    if (animationEngine_.getFrameCount() == 0) {
        animationEngine_.addFrame(layerEngine_);
    }
    else {
        const int selectedIndex = animationEngine_.getSelectedFrameIndex();
        if (selectedIndex >= 0) {
            animationEngine_.selectFrame(static_cast<std::size_t>(selectedIndex), layerEngine_);
        }
    }
    currentScreen_ = AppScreen::FreeCanvas;
    appState_.navigate(ui::Screen::DrawingBoard);
}

void Application::openColorByNumber(int templateIdx) {
    leaveFreeCanvas();
    selectedCbnTemplate_ = templateIdx;
    cbnEngine_.loadTemplate(templateIdx);
    currentScreen_ = AppScreen::ColorByNumber;
    syncColoringAnimationArtwork();
    appState_.navigate(ui::Screen::ColoringBoard);
}

void Application::selectCbnTemplate(int templateIdx) {
    selectedCbnTemplate_ = templateIdx;
    cbnEngine_.loadTemplate(templateIdx);
    syncColoringAnimationArtwork();
    setStatusNotice("Loaded template: " + cbnEngine_.getTemplate().name, 2.5f);
}

void Application::resetCbnProgress() {
    cbnEngine_.resetProgress();
    if (currentScreen_ == AppScreen::ColorByNumber) {
        animationEngine_.captureCurrentFrame(cbnEngine_);
    }
    setStatusNotice("Color by Number progress reset.", 2.0f);
}

void Application::syncColoringAnimationArtwork() {
    const CbnTemplate& currentTemplate = cbnEngine_.getTemplate();
    const std::string identity = currentTemplate.sourcePath.empty()
        ? "builtin:" + std::to_string(cbnEngine_.getTemplateIndex())
        : currentTemplate.sourcePath;
    if (identity == coloringAnimationArtwork_) return;

    coloringAnimationArtwork_ = identity;
    animationEngine_.resetColoringTimeline(cbnEngine_);
    historyEngine_.clear();
    selectionEngine_.clearSelection();
}

void Application::openSavedWork(int workIdx) {
    if (workIdx < 0 || workIdx >= static_cast<int>(recentWorks_.size())) return;
    const WorkItem& item = recentWorks_[workIdx];
    setStatusNotice("Saved file path: " + item.filePath, 4.0f);
    std::cout << "Work file: " << item.filePath << "\n";
    // Open the saved picture in the default image viewer.
    ShellExecuteA(nullptr, "open", item.filePath.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

void Application::removeSavedWork(int workIdx) {
    if (workIdx < 0 || workIdx >= static_cast<int>(recentWorks_.size())) return;
    recentWorks_.erase(recentWorks_.begin() + workIdx);
    setStatusNotice("Removed from recent list.", 2.0f);
}

bool Application::initWindowAndGraphics() {
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW\n";
        return false;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    window_ = glfwCreateWindow(windowWidth_, windowHeight_, "Paint Studio", nullptr, nullptr);
    if (!window_) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(window_);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD\n";
        return false;
    }

    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    eventManager_.attachToWindow(window_, this);

    if (!renderingEngine_.initialize("default.vert", "default.frag")) {
        std::cerr << "Failed to initialize RenderingEngine\n";
        return false;
    }

    int fbW = 0, fbH = 0;
    glfwGetFramebufferSize(window_, &fbW, &fbH);
    layerEngine_.ensureAllFillBuffers(fbW, fbH);

    return true;
}

void Application::initImGui() {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    (void)io;
    ImGui::StyleColorsDark();
    ui::theme::loadFonts();   // Fredoka/Nunito from .\fonts if present, else Segoe UI
    ui::theme::apply();       // sticker theme for every screen
    ImGui_ImplGlfw_InitForOpenGL(window_, true);
    ImGui_ImplOpenGL3_Init("#version 330");
}

void Application::shutdownImGui() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

void Application::cleanup() {
    renderingEngine_.shutdown();
    if (window_) {
        glfwDestroyWindow(window_);
        window_ = nullptr;
    }
    glfwTerminate();
}

void Application::handleResize(int width, int height) {
    windowWidth_ = width;
    windowHeight_ = height;
    glViewport(0, 0, width, height);

    int fbW = 0, fbH = 0;
    glfwGetFramebufferSize(window_, &fbW, &fbH);
    layerEngine_.ensureAllFillBuffers(fbW, fbH);
}

void Application::handleKeyPress(int key, int mods) {
    if (currentScreen_ != AppScreen::FreeCanvas) return;

    if (key == GLFW_KEY_Z && (mods & GLFW_MOD_CONTROL) != 0) {
        performUndo();
        if (animationEngine_.isPlaying()) {
            animationEngine_.captureCurrentFrame(layerEngine_);
        }
    }
    else if (key == GLFW_KEY_Y && (mods & GLFW_MOD_CONTROL) != 0) {
        performRedo();
        if (animationEngine_.isPlaying()) {
            animationEngine_.captureCurrentFrame(layerEngine_);
        }
    }
    else if (key == GLFW_KEY_BACKSPACE) {
        if ((mods & GLFW_MOD_SHIFT) != 0) {
            performRedo();
        }
        else {
            performUndo();
        }
        if (animationEngine_.isPlaying()) {
            animationEngine_.captureCurrentFrame(layerEngine_);
        }
    }
}

void Application::selectToolMode(int nextMode) {
    if (currentMode_ == ERASER && nextMode != ERASER) {
        colorManager_.setActiveColor(colorManager_.getPreviousColor());
        brushEngine_.setBrushType(BrushType::Pencil);
    }
    if (currentMode_ != ERASER && nextMode == ERASER) {
        colorManager_.setPreviousColor(colorManager_.getActiveColor());
        colorManager_.setActiveColor(Color4(1.0f, 1.0f, 1.0f, 1.0f));
        brushEngine_.setBrushType(BrushType::Eraser);
    }
    if (nextMode == PENCIL && brushEngine_.getBrushType() == BrushType::Eraser) {
        brushEngine_.setBrushType(BrushType::Pencil);
    }
    if (nextMode == BRUSH_MODE && brushEngine_.getBrushType() == BrushType::Eraser) {
        brushEngine_.setBrushType(BrushType::HardBrush);
    }

    currentMode_ = nextMode;
    isDrawingFreehand_ = false;
    activeFreehandStroke_.clear();
    isDrawingShape_ = false;
    previewStroke_.clear();
    isMovingStroke_ = false;
    movingStrokeIdx_ = -1;
    isEditingPoint_ = false;
    editingStrokeIdx_ = -1;
    editingPointIdx_ = -1;
}

void Application::recordStrokeCreated(int layerIdx, int strokeIdx, const std::vector<Vector3>& pts) {
    HistoryCommand cmd;
    cmd.type = HistoryActionType::StrokeAdd;
    cmd.layerIndex = layerIdx;
    cmd.strokeIndex = strokeIdx;
    cmd.afterStroke = pts;
    historyEngine_.recordCommand(cmd);
}

void Application::recordStrokeModified(int layerIdx, int strokeIdx, const std::vector<Vector3>& beforePts, const std::vector<Vector3>& afterPts) {
    HistoryCommand cmd;
    cmd.type = HistoryActionType::StrokeModify;
    cmd.layerIndex = layerIdx;
    cmd.strokeIndex = strokeIdx;
    cmd.beforeStroke = beforePts;
    cmd.afterStroke = afterPts;
    historyEngine_.recordCommand(cmd);
}

void Application::recordFillSnapshot(int layerIdx, const std::vector<unsigned char>& beforeBuf) {
    PaintLayer* layer = layerEngine_.getLayer(layerIdx);
    if (!layer) return;

    HistoryCommand cmd;
    cmd.type = HistoryActionType::FillChange;
    cmd.layerIndex = layerIdx;
    cmd.useSparseFillPatch = false;
    cmd.beforeFillSnapshot = beforeBuf;
    cmd.afterFillSnapshot = layer->fillBuffer;
    cmd.fillWidth = layer->fillWidth;
    cmd.fillHeight = layer->fillHeight;
    historyEngine_.recordCommand(cmd);
}

void Application::applyStrokeState(int layerIndex, int strokeIndex, const std::vector<Vector3>& vertices, bool removeStroke) {
    PaintLayer* layer = layerEngine_.getLayer(layerIndex);
    if (!layer || strokeIndex < 0) return;

    if (static_cast<int>(layer->strokes.size()) <= strokeIndex) {
        layer->strokes.resize(static_cast<size_t>(strokeIndex) + 1);
    }

    if (removeStroke) {
        layer->strokes[strokeIndex].clear();
    }
    else {
        layer->strokes[strokeIndex] = vertices;
    }
}

void Application::applyFillState(int layerIndex, int width, int height,
                                 const std::vector<PixelPatch>& patches, bool usePatch, bool applyAfter,
                                 const std::vector<unsigned char>& snapshot) {
    PaintLayer* layer = layerEngine_.getLayer(layerIndex);
    if (!layer) return;

    if (usePatch) {
        for (size_t i = 0; i < patches.size(); ++i) {
            const PixelPatch& p = patches[i];
            if (p.x < 0 || p.x >= layer->fillWidth || p.y < 0 || p.y >= layer->fillHeight) continue;
            int idx = (p.y * layer->fillWidth + p.x) * 4;
            if (applyAfter) {
                layer->fillBuffer[idx]     = p.newR;
                layer->fillBuffer[idx + 1] = p.newG;
                layer->fillBuffer[idx + 2] = p.newB;
                layer->fillBuffer[idx + 3] = p.newA;
            }
            else {
                layer->fillBuffer[idx]     = p.oldR;
                layer->fillBuffer[idx + 1] = p.oldG;
                layer->fillBuffer[idx + 2] = p.oldB;
                layer->fillBuffer[idx + 3] = p.oldA;
            }
        }
    }
    else {
        layer->fillBuffer = snapshot;
        layer->fillWidth = width;
        layer->fillHeight = height;
    }
    layer->fillDirty = true;
}

void Application::applyLayerPropsState(int layerIndex, const std::string& name, bool visible,
                                       float opacity, bool alphaLock) {
    PaintLayer* layer = layerEngine_.getLayer(layerIndex);
    if (!layer) return;
    layer->name = name;
    layer->visible = visible;
    layer->opacity = opacity;
    layer->alphaLock = alphaLock;
    layer->fillDirty = true;
}

void Application::performUndo() {
    historyEngine_.undo(*this);
}

void Application::performRedo() {
    historyEngine_.redo(*this);
}

void Application::performClearAll() {
    layerEngine_.clearAllLayers();
    selectionEngine_.clearSelection();
    historyEngine_.clear();
    previewStroke_.clear();
    activeFreehandStroke_.clear();
    isDrawingShape_ = false;
    isDrawingFreehand_ = false;
    setStatusNotice("Canvas cleared.", 2.0f);
}

void Application::performSavePng() {
    if (currentScreen_ != AppScreen::FreeCanvas &&
        currentScreen_ != AppScreen::ColorByNumber) {
        setStatusNotice("Save PNG is only available in a creative workspace.");
        return;
    }

    int fbW = 0, fbH = 0;
    glfwGetFramebufferSize(window_, &fbW, &fbH);

    if (currentScreen_ == AppScreen::FreeCanvas) {
        renderingEngine_.renderScene(layerEngine_, colorManager_.getBackgroundColor(),
                                       previewStroke_.empty() ? nullptr : &previewStroke_,
                                       (currentMode_ == BRUSH_MODE || currentMode_ == PENCIL) ? brushEngine_.getOpacity() : 1.0f);
    }
    else if (currentScreen_ == AppScreen::ColorByNumber) {
        renderingEngine_.renderColorByNumberScene(cbnEngine_, colorManager_.getBackgroundColor());
    }

    const bool isColoring = currentScreen_ == AppScreen::ColorByNumber;
    const char* outputDirectory = isColoring ? "Saved\\Coloring" : "Saved\\FreeCanvas";
    if (!ensureDirectory("Saved") || !ensureDirectory(outputDirectory)) {
        setStatusNotice("Save failed: could not create the Saved output folder.", 4.0f);
        std::cerr << "Could not create output folder: " << outputDirectory << "\n";
        return;
    }

    const std::string prefix = isColoring ? "Coloring_" : "FreeCanvas_";
    int fileNumber = 1;
    std::string fileName;
    std::string relPath;
    do {
        fileName = prefix + std::to_string(fileNumber) + ".png";
        relPath = std::string(outputDirectory) + "\\" + fileName;
        ++fileNumber;
    } while (GetFileAttributesA(relPath.c_str()) != INVALID_FILE_ATTRIBUTES);

    bool ok = renderingEngine_.saveFramebufferAsPng(fbW, fbH, relPath);
    if (ok) {
        char fullBuf[MAX_PATH] = { 0 };
        GetFullPathNameA(relPath.c_str(), MAX_PATH, fullBuf, nullptr);
        std::string absPath(fullBuf);

        WorkItem item;
        item.title = fileName;
        item.filePath = absPath;
        item.modeLabel = isColoring ? "Color by Number" : "Free Canvas";
        recentWorks_.push_back(item);

        std::string msg = "Saved! -> " + relPath;
        setStatusNotice(msg, 4.0f);
        std::cout << "Saved to: " << absPath << " (" << fbW << "x" << fbH << ")\n";
    }
    else {
        setStatusNotice("Save failed!", 3.5f);
        std::cerr << "Failed to save PNG\n";
    }
}

void Application::performSaveGif() {
    int fbW = 0;
    int fbH = 0;
    glfwGetFramebufferSize(window_, &fbW, &fbH);
    const std::size_t frameCount = animationEngine_.getFrameCount();
    const int selectedFrame = animationEngine_.getSelectedFrameIndex();
    if (fbW <= 0 || fbH <= 0 || frameCount == 0 || selectedFrame < 0) {
        setStatusNotice("Cannot export GIF: the animation has no frames or the window size is invalid.");
        return;
    }

    animationEngine_.pause();
    if (currentScreen_ == AppScreen::FreeCanvas) {
        animationEngine_.captureCurrentFrame(layerEngine_);
    }
    else {
        animationEngine_.captureCurrentFrame(cbnEngine_);
    }

    if (!ensureDirectory("Saved") || !ensureDirectory("Saved\\Animations")) {
        setStatusNotice("GIF export failed: could not create the Saved\\Animations folder.", 5.0f);
        std::cerr << "Could not create Saved\\Animations output folder.\n";
        return;
    }

    int fileNumber = 1;
    std::string fileName;
    std::string relativePath;
    do {
        fileName = "Animation_" + std::to_string(fileNumber) + ".gif";
        relativePath = "Saved\\Animations\\" + fileName;
        ++fileNumber;
    } while (GetFileAttributesA(relativePath.c_str()) != INVALID_FILE_ATTRIBUTES);

    bool exportSucceeded = false;
    std::string errorMessage;
    {
        animation::GifWriter writer;
        const int delayCentiseconds =
            (100 + animationEngine_.getFramesPerSecond() / 2) /
            animationEngine_.getFramesPerSecond();
        if (!writer.open(relativePath, fbW, fbH, delayCentiseconds, &errorMessage)) {
            std::cerr << "Failed to start GIF export: " << errorMessage << "\n";
        }
        else {
            std::vector<unsigned char> pixels;
            bool framesSucceeded = true;
            for (std::size_t i = 0; i < frameCount; ++i) {
                const bool selected = currentScreen_ == AppScreen::FreeCanvas
                    ? animationEngine_.selectFrame(i, layerEngine_)
                    : animationEngine_.selectFrame(i, cbnEngine_);
                if (!selected) {
                    errorMessage = "Could not select an animation frame.";
                    framesSucceeded = false;
                    break;
                }

                if (currentScreen_ == AppScreen::FreeCanvas) {
                    renderingEngine_.renderScene(
                        layerEngine_, colorManager_.getBackgroundColor());
                }
                else {
                    renderingEngine_.renderColorByNumberScene(
                        cbnEngine_, Color4(0.96f, 0.96f, 0.98f, 1.0f));
                }

                if (!renderingEngine_.captureFramebufferRgb(fbW, fbH, pixels) ||
                    !writer.writeFrame(pixels, &errorMessage)) {
                    if (errorMessage.empty()) {
                        errorMessage = "Could not capture a rendered animation frame.";
                    }
                    framesSucceeded = false;
                    break;
                }
            }

            const bool restored = currentScreen_ == AppScreen::FreeCanvas
                ? animationEngine_.selectFrame(
                    static_cast<std::size_t>(selectedFrame), layerEngine_)
                : animationEngine_.selectFrame(
                    static_cast<std::size_t>(selectedFrame), cbnEngine_);
            if (!restored) {
                errorMessage = "Could not restore the selected animation frame.";
                framesSucceeded = false;
            }
            if (currentScreen_ == AppScreen::FreeCanvas) {
                clearFrameInteractionState();
            }
            else {
                historyEngine_.clear();
                selectionEngine_.clearSelection();
            }

            if (framesSucceeded) {
                exportSucceeded = writer.close(&errorMessage);
            }
        }
    }

    if (!exportSucceeded) {
        DeleteFileA(relativePath.c_str());
        const std::string message = errorMessage.empty()
            ? "GIF export failed."
            : "GIF export failed: " + errorMessage;
        setStatusNotice(message, 5.0f);
        std::cerr << message << "\n";
        return;
    }

    setStatusNotice("Saved GIF -> " + relativePath, 4.0f);
    std::cout << "Saved animation GIF to: " << relativePath
              << " (" << fbW << "x" << fbH << ", " << frameCount << " frames)\n";
}

void Application::performSolidFill() {
    PaintLayer* layer = layerEngine_.getActiveLayer();
    if (!layer) return;
    std::vector<unsigned char> beforeBuf;
    if (coloringEngine_.solidFillLayer(*layer, colorManager_.getActiveColor(),
                                       fillOptions_.alphaLock || layer->alphaLock, &beforeBuf)) {
        recordFillSnapshot(layerEngine_.getActiveLayerIndex(), beforeBuf);
    }
}

void Application::performReplaceColor() {
    PaintLayer* layer = layerEngine_.getActiveLayer();
    if (!layer) return;
    std::vector<unsigned char> beforeBuf;
    if (coloringEngine_.replaceColorInLayer(*layer, colorManager_.getPreviousColor(),
                                          colorManager_.getActiveColor(),
                                          fillOptions_.tolerance,
                                          fillOptions_.alphaLock || layer->alphaLock, &beforeBuf)) {
        recordFillSnapshot(layerEngine_.getActiveLayerIndex(), beforeBuf);
    }
}

void Application::performApplyGradient() {
    PaintLayer* layer = layerEngine_.getActiveLayer();
    if (!layer) return;
    std::vector<unsigned char> beforeBuf;
    if (coloringEngine_.applyGradientToLayer(*layer, gradientSettings_,
                                             fillOptions_.alphaLock || layer->alphaLock, &beforeBuf)) {
        recordFillSnapshot(layerEngine_.getActiveLayerIndex(), beforeBuf);
    }
}

void Application::performTransformSelected() {
    PaintLayer* layer = layerEngine_.getActiveLayer();
    if (!layer) return;

    const std::vector<int>& sel = selectionEngine_.getSelectedStrokeIndices();
    int layerIdx = layerEngine_.getActiveLayerIndex();

    for (size_t i = 0; i < sel.size(); ++i) {
        int sIdx = sel[i];
        if (sIdx < 0 || sIdx >= static_cast<int>(layer->strokes.size())) continue;
        std::vector<Vector3> beforePts = layer->strokes[sIdx];
        if (beforePts.empty()) continue;

        transformationEngine_.scalePoints(layer->strokes[sIdx], transformScaleX_, transformScaleY_, 0.0f, 0.0f, true);
        transformationEngine_.rotatePoints(layer->strokes[sIdx], transformRotateDeg_, windowWidth_, windowHeight_, 0.0f, 0.0f, true);
        if (repositionTargetX_ != 0.0f || repositionTargetY_ != 0.0f) {
            transformationEngine_.repositionPointsToCenter(layer->strokes[sIdx], repositionTargetX_, repositionTargetY_);
        }

        recordStrokeModified(layerIdx, sIdx, beforePts, layer->strokes[sIdx]);
    }
}

void Application::performGrowSelection() {
    PaintLayer* layer = layerEngine_.getActiveLayer();
    if (!layer) return;
    selectionEngine_.growSelection(layer->strokes, growAmountNdc_);
}

void Application::performInsertMidpoint() {
    PaintLayer* layer = layerEngine_.getActiveLayer();
    if (!layer) return;
    const std::vector<int>& sel = selectionEngine_.getSelectedStrokeIndices();
    if (sel.empty()) return;
    int sIdx = sel.back();
    if (sIdx < 0 || sIdx >= static_cast<int>(layer->strokes.size())) return;

    std::vector<Vector3> beforePts = layer->strokes[sIdx];
    if (shapeEngine_.insertMidpoint(layer->strokes[sIdx], editPointIndex_)) {
        recordStrokeModified(layerEngine_.getActiveLayerIndex(), sIdx, beforePts, layer->strokes[sIdx]);
    }
}

void Application::updateInputAndTools(bool pointerOverUi) {
    if (currentScreen_ == AppScreen::Home) return;

    float ndcX = 0.0f, ndcY = 0.0f;
    eventManager_.getMouseNdc(windowWidth_, windowHeight_, ndcX, ndcY);
    bool leftPressed = eventManager_.isLeftMouseDown();
    bool leftJustPressed = eventManager_.wasLeftMouseJustPressed();
    bool leftJustReleased = eventManager_.wasLeftMouseJustReleased();

    if (currentScreen_ == AppScreen::ColorByNumber) {
        if (leftJustPressed && !pointerOverUi) {
            bool filled = cbnEngine_.tryFillAt(ndcX, ndcY, true);
            if (filled) {
                setStatusNotice("Colored section! Progress: " +
                                std::to_string(static_cast<int>(cbnEngine_.getCompletionPercent())) + "%", 2.0f);
            }
            else {
                setStatusNotice("Pick the matching number color for this area.", 2.0f);
            }
        }
        return;
    }

    PaintLayer* layer = layerEngine_.getActiveLayer();
    if (!layer) return;

    int activeLayerIdx = layerEngine_.getActiveLayerIndex();
    drawingEngine_.applyGridSnap(ndcX, ndcY);

    bool isShapeTool = (currentMode_ == LINE || currentMode_ == RECTANGLE ||
                        currentMode_ == CIRCLE || currentMode_ == ELLIPSE ||
                        currentMode_ == TRIANGLE || currentMode_ == POLYGON ||
                        currentMode_ == ARC || currentMode_ == POLYLINE ||
                        currentMode_ == BEZIER);

    if (currentMode_ == EYEDROPPER_TOOL) {
        if (leftJustPressed && !pointerOverUi) {
            int fbW = 0, fbH = 0;
            glfwGetFramebufferSize(window_, &fbW, &fbH);
            if (fbW > 0 && fbH > 0) {
                std::vector<unsigned char> rgb(static_cast<size_t>(fbW) * fbH * 3);
                glPixelStorei(GL_PACK_ALIGNMENT, 1);
                glReadPixels(0, 0, fbW, fbH, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
                int px = static_cast<int>((eventManager_.getMouseX() / static_cast<float>(windowWidth_ > 0 ? windowWidth_ : 1)) * fbW);
                int py = static_cast<int>((eventManager_.getMouseY() / static_cast<float>(windowHeight_ > 0 ? windowHeight_ : 1)) * fbH);
                colorManager_.pickColorFromRgbBuffer(rgb.data(), fbW, fbH, px, py, true, true);
            }
        }
        return;
    }

    if (currentMode_ == BUCKET) {
        if (leftJustPressed && !pointerOverUi) {
            int fbW = 0, fbH = 0;
            glfwGetFramebufferSize(window_, &fbW, &fbH);
            if (fbW > 0 && fbH > 0) {
                std::vector<unsigned char> rgb(static_cast<size_t>(fbW) * fbH * 3);
                glPixelStorei(GL_PACK_ALIGNMENT, 1);
                glReadPixels(0, 0, fbW, fbH, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());

                int px = static_cast<int>((eventManager_.getMouseX() / static_cast<float>(windowWidth_ > 0 ? windowWidth_ : 1)) * fbW);
                int py = static_cast<int>((eventManager_.getMouseY() / static_cast<float>(windowHeight_ > 0 ? windowHeight_ : 1)) * fbH);

                FillOptions opts = fillOptions_;
                opts.alphaLock = opts.alphaLock || layer->alphaLock;

                std::vector<unsigned char> beforeBuf;
                if (coloringEngine_.floodFillLayer(*layer, rgb.data(), fbW, fbH, px, py,
                                                   colorManager_.getActiveColor(), opts, &beforeBuf)) {
                    recordFillSnapshot(activeLayerIdx, beforeBuf);
                }
            }
        }
        return;
    }

    if (currentMode_ == MOVE_TOOL) {
        if (leftJustPressed && !pointerOverUi) {
            int hitIdx = selectionEngine_.findStrokeAt(layer->strokes, ndcX, ndcY, 0.10f);
            if (hitIdx >= 0) {
                isMovingStroke_ = true;
                movingStrokeIdx_ = hitIdx;
                lastMoveNdcX_ = ndcX;
                lastMoveNdcY_ = ndcY;
                moveBeforeStroke_ = layer->strokes[hitIdx];
                selectionEngine_.selectSingleStroke(hitIdx);
            }
        }
        if (leftPressed && isMovingStroke_ && movingStrokeIdx_ >= 0) {
            float dx = ndcX - lastMoveNdcX_;
            float dy = ndcY - lastMoveNdcY_;
            if (dx != 0.0f || dy != 0.0f) {
                transformationEngine_.movePoints(layer->strokes[movingStrokeIdx_], dx, dy);
                lastMoveNdcX_ = ndcX;
                lastMoveNdcY_ = ndcY;
            }
        }
        if (leftJustReleased && isMovingStroke_) {
            if (movingStrokeIdx_ >= 0 && strokesDiffer(layer->strokes[movingStrokeIdx_], moveBeforeStroke_)) {
                recordStrokeModified(activeLayerIdx, movingStrokeIdx_, moveBeforeStroke_, layer->strokes[movingStrokeIdx_]);
            }
            isMovingStroke_ = false;
            movingStrokeIdx_ = -1;
            moveBeforeStroke_.clear();
        }
        return;
    }

    if (currentMode_ == SELECT_TOOL) {
        if (leftJustPressed && !pointerOverUi) {
            shapeStartNdcX_ = ndcX;
            shapeStartNdcY_ = ndcY;
            isDrawingShape_ = true;
            selectionEngine_.setSelectionRect(ndcX, ndcY, ndcX, ndcY);
        }
        if (leftPressed && isDrawingShape_) {
            selectionEngine_.setSelectionRect(shapeStartNdcX_, shapeStartNdcY_, ndcX, ndcY);
            previewStroke_ = shapeEngine_.generateShape(RECTANGLE, shapeStartNdcX_, shapeStartNdcY_,
                                                         ndcX, ndcY, Color4(0.1f, 0.6f, 1.0f, 0.9f),
                                                         2.0f, windowWidth_, windowHeight_);
        }
        if (leftJustReleased && isDrawingShape_) {
            selectionEngine_.selectStrokesInRect(layer->strokes, shapeStartNdcX_, shapeStartNdcY_, ndcX, ndcY, false);
            previewStroke_.clear();
            isDrawingShape_ = false;
        }
        return;
    }

    if (currentMode_ == EDIT_SHAPE_TOOL) {
        if (leftJustPressed && !pointerOverUi) {
            int hitStroke = selectionEngine_.findStrokeAt(layer->strokes, ndcX, ndcY, 0.10f);
            if (hitStroke >= 0) {
                int ptIdx = shapeEngine_.findNearestPointIndex(layer->strokes[hitStroke], ndcX, ndcY, 0.10f);
                if (ptIdx >= 0) {
                    isEditingPoint_ = true;
                    editingStrokeIdx_ = hitStroke;
                    editingPointIdx_ = ptIdx;
                    editBeforeStroke_ = layer->strokes[hitStroke];
                    selectionEngine_.selectSingleStroke(hitStroke);
                }
            }
        }
        if (leftPressed && isEditingPoint_ && editingStrokeIdx_ >= 0) {
            shapeEngine_.movePointAtIndex(layer->strokes[editingStrokeIdx_], editingPointIdx_, ndcX, ndcY);
        }
        if (leftJustReleased && isEditingPoint_) {
            if (editingStrokeIdx_ >= 0 && strokesDiffer(layer->strokes[editingStrokeIdx_], editBeforeStroke_)) {
                recordStrokeModified(activeLayerIdx, editingStrokeIdx_, editBeforeStroke_, layer->strokes[editingStrokeIdx_]);
            }
            isEditingPoint_ = false;
            editingStrokeIdx_ = -1;
            editingPointIdx_ = -1;
            editBeforeStroke_.clear();
        }
        return;
    }

    if (!isShapeTool) {
        if (leftPressed && !pointerOverUi) {
            if (!isDrawingFreehand_) {
                isDrawingFreehand_ = true;
                activeFreehandStroke_.clear();
                freehandSampleCounter_ = 0;
            }

            float dx = activeFreehandStroke_.empty() ? 0.0f : (ndcX - activeFreehandStroke_.back().x);
            float dy = activeFreehandStroke_.empty() ? 0.0f : (ndcY - activeFreehandStroke_.back().y);
            float thickness = brushEngine_.computeSampleThickness(dx, dy);
            Color4 sampleCol = brushEngine_.computeSampleColor(
                colorManager_.getActiveColor(), colorManager_.getBackgroundColor(), freehandSampleCounter_++);

            if (activeFreehandStroke_.empty() ||
                activeFreehandStroke_.back().x != ndcX ||
                activeFreehandStroke_.back().y != ndcY) {
                activeFreehandStroke_.push_back(Vector3(ndcX, ndcY, 0.0f, sampleCol, thickness));
            }

            previewStroke_ = brushEngine_.smoothStroke(activeFreehandStroke_);
        }
        if (leftJustReleased && isDrawingFreehand_) {
            std::vector<Vector3> finalStroke = brushEngine_.smoothStroke(activeFreehandStroke_);
            if (!finalStroke.empty()) {
                std::vector<std::vector<Vector3>> expanded = drawingEngine_.expandWithSymmetry(finalStroke);
                for (size_t k = 0; k < expanded.size(); ++k) {
                    if (expanded[k].empty()) continue;
                    int newIdx = static_cast<int>(layer->strokes.size());
                    layer->strokes.push_back(expanded[k]);
                    recordStrokeCreated(activeLayerIdx, newIdx, expanded[k]);
                }
            }
            activeFreehandStroke_.clear();
            previewStroke_.clear();
            isDrawingFreehand_ = false;
        }
    }
    else {
        if (leftPressed && !pointerOverUi) {
            if (!isDrawingShape_) {
                isDrawingShape_ = true;
                shapeStartNdcX_ = ndcX;
                shapeStartNdcY_ = ndcY;
            }
            previewStroke_ = shapeEngine_.generateShape(currentMode_, shapeStartNdcX_, shapeStartNdcY_,
                                                        ndcX, ndcY, colorManager_.getActiveColor(),
                                                        brushEngine_.getSize(), windowWidth_, windowHeight_);
        }
        if (leftJustReleased && isDrawingShape_) {
            if (!previewStroke_.empty()) {
                std::vector<std::vector<Vector3>> expanded = drawingEngine_.expandWithSymmetry(previewStroke_);
                for (size_t k = 0; k < expanded.size(); ++k) {
                    if (expanded[k].empty()) continue;
                    int newIdx = static_cast<int>(layer->strokes.size());
                    layer->strokes.push_back(expanded[k]);
                    recordStrokeCreated(activeLayerIdx, newIdx, expanded[k]);
                }
            }
            previewStroke_.clear();
            isDrawingShape_ = false;
        }
    }
}

void Application::renderUi() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    appState_.tick(ImGui::GetIO().DeltaTime);
    ui::ThumbCache::get().beginFrame();

    if (appState_.isWorkspace()) {
        ui::TopBarContext topBar{
            currentScreen_ == AppScreen::FreeCanvas,   // undo/redo only on the free canvas
            statusMessage_,
            statusTimer_,
            &Application::cbGoHome,
            &Application::cbSavePng,
            &Application::cbUndo,
            &Application::cbRedo,
            this
        };
        workspaceUi_.renderTopBar(windowWidth_, topBar);
    }

    if (!appState_.isWorkspace()) {
        appState_.isArabic = isArabic_;
        switch (appState_.current()) {
        case ui::Screen::Splash:
            splashScreen_.render(appState_, windowWidth_, windowHeight_);
            break;
        case ui::Screen::Login: {
            ui::LoginContext loginCtx;
            loginCtx.onPlay = &Application::cbPlay;
            loginCtx.userData = this;
            loginScreen_.render(appState_, windowWidth_, windowHeight_, loginCtx);
            break;
        }
        case ui::Screen::ColorTogether:
        case ui::Screen::Gallery: {
            ui::ColorTogetherContext ctCtx{
                cbnEngine_,
                &Application::cbOpenDrawing,
                this
            };
            colorTogetherScreen_.render(appState_, windowWidth_, windowHeight_, ctCtx);
            break;
        }
        default: {
            ui::HomeContext homeCtx{
                recentWorks_,
                &Application::cbColorTogether,
                &Application::cbDrawTogether,
                &Application::cbNewProject,
                &Application::cbOpenSavedWork,
                &Application::cbRemoveWork,
                this
            };
            homeScreen_.render(appState_, windowWidth_, windowHeight_, homeCtx);
            break;
        }
        }
        isArabic_ = appState_.isArabic;
    }
    else if (currentScreen_ == AppScreen::ColorByNumber) {
        ColorByNumberUiContext cbnCtx{
            isArabic_,
            cbnEngine_,
            &Application::cbSelectCbnTemplate,
            &Application::cbResetCbnProgress,
            &Application::cbSavePng,
            &Application::cbGoHome,
            this
        };
        mainWindow_.renderColorByNumberPanel(windowWidth_, cbnCtx);
        syncColoringAnimationArtwork();
        if (animationPanel_.render(animationEngine_, cbnEngine_)) {
            historyEngine_.clear();
            selectionEngine_.clearSelection();
        }
        if (animationPanel_.consumeGifExportRequest()) {
            performSaveGif();
        }
        animationEngine_.captureCurrentFrame(cbnEngine_);
    }
    else {
        bool isEraser = (currentMode_ == ERASER);

        ToolPanelContext toolCtx{
            isArabic_,
            currentMode_,
            brushEngine_,
            shapeEngine_,
            drawingEngine_,
            selectionEngine_,
            transformScaleX_,
            transformScaleY_,
            transformRotateDeg_,
            repositionTargetX_,
            repositionTargetY_,
            editPointIndex_,
            growAmountNdc_,
            &Application::cbSelectMode,
            &Application::cbApplyTransform,
            &Application::cbApplyGrowSelection,
            &Application::cbInsertMidpoint,
            this
        };

        ColorPanelContext colorCtx{
            isArabic_,
            colorManager_,
            fillOptions_,
            gradientSettings_,
            isEraser,
            &Application::cbSolidFill,
            &Application::cbReplaceColor,
            &Application::cbApplyGradient,
            this
        };

        LayerPanelContext layerCtx{
            isArabic_,
            layerEngine_,
            historyEngine_,
            &Application::cbUndo,
            &Application::cbRedo,
            &Application::cbClearAll,
            &Application::cbSavePng,
            this
        };

        // Left icon toolbar + right icon-tabbed sidebar (the Animation tab hosts the timeline).
        workspaceUi_.render(windowWidth_, windowHeight_, toolCtx, colorCtx, layerCtx,
                            &Application::cbRenderAnimationTab, this);
    }

    if (animationEngine_.isPlaying()) {
        const bool pointerEditingCanvas =
            eventManager_.isLeftMouseDown() &&
            !ImGui::GetIO().WantCaptureMouse;
        const bool pointerReleased =
            eventManager_.wasLeftMouseJustReleased() &&
            !ImGui::GetIO().WantCaptureMouse;
        const bool pointerEditingUi =
            ImGui::GetIO().WantCaptureMouse &&
            (eventManager_.isLeftMouseDown() ||
             eventManager_.wasLeftMouseJustPressed() ||
             eventManager_.wasLeftMouseJustReleased());
        if (ImGui::IsAnyItemActive() || pointerEditingUi ||
            pointerEditingCanvas || pointerReleased) {
            if (currentScreen_ == AppScreen::FreeCanvas) {
                animationEngine_.captureCurrentFrame(layerEngine_);
            }
            else if (currentScreen_ == AppScreen::ColorByNumber) {
                animationEngine_.captureCurrentFrame(cbnEngine_);
            }
        }
    }
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

int Application::run() {
    if (!initWindowAndGraphics()) {
        return -1;
    }
    initImGui();

    ImGuiIO& io = ImGui::GetIO();
    double lastTime = glfwGetTime();

    while (!glfwWindowShouldClose(window_)) {
        double now = glfwGetTime();
        float dt = static_cast<float>(now - lastTime);
        lastTime = now;
        if (statusTimer_ > 0.0f) {
            statusTimer_ -= dt;
            if (statusTimer_ < 0.0f) statusTimer_ = 0.0f;
        }

        eventManager_.beginFrame(window_);
        bool pointerOverUi = io.WantCaptureMouse;

        if (currentScreen_ == AppScreen::FreeCanvas) {
            const bool canvasGestureInProgress =
                !pointerOverUi &&
                (eventManager_.isLeftMouseDown() ||
                 eventManager_.wasLeftMouseJustReleased() ||
                 isDrawingFreehand_ || isDrawingShape_ ||
                 isMovingStroke_ || isEditingPoint_);
            if (canvasGestureInProgress) {
                animationEngine_.deferPlaybackUpdate();
            }
            else if (animationEngine_.update(layerEngine_)) {
                clearFrameInteractionState();
            }
            updateInputAndTools(pointerOverUi);
        }
        else if (currentScreen_ == AppScreen::ColorByNumber) {
            if (animationEngine_.update(cbnEngine_)) {
                historyEngine_.clear();
                selectionEngine_.clearSelection();
            }
            updateInputAndTools(pointerOverUi);
        }
        else {
            updateInputAndTools(pointerOverUi);
        }

        if (currentScreen_ == AppScreen::Home) {
            glClearColor(0.11f, 0.13f, 0.17f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
        }
        else if (currentScreen_ == AppScreen::ColorByNumber) {
            renderingEngine_.renderColorByNumberScene(cbnEngine_, Color4(0.96f, 0.96f, 0.98f, 1.0f));
        }
        else {
            float previewOpacity = 1.0f;
            if (currentMode_ == BRUSH_MODE || currentMode_ == PENCIL) {
                previewOpacity = brushEngine_.getOpacity();
            }
            renderingEngine_.renderScene(layerEngine_, colorManager_.getBackgroundColor(),
                                           previewStroke_.empty() ? nullptr : &previewStroke_, previewOpacity);
        }

        renderUi();

        glfwSwapBuffers(window_);
        glfwPollEvents();
    }

    shutdownImGui();
    cleanup();
    return 0;
}

void Application::cbGoHome(void* userData) {
    Application* self = static_cast<Application*>(userData);
    if (self) self->goHome();
}

void Application::cbOpenFreeCanvas(void* userData) {
    Application* self = static_cast<Application*>(userData);
    if (self) self->openFreeCanvas();
}

void Application::cbOpenColorByNumber(int tplIdx, void* userData) {
    Application* self = static_cast<Application*>(userData);
    if (self) self->openColorByNumber(tplIdx);
}

void Application::cbSelectCbnTemplate(int tplIdx, void* userData) {
    Application* self = static_cast<Application*>(userData);
    if (self) self->selectCbnTemplate(tplIdx);
}

void Application::cbResetCbnProgress(void* userData) {
    Application* self = static_cast<Application*>(userData);
    if (self) self->resetCbnProgress();
}

void Application::cbOpenSavedWork(int workIdx, void* userData) {
    Application* self = static_cast<Application*>(userData);
    if (self) self->openSavedWork(workIdx);
}

void Application::cbRemoveWork(int workIdx, void* userData) {
    Application* self = static_cast<Application*>(userData);
    if (self) self->removeSavedWork(workIdx);
}

void Application::cbColorTogether(void* userData) {
    Application* self = static_cast<Application*>(userData);
    if (self) self->appState_.navigate(ui::Screen::ColorTogether);
}

void Application::cbOpenDrawing(int globalAssetIdx, void* userData) {
    Application* self = static_cast<Application*>(userData);
    if (self) self->openColorByNumber(globalAssetIdx);
}

void Application::cbPlay(int mode, void* userData) {
    Application* self = static_cast<Application*>(userData);
    if (!self) return;
    if (mode == 2) self->openFreeCanvas();                         // Draw together
    else self->appState_.navigate(ui::Screen::ColorTogether);      // the coloring modes
}

void Application::cbRenderAnimationTab(float x, float y, float w, float h, void* userData) {
    Application* self = static_cast<Application*>(userData);
    if (self) self->renderAnimationTab(x, y, w, h);
}

// Draws the existing "Animation Timeline" window inside the right sidebar's Animation tab.
void Application::renderAnimationTab(float x, float y, float w, float h) {
    ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(w, h), ImGuiCond_Always);
    if (animationPanel_.render(animationEngine_, layerEngine_)) {
        clearFrameInteractionState();
    }
    if (animationPanel_.consumeGifExportRequest()) {
        performSaveGif();
    }
    // In case the panel positions itself, pin it to the sidebar by name as well.
    ImGui::SetWindowPos("Animation Timeline", ImVec2(x, y), ImGuiCond_Always);
    ImGui::SetWindowSize("Animation Timeline", ImVec2(w, h), ImGuiCond_Always);
}

void Application::cbDrawTogether(void* userData) {
    Application* self = static_cast<Application*>(userData);
    if (self) self->openFreeCanvas();
}

void Application::cbNewProject(void* userData) {
    Application* self = static_cast<Application*>(userData);
    if (self) self->openFreeCanvas();
}

void Application::cbSelectMode(int mode, void* userData) {
    Application* self = static_cast<Application*>(userData);
    if (self) self->selectToolMode(mode);
}

void Application::cbUndo(void* userData) {
    Application* self = static_cast<Application*>(userData);
    if (self) self->performUndo();
}

void Application::cbRedo(void* userData) {
    Application* self = static_cast<Application*>(userData);
    if (self) self->performRedo();
}

void Application::cbClearAll(void* userData) {
    Application* self = static_cast<Application*>(userData);
    if (self) self->performClearAll();
}

void Application::cbSavePng(void* userData) {
    Application* self = static_cast<Application*>(userData);
    if (self) self->performSavePng();
}

void Application::cbSolidFill(void* userData) {
    Application* self = static_cast<Application*>(userData);
    if (self) self->performSolidFill();
}

void Application::cbReplaceColor(void* userData) {
    Application* self = static_cast<Application*>(userData);
    if (self) self->performReplaceColor();
}

void Application::cbApplyGradient(void* userData) {
    Application* self = static_cast<Application*>(userData);
    if (self) self->performApplyGradient();
}

void Application::cbApplyTransform(void* userData) {
    Application* self = static_cast<Application*>(userData);
    if (self) self->performTransformSelected();
}

void Application::cbApplyGrowSelection(void* userData) {
    Application* self = static_cast<Application*>(userData);
    if (self) self->performGrowSelection();
}

void Application::cbInsertMidpoint(void* userData) {
    Application* self = static_cast<Application*>(userData);
    if (self) self->performInsertMidpoint();
}
