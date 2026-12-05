#pragma once

#include <vector>
#include <string>
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "../modes.h"
#include "../Vector3.h"
#include "../Color4.h"
#include "EventManager.h"
#include "../Engines/ColorManagementEngine/ColorManagementEngine.h"
#include "../Engines/HistoryEngine/HistoryEngine.h"
#include "../Engines/LayerEngine/LayerEngine.h"
#include "../Engines/RenderingEngine/RenderingEngine.h"
#include "../Engines/ShapeEngine/ShapeEngine.h"
#include "../Engines/BrushEngine/BrushEngine.h"
#include "../Engines/DrawingEngine/DrawingEngine.h"
#include "../Engines/SelectionEngine/SelectionEngine.h"
#include "../Engines/TransformationEngine/TransformationEngine.h"
#include "../Engines/ColoringEngine/ColoringEngine.h"
#include "../Engines/ColorByNumberEngine/ColorByNumberEngine.h"
#include "../AnimationModule/AnimationPanel.h"
#include "../UI/MainWindow.h"
#include "../UI/HomePanel.h"
#include "../UI/AppState.h"
#include "../UI/SplashScreen.h"
#include "../UI/LoginScreen.h"
#include "../UI/HomeScreen.h"
#include "../UI/ColorTogetherScreen.h"
#include "../UI/WorkspaceUI.h"

class Application : public IHistoryTarget {
public:
    Application();
    ~Application();

    int run();

    void handleResize(int width, int height);
    void handleKeyPress(int key, int mods);

    // IHistoryTarget implementation
    void applyStrokeState(int layerIndex, int strokeIndex, const std::vector<Vector3>& vertices, bool removeStroke) override;
    void applyFillState(int layerIndex, int width, int height,
                        const std::vector<PixelPatch>& patches, bool usePatch, bool applyAfter,
                        const std::vector<unsigned char>& snapshot) override;
    void applyLayerPropsState(int layerIndex, const std::string& name, bool visible,
                              float opacity, bool alphaLock) override;

private:
    bool initWindowAndGraphics();
    void initImGui();
    void shutdownImGui();
    void cleanup();

    void updateInputAndTools(bool pointerOverUi);
    void clearFrameInteractionState();
    void renderUi();
    void setStatusNotice(const std::string& msg, float durationSec = 3.0f);

    void goHome();
    void leaveFreeCanvas();
    void syncColoringAnimationArtwork();
    void openFreeCanvas();
    void openColorByNumber(int templateIdx);
    void selectCbnTemplate(int templateIdx);
    void resetCbnProgress();
    void openSavedWork(int workIdx);
    void removeSavedWork(int workIdx);

    void selectToolMode(int nextMode);
    void performUndo();
    void performRedo();
    void performClearAll();
    void performSavePng();
    void performSaveGif();
    void performSolidFill();
    void performReplaceColor();
    void performApplyGradient();
    void performTransformSelected();
    void performGrowSelection();
    void performInsertMidpoint();

    void recordStrokeCreated(int layerIdx, int strokeIdx, const std::vector<Vector3>& pts);
    void recordStrokeModified(int layerIdx, int strokeIdx, const std::vector<Vector3>& beforePts, const std::vector<Vector3>& afterPts);
    void recordFillSnapshot(int layerIdx, const std::vector<unsigned char>& beforeBuf);

    // Static UI callbacks
    static void cbGoHome(void* userData);
    static void cbOpenFreeCanvas(void* userData);
    static void cbOpenColorByNumber(int tplIdx, void* userData);
    static void cbSelectCbnTemplate(int tplIdx, void* userData);
    static void cbResetCbnProgress(void* userData);
    static void cbOpenSavedWork(int workIdx, void* userData);
    static void cbRemoveWork(int workIdx, void* userData);
    static void cbColorTogether(void* userData);
    static void cbDrawTogether(void* userData);
    static void cbNewProject(void* userData);
    static void cbOpenDrawing(int globalAssetIdx, void* userData);
    static void cbPlay(int mode, void* userData);
    static void cbRenderAnimationTab(float x, float y, float w, float h, void* userData);
    void renderAnimationTab(float x, float y, float w, float h);

    static void cbSelectMode(int mode, void* userData);
    static void cbUndo(void* userData);
    static void cbRedo(void* userData);
    static void cbClearAll(void* userData);
    static void cbSavePng(void* userData);
    static void cbSolidFill(void* userData);
    static void cbReplaceColor(void* userData);
    static void cbApplyGradient(void* userData);
    static void cbApplyTransform(void* userData);
    static void cbApplyGrowSelection(void* userData);
    static void cbInsertMidpoint(void* userData);

    GLFWwindow* window_;
    int windowWidth_;
    int windowHeight_;
    bool isArabic_;
    AppScreen currentScreen_;
    int selectedCbnTemplate_;

    EventManager eventManager_;
    ColorManagementEngine colorManager_;
    HistoryEngine historyEngine_;
    LayerEngine layerEngine_;
    RenderingEngine renderingEngine_;
    ShapeEngine shapeEngine_;
    BrushEngine brushEngine_;
    DrawingEngine drawingEngine_;
    SelectionEngine selectionEngine_;
    TransformationEngine transformationEngine_;
    ColoringEngine coloringEngine_;
    ColorByNumberEngine cbnEngine_;
    animation::AnimationEngine animationEngine_;
    animation::AnimationPanel animationPanel_;
    std::string coloringAnimationArtwork_;
    MainWindow mainWindow_;
    HomePanel homePanel_;

    // UI flow: Splash -> Play card (Login) -> categories -> gallery -> workspace
    ui::AppState appState_;
    ui::SplashScreen splashScreen_;
    ui::LoginScreen loginScreen_;
    ui::HomeScreen homeScreen_;            // "My pictures"
    ui::ColorTogetherScreen colorTogetherScreen_;
    ui::WorkspaceUI workspaceUi_;

    std::vector<WorkItem> recentWorks_;
    std::string statusMessage_;
    float statusTimer_;

    int currentMode_;
    bool isDrawingFreehand_;
    std::vector<Vector3> activeFreehandStroke_;
    int freehandSampleCounter_;

    bool isDrawingShape_;
    float shapeStartNdcX_;
    float shapeStartNdcY_;
    std::vector<Vector3> previewStroke_;

    bool isMovingStroke_;
    int movingStrokeIdx_;
    float lastMoveNdcX_;
    float lastMoveNdcY_;
    std::vector<Vector3> moveBeforeStroke_;

    bool isEditingPoint_;
    int editingStrokeIdx_;
    int editingPointIdx_;
    std::vector<Vector3> editBeforeStroke_;

    FillOptions fillOptions_;
    GradientSettings gradientSettings_;

    float transformScaleX_;
    float transformScaleY_;
    float transformRotateDeg_;
    float repositionTargetX_;
    float repositionTargetY_;
    int editPointIndex_;
    float growAmountNdc_;
};
