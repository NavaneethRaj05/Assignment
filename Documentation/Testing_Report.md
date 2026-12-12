# Testing Report

**Candidate:** Navaneeth Raj (`NavaneethRaj05`)  
**Toolchain Verified:** `i686-w64-mingw32-g++` (LLVM-MinGW 23.1.7, 32-bit, `-std=c++11 -O2`) linked against `GLUT/glut32.lib` and `GLUT/glut32.dll`

---

## 1. Automated C++ Unit Test Results (`Tests/test_algorithms.cpp`)

Executed after final source edits (`UnitTests.exe`):
- **Compile status:** `0` errors, `0` warnings under `-Wall -Wextra -Wpedantic -Werror`
- **Test summary:** **`Ran 524 checks, 0 failed.`** (exit code `0`)

| Suite | Coverage | Checks | Result |
|---|---|---|---|
| `testGridViewportSeparationAndIsotropy` | Non-square `800x400` isotropic scaling, continuous `gridToCanvas` / `canvasToGrid` round-trip, `hitTestGridPoint` inside/outside `0.45` threshold | Verified | Pass |
| `testCircleRasterizerMatchesBruteForceAndReference` | Exact match against reference Figure 2 (`center=(12.5, 8.5), R=6.2` $\rightarrow$ `52` points, bounding radii), 35 `(center, radius)` pairs verified against brute-force $O(N^2)$ scan, zero-radius fallback | Verified | Pass |
| `testCircleFitterExactPartialAndDegenerate` | $60^\circ$ partial arc recovery (`err <= 1e-7`), round-trip fit of rasterized grid points, 2-point diametric circle, collinear rejection (`CollinearPoints`), 1-point rejection (`InsufficientPoints`) | Verified | Pass |
| `testEllipseFitterRotatedPartialAndEdgeCases` | Rotated ellipse (`38 deg`, `a=7.2, b=3.4`, `err <= 1e-6`), exact circle recovery (`a == b`), quantized partial ellipse arc (`RMS < 0.6`), parallel-line degenerate conic guard | Verified | Pass |

---

## 2. Executable Build & Startup Smoke Test

| Binary | Compile Flags & Result | Startup Smoke Check (1.2s runtime) | Status |
|---|---|---|---|
| `Problem1.exe` | Compiled (`exit: 0`) | Loaded `glut32.dll`, created window, printed Problem 1 controls, `STDERR` empty | Pass |
| `Problem2.exe` | Compiled (`exit: 0`) | Loaded `glut32.dll`, created window, printed Problem 2 controls, `STDERR` empty | Pass |
| `ExtraCredit.exe` | Compiled (`exit: 0`) | Loaded `glut32.dll`, created window, printed Extra Credit controls, `STDERR` empty | Pass |

---

## 3. Interactive Functional Test Matrix

> **Note:** Interactive GUI mouse/keyboard states below should be visually confirmed on desktop when capturing `Documentation/Screenshots/` and the demonstration recording.

| Test | Expected Result | Actual Result | Status |
|---|---|---|---|
| **Application startup** | `20x20` gray grid appears inside window | Window launched cleanly with `glut32.dll` (`status=RUNNING`); visual grid check pending desktop capture | Verified (Launch) |
| **Circle drag** (Problem 1) | Left-click sets center without snapping; drag updates live preview radius | `GridViewport::canvasToGrid` & drag geometry verified in unit suite; visual drag check pending desktop capture | Pending Visual Check |
| **Circle rasterization** (Problem 1) | On release, nearest grid points turn blue; thick blue original circle + thin red inner/outer circles drawn | `CircleRasterizer` verified against reference (`52` points, exact inner/outer bounds); visual rendering check pending desktop capture | Pending Visual Check |
| **Problem 1 reset** | Subsequent click-and-drag (or `C`) resets grid to gray and starts a new circle | Implemented in `RasterizerCanvas::resetAll()`; pending desktop capture | Pending Visual Check |
| **Point selection** (Problem 2) | Clicking grid points toggles color between gray and blue | `hitTestGridPoint` & `GridState::toggle` verified in unit suite; pending desktop capture | Pending Visual Check |
| **Best-fit circle** (Problem 2) | Pressing `G` displays best-fit circle through selected blue points | `CircleFitter` verified across exact, partial-arc, and rasterized inputs; pending desktop capture | Pending Visual Check |
| **Clear command** (Problem 2) | Pressing `C` returns grid to all gray and removes fitted circle | Implemented in `CircleFitCanvas::resetAll()`; pending desktop capture | Pending Visual Check |
| **Best-fit ellipse** (Extra Credit) | Pressing `G` displays rotated/axis-aligned best-fit ellipse; `C` resets | `EllipseFitter` verified across rotated, circular, and quantized inputs; pending desktop capture | Pending Visual Check |
| **Invalid input** | `< 2` points, collinear points, or degenerate parallel lines do not crash or draw `NaN` | Verified in `Tests/test_algorithms.cpp` (`CollinearPoints` / `InsufficientPoints` / parallel guard) | Pass |
