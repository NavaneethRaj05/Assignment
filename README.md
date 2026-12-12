# Circle Rasterization & Geometric Conic Fitting (C++)

- **Candidate:** Navaneeth Raj (`NavaneethRaj05`)
- **Development Environment:** Windows 10/11 (x64 host targeting 32-bit `Win32`), C++11
- **Visual Studio Version:** Visual Studio 2013 (`PlatformToolset v120`, compatible with newer VS toolsets); also compiled and verified with 32-bit `i686-w64-mingw32-g++` (LLVM-MinGW 23.1.7)
- **Required Dependencies:** Standard C++11 library + Windows OpenGL (`opengl32`, `glu32`, `winmm`) and the provided Win32 GLUT 3.7 SDK in `GLUT/` (`glut.h`, `glut32.lib`, `glut32.dll`). Zero external third-party libraries.

Original C++11 solutions for **Problem 1** (Circle Rasterization), **Problem 2** (Best-Fit Circle), and **Extra Credit** (Best-Fit Ellipse), built on top of the provided GLUT/OpenGL `Canvas` skeleton.

---

## Repository Layout

```text
.
├── Assignment.sln              # Visual Studio solution (Core, Problem1, Problem2, ExtraCredit, Tests)
├── CMakeLists.txt              # Cross-platform CMake build (Windows / Linux / macOS)
├── README.md                   # Architecture, algorithms, and build/usage guide
├── Documentation/
│   ├── Algorithm_Explanation.md # Detailed mathematical derivation for Problems 1, 2 & Extra Credit
│   └── Testing_Report.md        # Automated unit test & interactive verification report
├── GLUT/                       # Provided Win32 GLUT header, import library, and DLL
├── Core/                       # Shared C++11 geometry, linear algebra, and canvas modules
│   ├── Point2D.h               # 2D vector primitives, grid coordinates, RGB palette
│   ├── GridViewport.h/.cpp     # Isotropic logical-grid <-> canvas-pixel coordinate mapping
│   ├── GridState.h/.cpp        # 20x20 lattice state management (Gray / Blue)
│   ├── Canvas.h/.cpp           # Extended GLUT Canvas (mouse drag, sub-pixel circles/ellipses)
│   ├── GridCanvas.h/.cpp       # Shared base canvas rendering the 20x20 lattice
│   ├── LinearAlgebra.h/.cpp    # Scaled-pivoted solver, damped LM solver, 3x3 cubic & Jacobi SVD
│   ├── CircleRasterizer.h/.cpp # Problem 1: O(R) radial Voronoi band circle rasterizer
│   ├── CircleFitter.h/.cpp     # Problem 2: Taubin + Levenberg-Marquardt geometric circle fitter
│   └── EllipseFitter.h/.cpp    # Extra Credit: Halir-Flusser + Envelope-Theorem LM ellipse fitter
├── Problem1/                   # Problem 1 executable (click-and-drag circle rasterization)
├── Problem2/                   # Problem 2 executable (click points + 'G' best-fit circle)
├── ExtraCredit/                # Extra Credit executable (click points + 'G' best-fit ellipse)
└── Tests/                      # Standalone C++11 unit test suite for all core algorithms
```

---

## Architecture & Software Design

1. **Strict Separation of Logical Grid Space and Canvas Pixel Space (`GridViewport`)**
   - The $20 \times 20$ lattice lives in a dimensionless logical coordinate system $[0, 19] \times [0, 19]$ with unit spacing $1.0$ between adjacent lattice points.
   - `GridViewport` maps between canvas pixel space and continuous logical grid space using a single **isotropic** scale factor $\text{cellSpacing} = \min(W, H) / ((N - 1) + 2 \cdot \text{border})$ centered in the window. Even if the window is resized to a non-square aspect ratio, circles in logical space remain true circles on screen.
   - User clicks and drags in Problem 1 are transformed directly to continuous floating-point grid coordinates (`canvasToGrid`) without snapping the center to a grid point.

