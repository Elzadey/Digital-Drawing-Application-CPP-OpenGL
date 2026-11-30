# Testing Guide

## Build verification

Compile the module translation units with the repository root and existing GLFW/GLAD
include directories:

```sh
g++ -std=c++11 -I. -ILibraries/include -c AnimationModule/AnimationFrame.cpp -o /tmp/AnimationFrame.o
g++ -std=c++11 -I. -ILibraries/include -c AnimationModule/AnimationEngine.cpp -o /tmp/AnimationEngine.o
g++ -std=c++11 -I. -ILibraries/include -c AnimationModule/AnimationPanel.cpp -o /tmp/AnimationPanel.o
g++ -std=c++11 -I. -c AnimationModule/GifEncoder.cpp -o /tmp/GifEncoder.o
```

The panel links against the project's existing Dear ImGui objects/library. The engine
and frame translation units can be smoke-tested with `Engines/LayerEngine/LayerEngine.cpp`.
These commands only compile source; build the Visual Studio solution to verify the
application integration.

## Manual application verification after integration

Run these checks in both creative workspaces. Make visible changes between frames;
playback must show actual canvas/coloring changes, not just increment the timeline label.

1. **Add multiple frames:** Add frame 1, draw a red stroke, add frame 2, draw a blue
   stroke, then add frame 3. Confirm the timeline numbers and current-frame indicator
   update immediately.
2. **Select and preview:** Click frames 1, 2, and 3. Confirm the existing canvas renders
   the corresponding actual stroke/fill content on each selection.
3. **Independent edits:** Select frame 1 and add a green stroke. Switch away and back;
   confirm only frame 1 changed.
4. **Duplicate:** Select a frame, duplicate it, and confirm the duplicate initially
   looks the same. Add a stroke to the duplicate and verify the source is unchanged.
5. **Delete:** Delete a selected frame and verify the count/numbering, current frame,
   and displayed canvas are consistent. Delete the final frame; the timeline should
   report no frames and canvas content should remain intact.
6. **Play / pause / resume:** With at least three distinguishable frames, play and
   observe the actual canvas advance. Pause and verify it stays on the displayed frame;
   play again and confirm it resumes from there.
7. **Stop:** Stop from a later frame and verify frame 1 is selected and its drawing is
   displayed.
8. **FPS:** Try values below 1 and above 60; they must be rejected with the validation
   message and not alter the active rate. Test 1 FPS and 60 FPS for visibly different
   timing. Change FPS while playing and confirm subsequent timing uses the new value.
9. **Looping:** With Loop enabled, verify the last frame wraps to frame 1. Disable Loop
   and verify playback stops at the last frame.
10. **Empty animation:** With no frames, Play/Pause/Stop and Duplicate/Delete must not
    crash or produce an invalid selected index. Add a frame afterward and confirm the
    timeline works normally.
11. **Layer/fill state:** Create multiple layers, change visibility/opacity/order, and
    fill pixels on separate frames. Switch/play between them and confirm the layer
    metadata and actual fill pixels return correctly (including after a GPU texture was
    previously used for another frame).
12. **Timing under load:** Let the UI update rate vary or resize/move the window during
    playback. Confirm speed remains governed by FPS rather than advancing exactly one
    frame per rendered update.
13. **Color by Number frames:** Fill distinct regions and use different palette colors
    in separate frames. Select and play them; verify both filled pixels and palette
    colors restore. Switch to another artwork and verify its timeline starts at frame 1.
14. **Editing during playback:** Draw/color while playing and verify the edit remains
    in the frame that was displayed when the edit occurred.
15. **Continuous stroke during playback:** Draw a long freehand stroke or drag a shape
    while playing; confirm it completes on one frame and playback resumes afterward.

## Completed local verification

Compile the module translation units and run an engine smoke test that adds, duplicates,
selects, deletes, and time-advances frames. Run the integrated Windows application for
GUI/OpenGL and Color by Number visual verification.
