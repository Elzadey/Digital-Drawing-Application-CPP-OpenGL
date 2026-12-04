# Integration Guide

The animation module is integrated into both creative workspaces and the Visual Studio
project. Free Canvas and Color by Number have separate timelines. Coloring frames
capture filled regions and palette colors for the selected artwork; selecting another
artwork starts a fresh coloring timeline.

## 1. Visual Studio project entries

`paintApplication.vcxproj` compiles the module sources:

```xml
<ClCompile Include="AnimationModule\AnimationEngine.cpp" />
<ClCompile Include="AnimationModule\AnimationFrame.cpp" />
<ClCompile Include="AnimationModule\GifEncoder.cpp" />
<ClCompile Include="AnimationModule\AnimationPanel.cpp" />
```

It also includes the module headers:

```xml
<ClInclude Include="AnimationModule\AnimationEngine.h" />
<ClInclude Include="AnimationModule\AnimationFrame.h" />
<ClInclude Include="AnimationModule\GifEncoder.h" />
<ClInclude Include="AnimationModule\AnimationPanel.h" />
```

The project filters place them under the `AnimationModule` folder in Solution Explorer.
The existing project include paths are sufficient; no additional libraries are needed.

The timeline's **Save GIF** action exports every frame at the configured FPS to
`Saved\Animations\Animation_<number>.gif`. Free-canvas PNG exports go to
`Saved\FreeCanvas`, and Color by Number PNG exports go to `Saved\Coloring`.
Frames are rendered from the active workspace
without ImGui, encoded incrementally, and the selected frame is restored after export.

## 2. Application members

`Core/Application.h` includes the panel and owns the engine and panel:

```cpp
#include "../AnimationModule/AnimationPanel.h"
```

```cpp
animation::AnimationEngine animationEngine_;
animation::AnimationPanel animationPanel_;
```

## 3. Initialize and preserve animation

`Application::openFreeCanvas()` creates the initial snapshot once. When the selected
Color by Number artwork changes, the application resets the coloring timeline and
captures its current progress as frame 1. Leaving either workspace stops playback and
synchronizes the selected frame before switching screens.

```cpp
if (animationEngine_.getFrameCount() == 0) {
    animationEngine_.addFrame(layerEngine_);
}
```

This captures the current canvas (including the default blank layer) as frame 1.
`AnimationEngine::addFrame()` also captures the previous selected frame before
inserting a new snapshot so edits are preserved when adding frames.

## 4. Playback and editing

`Application::run()` updates the active workspace's timeline. Playback advances from
stored snapshots. Editing stays enabled; actual pointer/UI edits are captured into the
currently displayed frame. Free-canvas snapshots are copied only during edits rather
than on every render tick. Playback timing is deferred during an active free-canvas
mouse gesture so a stroke or shape cannot be split across frames.

```cpp
if (currentScreen_ == AppScreen::FreeCanvas &&
    animationEngine_.update(layerEngine_)) {
    historyEngine_.clear();
    selectionEngine_.clearSelection();
}
else if (currentScreen_ == AppScreen::ColorByNumber &&
         animationEngine_.update(cbnEngine_)) {
    historyEngine_.clear();
    selectionEngine_.clearSelection();
}
updateInputAndTools(pointerOverUi);
```

The playback engine measures elapsed time internally with
`std::chrono::steady_clock`; `update()` returns true when the displayed frame changes.
Clearing history and selection prevents old layer/stroke indices from targeting a
different frame.

## 5. Display the timeline

Render the panel with the live state in the matching creative workspace:

```cpp
if (animationPanel_.render(animationEngine_, layerEngine_)) {
    historyEngine_.clear();
    selectionEngine_.clearSelection();
}
```

The Color by Number branch uses `animationPanel_.render(animationEngine_, cbnEngine_)`.
The panel reports frame content switches and frame management operations. The
application's existing canvas render call should remain unchanged:

```cpp
renderingEngine_.renderScene(layerEngine_, colorManager_.getBackgroundColor(),
                            previewStroke_.empty() ? nullptr : &previewStroke_,
                            previewOpacity);
```

The frame is rendered because the module restores its actual `LayerEngine` into
`layerEngine_`; it does not merely change the timeline counter. The scene is drawn
before the ImGui panel in the existing loop, so UI frame changes appear on the next
render iteration.

## 6. State and history notes

- `LayerEngine` is copied by value; no frame references live layer vectors or pixel
  buffers.
- Frame restore marks every `fillDirty` flag true. Keep this behavior so
  `RenderingEngine` uploads the restored RGBA buffers into its layer textures.
- Frame selection, duplication, deletion, adding, starting playback, and leaving a
  workspace synchronize the current snapshot before switching state.
- Clear selection and undo/redo history when switching frame boundaries; the existing
  history engine targets indices in the current live `LayerEngine` and has no frame ID.
- Free-canvas frames own the drawing layers. Color by Number frames own filled-region
  state and custom palette colors, scoped to the current artwork. Other preferences
  are not animated.
- Edits made during playback are saved into the currently displayed frame.