2. **Elimination of Duplication & Global State**
   - All shared data structures, coordinate transformations, rendering boilerplate (`GridCanvas`), linear algebra routines, and geometric algorithms live in `Core/`.
   - Application classes (`RasterizerCanvas`, `CircleFitCanvas`, `EllipseFitCanvas`) are thin, self-contained event adapters with no application-level global variables or scattered magic numbers (`Palette` centralizes colors).

3. **Zero Third-Party Dependencies**
   - Only the C++11 standard library (`<vector>`, `<cmath>`, `<algorithm>`, `<limits>`) and the provided GLUT/OpenGL skeleton are used. All linear solvers, damped normal-equation solvers, $3 \times 3$ matrix inversions, cubic root finders, and Jacobi SVD nullspace computations are implemented from scratch in `Core/LinearAlgebra.cpp`.

---

## Algorithmic Design & Mathematical Analysis

### Problem 1: Circle Rasterization (`CircleRasterizer`)

#### Nearest-Neighbor Criterion
Each discrete grid point $P = (i, j) \in \{0, \dots, 19\}^2$ represents the center of a unit-width Voronoi cell in logical grid space. Given a continuous circle with center $C = (c_x, c_y)$ and radius $R$, a grid point $P$ qualifies as a nearest neighbor to the circle boundary when its radial distance $d(P, C) = \|P - C\|_2$ lies within half a grid unit of $R$:

$$|d(P, C) - R| \le \frac{1}{2}$$

**Why this guarantees a gap-free boundary:** Consider any two 4-adjacent grid points $P_1, P_2$ ($\|P_1 - P_2\|_2 = 1$) straddling the circle ($d_1 \le R \le d_2$). By the triangle inequality, $d_2 - d_1 \le \|P_2 - P_1\|_2 = 1$, which implies:

$$\min(R - d_1,\; d_2 - R) \le \frac{d_2 - d_1}{2} \le \frac{1}{2}$$

Therefore, every grid edge crossed by the continuous circle contributes at least one endpoint within the radial band, preventing holes along the rasterized perimeter regardless of fractional center offset.

#### $O(R)$ Bounded-Annulus Pruning
Rather than scanning all $N^2 = 400$ grid points naively, `CircleRasterizer::rasterize` restricts evaluation strictly to the annulus $[R - 0.5, R + 0.5]$:
1. Row bounds are clamped to $[c_y - (R + 0.5),\; c_y + (R + 0.5)] \cap [0, N - 1]$.
2. On each row $y$, the outer circle $(R + 0.5)$ gives the active column span $[c_x - \Delta x_{\text{out}}, c_x + \Delta x_{\text{out}}]$.
3. When $|y - c_y| < R - 0.5$, the inner circle $(R - 0.5)$ defines an interior hole $(c_x - \Delta x_{\text{in}}, c_x + \Delta x_{\text{in}})$ that is **skipped in $O(1)$**, evaluating only the left and right arcs on that row.

For tiny zero-radius clicks between grid points where no point falls inside $R + 0.5$, a local $3 \times 3$ fallback selects the closest lattice point(s) minimizing $|d - R|$.

#### Inner & Outer Bounding Circles
Over the highlighted point set $S$, the exact bounding radii centered at $C$ are tracked during rasterization:

$$R_{\text{inner}} = \min_{P \in S} \|P - C\|_2, \qquad R_{\text{outer}} = \max_{P \in S} \|P - C\|_2$$

On mouse release, the original circle is drawn in thick blue ($3.0\text{ px}$) and the inner/outer bounding circles are drawn in thin red ($1.2\text{ px}$).

---

### Problem 2: Best-Fit Circle (`CircleFitter`)

