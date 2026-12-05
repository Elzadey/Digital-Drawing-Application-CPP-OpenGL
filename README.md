# 🎨 Paint Studio

An interactive desktop drawing and free-form coloring application built with **C++**, **OpenGL**, and **Dear ImGui**. 

**Paint Studio** combines a freehand canvas (brushes, shapes, and layers) with a **Smart Black-Line Coloring Studio**, allowing users to pick any custom color shade and flood-fill enclosed artwork areas cleanly without crossing black ink outlines.

---

## ✨ Key Features

- **Free-Form Black-Line Flood Fill:** No rigid number constraints or locked color presets. Pick any color from the `ColorPicker4` wheel and click inside any enclosed region—the engine fills pixels up to the black outlines without bleeding outside.
- **Dynamic Category & Gallery Scanner:** Automatically scans the `Color_by_Number/` directory tree for category subfolders (e.g., `anime`, `cartoon`, `flowers`, `garden and nature`, `Islamic art`, `realistic drawing`) and loads images while preserving their original aspect ratios.
- **Live Gallery Refresh (`Rescan Folders`):** Drop new `.png`, `.jpg`, or `.bmp` images into any category folder and refresh the library in real time without restarting the app.
- **Auto-Save Progress & PNG Export:** Automatically caches coloring progress per artwork and allows instant reset (`Reset Artwork`) or high-resolution export (`Save PNG`).
- **Freehand Drawing Mode:** Includes brush tools, geometric shapes, color palettes, and layer/history management.
- **Frame-by-Frame Animation:** Animate free-canvas drawings and Color by Number progress with independent frame snapshots, timed looping playback, and looping GIF export.

---

## 📂 Project Architecture & What Each File Does

If you are new to the repository, here is a clear breakdown of how the project is organized and what each component does:

```text
Paint/
├── Color_by_Number/              # Artwork library organized into category folders
│   ├── anime/
│   ├── cartoon/
│   ├── flowers/
│   ├── garden and nature/
│   ├── Islamic art/
│   └── realistic drawing/
├── Color_by_Number_Cache/        # Auto-saved progress (.cbn files) for each artwork
├── Core/                         # Application window lifecycle, input handling, and main loop
├── AnimationModule/              # Frame snapshots, playback engine, and animation timeline
├── Engines/
│   ├── ColorByNumberEngine/      # Image loading, black-line wall masking, and flood-fill logic
│   └── PaintEngine/              # Freehand brush strokes, shapes, and canvas rendering
└── UI/
    └── MainWindow/               # ImGui interface panels, category dropdowns, and color pickers
```

### Component Breakdown

1. **`Core/` (Application Foundation)**
   * Initializes the OpenGL context and application window.
   * Captures mouse clicks, cursor coordinates, and keyboard shortcuts, routing them to the active engine.

2. **`Engines/ColorByNumberEngine/` (`ColorByNumberEngine.h` & `.cpp`)**
   * **Gallery Scanning:** Recursively reads folders and images inside `Color_by_Number/` and calculates proper aspect-ratio quads so images never appear stretched or squished.
   * **Wall Mask Generation (`wallMask_`):** Detects dark/black ink lines in the source artwork and treats them as solid boundaries.
   * **Pixel Flood Fill (`tryFillAt` / `floodFillComponent`):** Fills contiguous non-wall pixels starting from the clicked point using the user's selected color.

3. **`UI/MainWindow/` (`MainWindow.h` & `.cpp`)**
   * **`renderTopBar`:** Displays navigation controls (`Home`, `Save Work`) and status notifications.
   * **`renderColorByNumberPanel`:** Renders the **Coloring Studio** sidebar containing the `Rescan Folders` button, Category/Artwork dropdown menus, the free `ColorPicker4` widget, `Reset Artwork`, and `Save PNG`.
   * **`renderCanvasSidebar`:** Hosts the freehand studio inspectors (Tools & Shapes, Color & Fill, Layers & History).

4. **`Color_by_Number/` (Artwork Assets)**
   * The external asset folder read at runtime. Any subfolder created here automatically appears as a selectable category in the UI.

