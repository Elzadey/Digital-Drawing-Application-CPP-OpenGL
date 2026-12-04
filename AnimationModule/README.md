# Animation Module

Animation support for Paint Studio's free canvas and Color by Number modes. Free-canvas
frames own deep value-copies of the `LayerEngine`, including layer strokes, fill
buffers, visibility, opacity, order, and active-layer index. Coloring frames capture
filled regions and the custom palette for the currently selected artwork.

## Files

- `AnimationFrame.h/.cpp` - one free-canvas frame's drawing-state snapshot.
- `AnimationEngine.h/.cpp` - frame management, selection, FPS, looping, and
  `std::chrono::steady_clock` playback.
- `AnimationPanel.h/.cpp` - Dear ImGui timeline and playback controls.
- `GifEncoder.h/.cpp` - dependency-free looping GIF writer with a fixed 256-color palette.
- `INTEGRATION_GUIDE.md` - exact application and Visual Studio project hooks.
- `TESTING_GUIDE.md` - verification scenarios.

## Behavior

- The engine keeps separate timelines for free-canvas drawings and Color by Number.
- Selecting another coloring artwork starts a fresh timeline; frames for the previous
  artwork are discarded when switching away.
- The engine starts with zero frames. The application adds a starting frame when
  entering a creative workspace or selecting a new coloring artwork.
- Add and duplicate insert immediately after the selected frame and select the new
  frame. All snapshots are value copies; editing one cannot mutate another.
- Selecting a free-canvas frame restores its drawing state into the live `LayerEngine`.
- Selecting a coloring frame restores filled regions, palette colors, and selected
  color for its artwork.
- Playback advances by elapsed wall-clock time at the configured FPS (default 12,
  accepted range 1-60). Changing FPS takes effect during playback.
- Looping is enabled by default. With looping disabled playback stops on the last frame.
- Stop returns to frame 1. Pause retains the selected frame; Play resumes it.
- Restoring a frame marks its fill buffers dirty so the existing renderer uploads their
  pixels instead of showing the prior frame's cached OpenGL texture.
- Deleting the final frame leaves the current live canvas untouched and the animation
  empty.
- Editing during playback updates the currently displayed frame.
- Save GIF renders each timeline snapshot without the UI, writes frames incrementally,
  and restores the selected frame when export completes.

## Integration

The application and Visual Studio project include the animation module. The timeline appears in both creative workspaces. The application creates the first
frame when a workspace is opened, updates playback in its main loop, captures edits
made during playback, and clears frame-specific undo/selection state when a drawing
frame is switched.
See the repository's main `README.md` for user instructions and
`INTEGRATION_GUIDE.md` for the application wiring details.

The module uses the existing drawing/coloring engines, Dear ImGui, and C++ standard
library rather than adding dependencies. GIF export uses a 3:3:2 RGB palette, so
colors are quantized to at most 256 colors per exported animation. GIFs are saved to
`Saved\Animations`; free-canvas PNGs and coloring PNGs go to `Saved\FreeCanvas` and
`Saved\Coloring`, respectively. Animation timelines are session-only; the
existing Color by Number progress cache remains in effect, but does not persist frame
sequences.

The Visual Studio project does not explicitly set a C++ language standard. The module
uses C++11-compatible language/library features and the project's existing ImGui
installation.