Simple algebraic circle fitting (Kåsa least squares) minimizes $\sum ((x_i - c_x)^2 + (y_i - c_y)^2 - R^2)^2$, which exhibits well-known inward radius bias when points lie along a partial arc. `CircleFitter` uses a two-stage hybrid solver that eliminates arc bias and converges to the true Euclidean geometric optimum:

1. **Stage 1 — Centered Taubin Algebraic Initializer**
   - Points are translated to their centroid $(\bar{x}, \bar{y})$ for numerical conditioning.
   - Collinearity is checked upfront via the eigenvalues of the $2 \times 2$ covariance matrix ($\lambda_{\min} / \lambda_{\max} \le 10^{-10}$).
   - Taubin's bias-corrected cubic characteristic equation $P(\eta) = 4 M_z \eta^3 + c_2 \eta^2 + c_1 \eta + c_0 = 0$ is solved by Newton iteration from $\eta = 0$ to obtain an accurate initial $(c_x^{(0)}, c_y^{(0)}, R^{(0)})$.

2. **Stage 2 — Geometric Levenberg-Marquardt Refinement**
   - Minimizes the true sum of squared orthogonal Euclidean distances:
     $$E(c_x, c_y, R) = \sum_{i=1}^{n} \bigl(\|P_i - C\|_2 - R\bigr)^2$$
   - Using analytical Jacobian rows $\mathbf{J}_i = \left[-\frac{x_i - c_x}{d_i},\; -\frac{y_i - c_y}{d_i},\; -1\right]$ and Marquardt-scaled damped normal equations $(J^T J + \lambda \operatorname{diag}(J^T J)) \Delta = -J^T r$, the solver typically converges in fewer than 10 iterations.

Edge cases: $n < 2$ returns `InsufficientPoints`; $n = 2$ returns the exact diametric circle; collinear inputs return `CollinearPoints` without division by zero.

---

### Extra Credit: Best-Fit Ellipse (`EllipseFitter`)

Fitting a general rotated ellipse $(c_x, c_y, a, b, \theta)$ requires both enforcing the conic ellipse constraint ($B^2 - 4AC < 0$) and avoiding algebraic distortion on partial arcs. `EllipseFitter` combines a direct constrained conic fit with exact orthogonal-distance nonlinear refinement:

1. **Stage 1 — Halíř & Flusser (1998) Direct Conic Fit**
   - Points are centroid-centered and isotropically scaled by RMS radius so design matrix entries are $O(1)$.
   - Following Halíř & Flusser's numerically stable block decomposition, the $6 \times 6$ constrained generalized eigensystem $S \mathbf{a} = \lambda C \mathbf{a}$ (with $4AC - B^2 = 1$) is reduced via Schur complement $S_{\text{red}} = S_1 - S_2 S_3^{-1} S_2^T$ to a $3 \times 3$ matrix $M = C_1^{-1} S_{\text{red}}$.
   - All real eigenvalues of $M$ are found analytically from its depressed characteristic cubic $\lambda^3 - t_1\lambda^2 + t_2\lambda - t_3 = 0$, and the nullspace eigenvector of $(M - \lambda I)$ is extracted via $3 \times 3$ Jacobi diagonalization of $(M - \lambda I)^T(M - \lambda I)$ (which remains exact even on noise-free ellipses where $\lambda = 0$).
   - The unique eigenvector satisfying $4AC - B^2 > 0$ is converted from conic coefficients $(A, B, C, D, E, F)$ to canonical geometric parameters $(c_x, c_y, a, b, \theta)$.