5. **`AnimationModule/` (Canvas Animation)**
   * Stores independent drawing snapshots and provides the timeline, frame management, FPS, loop, and playback controls in the free-canvas screen.

## 🎞️ Using Animation

1. Open **Free Canvas** or **Coloring Studio**. The animation timeline appears along the bottom, with the current artwork initialized as frame 1.
2. Make a visible change, then click **Add Frame** to save that state and create a frame. In Coloring Studio, each frame preserves the current artwork's filled regions and custom palette; changing artwork starts a fresh timeline and discards the previous artwork's in-memory frames.
3. Click a numbered frame to edit or preview it. **Duplicate Frame** creates a copy after the selected frame; **Delete Frame** removes it.
4. Set the playback rate with **FPS** (1–60). **Loop** makes playback wrap from the last frame to the first.
5. Click **Play** to preview, **Pause** to hold the current frame, and **Play** again to resume. **Stop** returns to frame 1. You can continue drawing or coloring during playback; edits are recorded into the displayed frame.
6. When leaving a creative workspace, playback stops and the current frame is synchronized first.
7. Click **Save GIF** in the timeline to export all frames at the selected FPS. The animated GIF loops continuously and is saved as `Saved/Animations/Animation_<number>.gif`; export captures the canvas without the application interface and restores the selected frame when finished.

Animation frames are held in memory for the current app session. Color by Number's existing progress cache continues to save coloring progress, but animation frame sequences are not persisted. **Save PNG** exports a still image; **Save GIF** exports the animation.

## 💾 Saved Exports

The application creates a `Saved/` folder with separate destinations for each export type:

- `Saved/Animations/` contains animated `.gif` exports.
- `Saved/FreeCanvas/` contains free-canvas `.png` exports.
- `Saved/Coloring/` contains Color by Number `.png` exports.

Each export uses a new numbered filename, and saved PNGs are listed in the Home screen's recent works section.

---

## 🛠️ Getting Started (Build & Run)

### Prerequisites
* **Windows 10 / 11**
* **Visual Studio 2022** (with the *Desktop development with C++* workload)
* **OpenGL / GLFW / GLEW / Dear ImGui** (included/configured in the solution)

### Build Instructions
1. Clone this repository:
   ```bash
   git clone https://github.com/<your-username>/Paint-Studio.git
   cd Paint-Studio
   ```
2. Open the `.sln` solution file in **Visual Studio**.
3. Set the build configuration to **`Debug`** (or **`Release`**) and platform to **`x64`**.
4. Press **`F5`** (or click **Local Windows Debugger**) to build and launch the application.

---

## 🖼️ Adding New Artwork & Batch PDF Conversion

### Adding Images Manually
1. Place any `.png`, `.jpg`, or `.bmp` line-art image inside `Color_by_Number/<CategoryName>/`.
2. Open **Paint Studio**, enter the Coloring Studio, and click **`Rescan Folders`**.

### Batch-Converting PDF Coloring Books to PNG
If you have `.pdf` files inside `Color_by_Number/`, you can convert all pages into 200 DPI `.png` images in place using Python (`PyMuPDF`) and PowerShell:

1. Install PyMuPDF (one-time setup):
   ```powershell
   pip install pymupdf
   ```
