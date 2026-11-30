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
   $root="D:\Paint\Color_by_Number"; $dpi=200; $py="import sys, fitz; from pathlib import Path; m=fitz.Matrix(int(sys.argv[2])/72,int(sys.argv[2])/72); [ (lambda d,t: (t.mkdir(parents=True,exist_ok=True), [ d[p].get_pixmap(matrix=m,alpha=False).save(str(t/f'{f.stem}_p{p+1:03d}.png')) for p in range(len(d)) ], d.close() ) )(fitz.open(f), f.parent / f.stem) for f in sorted(Path(sys.argv[1]).rglob('*.pdf')) ]"; python -c $py $root $dpi
   ```