2. **Stage 2 — Orthogonal-Distance Levenberg-Marquardt (Envelope Theorem)**
   - For each point $P_i$, the nearest point $E_i$ on the ellipse is found in local first-quadrant coordinates by solving $(a^2 - b^2)\cos t \sin t - a|u|\sin t + b|v|\cos t = 0$ on $[0, \pi/2]$ via bracketed Newton-Raphson (including exact analytical handling inside the evolute on the coordinate axes).
   - By the **Envelope Theorem**, the exact gradient of the minimum distance $r_i = \pm \|P_i - E_i\|_2$ with respect to $(c_x, c_y, a, b, \theta)$ is obtained directly from the outward unit normal $\mathbf{n}_i$ at $E_i$:
     $$\frac{\partial r_i}{\partial c_x} = -n_x, \quad \frac{\partial r_i}{\partial c_y} = -n_y, \quad \frac{\partial r_i}{\partial a} = -n_u \operatorname{sgn}(u)\cos t^*, \quad \frac{\partial r_i}{\partial b} = -n_v \operatorname{sgn}(v)\sin t^*, \quad \frac{\partial r_i}{\partial \theta} = n_u e_v - n_v e_u$$
   - For $2 \le n \le 4$ points (where a 5-DOF ellipse is underdetermined), `EllipseFitter` cleanly returns the minimum-eccentricity ellipse (the best-fit circle).

---

## Controls

| Application | Mouse / Key | Action |
|---|---|---|
| **Problem 1** | Left-click & drag | Set continuous circle center (on press) and adjust radius (on drag) |
| | Release left button | Rasterize nearest grid points (blue) + thick blue circle + thin red inner/outer circles |
| | `C` | Reset grid to initial gray state |
| **Problem 2** | Left-click point | Toggle grid point between gray and blue |
| | `G` | Generate and display best-fit circle |
| | `C` | Clear grid and fitted circle |
| **Extra Credit** | Left-click point | Toggle grid point between gray and blue |
| | `G` | Generate and display best-fit ellipse |
| | `C` | Clear grid and fitted ellipse |
| **All** | `ESC` | Exit application |

---

## Building & Running

### Option 1: Visual Studio (Windows, Win32)
1. Open `Assignment.sln` in Visual Studio (2013 or newer; upgrade platform toolset if prompted in newer VS versions).
2. Select **Debug | Win32** or **Release | Win32** (matching the included 32-bit `GLUT/glut32.lib` and `GLUT/glut32.dll`).
3. Build the solution (`Ctrl+Shift+B`). Post-build steps automatically copy `glut32.dll` next to each `.exe`.
4. Set `Problem1`, `Problem2`, `ExtraCredit`, or `Tests` as the Startup Project and run (`F5` / `Ctrl+F5`).

### Option 2: CMake (Windows MSVC / MinGW-w64 / Linux / macOS)

On **Windows (32-bit MSVC or 32-bit MinGW-w64)**:
```bash
cmake -B build -A Win32
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

On **Linux** (requires `freeglut3-dev` / OpenGL + GLUT development packages):
```bash
sudo apt-get install build-essential cmake freeglut3-dev
cmake -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/Problem1
./build/Problem2
./build/ExtraCredit
```

---

## Documentation & Testing

- Full mathematical derivations and edge-case analysis: [Documentation/Algorithm_Explanation.md](Documentation/Algorithm_Explanation.md)
- Unit test results (`524 checks, 0 failed`) and UI test matrix: [Documentation/Testing_Report.md](Documentation/Testing_Report.md)

---

## Known Limitations

- **32-bit Windows Target (`Win32`)**: The provided `GLUT/glut32.lib` and `GLUT/glut32.dll` are 32-bit x86 binaries; Windows builds must target `Win32` / `i686` rather than `x64` unless replaced with a 64-bit FreeGLUT build.
- **Underdetermined Point Sets**:
  - Circle fitting requires at least 2 distinct points (3+ non-collinear for a unique circle); collinear inputs are rejected cleanly without drawing.
  - General 5-DOF ellipse fitting requires at least 5 non-collinear points; for 2–4 points, `EllipseFitter` returns the minimum-eccentricity ellipse (the best-fit circle).
  - Very short, noisy partial arcs on a discrete $20 \times 20$ lattice can admit high-eccentricity geometric solutions; aspect ratio is bounded to `50:1` for numerical stability.