2. Run the conversion command from the project root:
   ```powershell
   $root="D:\Paint\Color_by_Number"; $dpi=200; $py="import sys, fitz; from pathlib import Path; m=fitz.Matrix(int(sys.# Paint Studio

A desktop digital drawing, coloring, and 2D animation studio built with **C++14**, **OpenGL/GLFW**, and **Dear ImGui**, structured with a modular engine layer and a multi-screen sticker-themed UI.

## Architecture & Key Modules

* **Core (`Core/Application.h`, `Core/Application.cpp`, `Core/EventManager.cpp`)**: Coordinates window/OpenGL/ImGui initialization, input & tool state, undo/redo history, PNG/GIF export, and navigation between screens and workspaces.
* **UI Navigation & State (`UI/AppState.h`, `UI/AppTheme.h/cpp`, `UI/Icons.h/cpp`, `UI/ThumbCache.h/cpp`)**: Manages screen flow (`Splash`, `Login`, `Home`, `ColorTogether`, `Gallery`, `ColoringBoard`, `DrawingBoard`), sticker theme & fonts, custom vector icons/avatars, and lazy thumbnail loading.
* **Screens (`UI/SplashScreen.*`, `UI/LoginScreen.*`, `UI/HomeScreen.*`, `UI/ColorTogetherScreen.*`)**: Entry loading screen, nickname & animal buddy play card, saved pictures gallery ("My pictures"), and coloring categories/galleries.
* **Workspace (`UI/WorkspaceUI.*`)**: Top bar, left icon tool strip, and right tabbed sidebar (`Brush & shapes`, `Color & fill`, `Layers & history`, `Animation`, `Selection & transform`, `Symmetry & grid`).
* **Engines (`Engines/`)**: Dedicated modules for brush strokes, shapes, layers, coloring/fills, selection, transformations, drawing/symmetry/grid, history, and color-by-number templates alongside the animation timeline & GIF encoder.

## UI & Screens Overview

### Entry, Profile & Saved Works

| View | Description | Preview |
| --- | --- | --- |
| Splash | Loading screen before entering the play card | ![Splash](images/loadingtoapp.png) |
| Play Card | Nickname, animal buddy, mode selector, round timer, and "My pictures" access | ![Play Card](images/homepage.png) |
| My Pictures | Saved creations gallery with quick open and remove actions | ![My Pictures](images/myprojects.png) |

### Coloring Categories & Galleries

| View | Description | Preview |
| --- | --- | --- |
| Categories | Browse coloring categories and rescan `Color_by_Number` | ![Categories](images/category.png) |
| Anime Gallery | Anime coloring templates | ![Anime Gallery](images/anime.png) |
| Cartoon Gallery | Cartoon coloring templates | ![Cartoon Gallery](images/cartoon.png) |
| Flowers Gallery | Floral coloring templates | ![Flowers Gallery](images/flowers.png) |
| Garden Gallery | Garden coloring templates | ![Garden Gallery](images/garden.png) |
| Islamik Gallery | Islamic art coloring templates | ![Islamik Gallery](images/islamik.png) |
| Real World Gallery | Real-world scene coloring templates | ![Real World Gallery](images/realworld.png) |

### Workspaces & Sidebar Tabs

| View / Tab | Description | Preview |
| --- | --- | --- |
| Free Canvas | Multi-layer free drawing workspace | ![Free Canvas](images/drawingengine.png) |
| Color by Number | Numbered region coloring workspace with progress tracking | ![Color by Number](images/coloringengine.png) |
| Brush & Shapes | Brush type, size, opacity, hardness, spacing, flow, smoothing, and shape settings | ![Brush & Shapes](images/brushsetting.png) |
| Color & Fill | Active colors, fill options, color replacement, and gradients | ![Color & Fill](images/colorfill.png) |
| Layers & History | Layer management, opacity/visibility/lock, and history controls | ![Layers & History](images/layers.png) |
| Animation | Frame timeline, playback controls, and GIF export | ![Animation](images/animation.png) |
| Selection & Transform | Selection tools, scale, rotation, center positioning, and point editing | ![Selection & Transform](images/transformation.png) |
| Symmetry & Grid | Horizontal/vertical mirror symmetry and grid snapping controls | ![Symmetry & Grid](images/symmetry.png) |

## Build & Run

1. Open `paintApplication.vcxproj` in Visual Studio.
2. Select **Debug** or **Release** with **x64** and build the solution.
3. *(Optional)* Place `Fredoka.ttf` and `Nunito.ttf` inside a `fonts/` directory next to the executable for custom display and body fonts (falls back to Segoe UI automatically).argv[2])/72,int(sys.argv[2])/72); [ (lambda d,t: (t.mkdir(parents=True,exist_ok=True), [ d[p].get_pixmap(matrix=m,alpha=False).save(str(t/f'{f.stem}_p{p+1:03d}.png')) for p in range(len(d)) ], d.close() ) )(fitz.open(f), f.parent / f.stem) for f in sorted(Path(sys.argv[1]).rglob('*.pdf')) ]"; python -c $py $root $dpi
   ```
