# Algorithm Explanation

**Candidate:** Navaneeth Raj (`NavaneethRaj05`)  
**Repository:** `Core/`, `Problem1/`, `Problem2/`, `ExtraCredit/`

---

## 1. Problem 1 — Circle Rasterization

### 1.1 Grid Generation (`GridState` & `GridCanvas`)
The lattice is modeled in `Core/GridState` as a contiguous $20 \times 20$ array of `GridPointState` values (`Gray` or `Blue`), indexed at integer coordinates $(\text{col}, \text{row}) \in \{0, \dots, 19\}^2$. All 400 points start as `Gray`. Rendering is separated into `GridCanvas::renderGridPoints()`, which queries `GridViewport` for each cell's pixel center and draws it with sub-pixel precision via `Canvas::drawPointF()`.

### 1.2 Coordinate Mapping (`GridViewport`)
To maintain strict separation between **canvas pixel space** and **logical grid space** $[0, 19] \times [0, 19]$:
- Given canvas dimensions $(W, H)$ and border margin $b = 1.0$ grid unit on each side, the uniform scale factor is:
  $$h = \frac{\min(W, H)}{(N - 1) + 2b}, \qquad N = 20$$
- The grid origin $(O_x, O_y)$ is centered inside the window:
  $$O_x = \frac{W - (N - 1)h}{2}, \qquad O_y = \frac{H - (N - 1)h}{2}$$
- **Forward & inverse continuous mappings** (with no snapping):
  $$\text{gridToCanvas}(g_x, g_y) = (O_x + g_x h,\; O_y + g_y h)$$
  $$\text{canvasToGrid}(p_x, p_y) = \left(\frac{p_x - O_x}{h},\; \frac{p_y - O_y}{h}\right)$$
Using a single isotropic scale $h$ guarantees that circles in logical space remain true circles on screen even if the user resizes the window to a non-square aspect ratio.

### 1.3 Circle Radius Calculation (`RasterizerCanvas`)
1. On **left mouse button down**, any previous result is cleared, the grid returns to all `Gray`, and the continuous center $C = \text{canvasToGrid}(x, y)$ is recorded without snapping to any lattice point.
2. During **mouse drag** (`glutMotionFunc` $\rightarrow$ `onMouseDrag`), the continuous radius is updated dynamically as:
   $$R = \|P_{\text{mouse}} - C\|_2 = \sqrt{(g_x - c_x)^2 + (g_y - c_y)^2}$$
   and a live preview circle is drawn.
3. On **left mouse button release**, the preview circle is replaced by the rasterized blue grid points and the three final circles.

### 1.4 Nearest-Point Selection Strategy (`CircleRasterizer`)
In logical grid space, each lattice point $P = (i, j)$ sits at the center of a $1 \times 1$ Voronoi cell $[i - 0.5, i + 0.5] \times [j - 0.5, j + 0.5]$. A point $P$ qualifies as a nearest neighbor to the continuous circle $(C, R)$ when its Euclidean radial distance lies within half a grid unit of $R$:

$$\bigl|\,\|P - C\|_2 - R\,\bigr| \le \frac{1}{2}$$

**Gap-Free Connectivity Proof:** Consider any two 4-adjacent grid points $P_1, P_2$ ($\|P_1 - P_2\|_2 = 1$) straddling the circle ($d_1 \le R \le d_2$). By the triangle inequality, $d_2 - d_1 \le \|P_2 - P_1\|_2 = 1$, so:

$$\min(R - d_1,\; d_2 - R) \le \frac{d_2 - d_1}{2} \le \frac{1}{2}$$

Thus, every grid edge crossed by the circle contributes at least one endpoint to the highlighted set, guaranteeing an unbroken perimeter even for arbitrary fractional centers.

**$O(R)$ Bounded-Annulus Pruning:** Instead of scanning all $N^2 = 400$ points, `CircleRasterizer::rasterize` restricts evaluation to the annulus $[R - 0.5,\; R + 0.5]$:
- Row range is bounded to $\bigl[\lceil c_y - (R + 0.5)\rceil,\; \lfloor c_y + (R + 0.5)\rfloor\bigr] \cap [0, N - 1]$.
- For each row $y$ with $\Delta y = y - c_y$, the outer circle defines the column span $[c_x - \Delta x_{\text{out}},\; c_x + \Delta x_{\text{out}}]$ where $\Delta x_{\text{out}} = \sqrt{(R + 0.5)^2 - \Delta y^2}$.
- Whenever $|\Delta y| < R - 0.5$ and $R > 0.5$, the inner circle defines $\Delta x_{\text{in}} = \sqrt{(R - 0.5)^2 - \Delta y^2}$, allowing the entire interior interval $(c_x - \Delta x_{\text{in}},\; c_x + \Delta x_{\text{in}})$ to be **skipped in $O(1)$**.

For degenerate zero-radius clicks centered between four grid points where no point lies within $R + 0.5$, a local $3 \times 3$ neighborhood fallback selects the lattice point(s) minimizing $|d - R|$.

### 1.5 Inner and Outer Circle Calculation
Over the set $S$ of highlighted points, the exact bounding radii centered at the user's original continuous center $C$ are computed as:

$$R_{\text{inner}} = \min_{P \in S} \|P - C\|_2, \qquad R_{\text{outer}} = \max_{P \in S} \|P - C\|_2$$

Three circles centered at $C$ are then rendered:
1. Original circle $(C, R)$ in **thick blue** (`3.0 px`).
2. Inner circle $(C, R_{\text{inner}})$ in **thin red** (`1.2 px`).
3. Outer circle $(C, R_{\text{outer}})$ in **thin red** (`1.2 px`).

---

## 2. Problem 2 — Best-Fit Circle

### 2.1 Point-Selection Process (`CircleFitCanvas`)
Clicking near any lattice point calls `GridViewport::hitTestGridPoint(x, y, outCoord, 0.45)`, which transforms the click into continuous grid space, finds the nearest integer lattice index within `[0, 19]^2`, and accepts the hit if the Euclidean distance to that lattice point is $\le 0.45$ grid units. Valid hits toggle the point between `Gray` and `Blue` and clear any previously fitted circle until `G` is pressed again.

### 2.2 Least-Squares Circle-Fitting Approach (`CircleFitter`)
A simple algebraic fit (Kåsa least squares) minimizes $\sum (d_i^2 - R^2)^2$, which exhibits well-known inward radius bias when points span only a partial arc. `CircleFitter` uses a two-stage hybrid algorithm to converge rapidly to the **true geometric (Euclidean) least-squares optimum**:

#### Stage 1: Centroid-Centered Taubin Algebraic Initializer
1. Translate points by centroid $(\bar{x}, \bar{y})$: $u_i = x_i - \bar{x}$, $v_i = y_i - \bar{y}$, $z_i = u_i^2 + v_i^2$.
2. Compute centered moments $M_{xx}, M_{yy}, M_{xy}, M_{xz}, M_{yz}, M_{zz}$ and $M_z = M_{xx} + M_{yy}$.
3. Solve Taubin's gradient-weighted characteristic cubic for the smallest positive root $\eta$ via Newton iteration from $\eta = 0$:
   $$P(\eta) = 4 M_z \eta^3 + c_2 \eta^2 + c_1 \eta + c_0 = 0$$
   Recover $(c_u, c_v)$ from the $2 \times 2$ linear system and $R^{(0)} = \sqrt{c_u^2 + c_v^2 + M_z - 2\eta}$.

#### Stage 2: Geometric Orthogonal-Distance Levenberg-Marquardt
Minimize the true orthogonal sum of squared residuals:

$$E(c_x, c_y, R) = \sum_{i=1}^{n} r_i^2, \qquad r_i = d_i - R, \qquad d_i = \sqrt{(x_i - c_x)^2 + (y_i - c_y)^2}$$

The Jacobian row for point $i$ ($d_i > 0$) is:

$$\mathbf{J}_i = \left[\frac{\partial r_i}{\partial c_x},\; \frac{\partial r_i}{\partial c_y},\; \frac{\partial r_i}{\partial R}\right] = \left[-\frac{x_i - c_x}{d_i},\; -\frac{y_i - c_y}{d_i},\; -1\right]$$

At each iteration, the Marquardt-scaled damped normal equations are solved:

$$\bigl(\mathbf{J}^T \mathbf{J} + \lambda \operatorname{diag}(\mathbf{J}^T \mathbf{J})\bigr)\,\Delta = -\mathbf{J}^T \mathbf{r}$$

Candidate steps with $R + \Delta_R > 0$ that reduce $E$ are accepted ($\lambda \leftarrow 0.3\lambda$); rejected steps increase damping ($\lambda \leftarrow 10\lambda$). Convergence typically occurs in under 10 iterations.

### 2.3 Gaussian Elimination (`LinearAlgebra::solveLinearSystem`)
The $3 \times 3$ (and $5 \times 5$ for ellipses) normal equations are solved from scratch without third-party libraries using **Gaussian elimination with scaled partial pivoting**:
1. Compute each row's infinity-norm scale factor $s_i = \max_j |A_{ij}|$.
2. At column $k$, pick pivot row $p \ge k$ maximizing $|A_{pk}| / s_p$ to prevent loss of significance across differently scaled parameters.
3. Perform forward elimination followed by back-substitution, returning `false` if any scaled pivot falls below `singularityTol` ($10^{-12}$ / $10^{-14}$).

### 2.4 Invalid-Input Handling
- **$n < 2$ points**: Returns `FitStatus::InsufficientPoints` and prints guidance to the console without drawing.
- **$n = 2$ distinct points**: Returns the exact diametric circle $C = \frac{P_0 + P_1}{2}$, $R = \frac{\|P_1 - P_0\|_2}{2}$.
- **Collinear points ($n \ge 3$)**: Detected via the eigenvalues of the $2 \times 2$ covariance matrix ($\lambda_{\min} \le 10^{-10}\lambda_{\max}$); returns `FitStatus::CollinearPoints` cleanly with no division by zero or `NaN` rendering.

---

## 3. Extra Credit — Best-Fit Ellipse (`EllipseFitter`)

An unconstrained quadratic conic $Ax^2 + Bxy + Cy^2 + Dx + Ey + F = 0$ can fit hyperbolas or parabolas on partial arcs. `EllipseFitter` solves this using a two-stage constrained geometric pipeline:

### Stage 1: Halíř & Flusser (1998) Direct Conic Fit
1. Center points at $(\bar{x}, \bar{y})$ and scale isotropically by RMS spread $\sqrt{\operatorname{tr}(\Sigma)}$.
2. Partition the design matrix into quadratic terms $D_1 = [x^2, xy, y^2]$ and linear terms $D_2 = [x, y, 1]$, forming $S_1 = D_1^T D_1$, $S_2 = D_1^T D_2$, $S_3 = D_2^T D_2$.
3. Enforce the ellipse constraint $4AC - B^2 = \mathbf{a}_1^T C_1 \mathbf{a}_1 = 1$ via the $3 \times 3$ Schur-complement reduction:
   $$S_{\text{red}} = S_1 - S_2 S_3^{-1} S_2^T, \qquad M = C_1^{-1} S_{\text{red}}$$
4. Solve $\det(\lambda I - M) = \lambda^3 - t_1\lambda^2 + t_2\lambda - t_3 = 0$ analytically via Vieta's trigonometric cubic solver, and extract the nullspace vector of $(M - \lambda I)$ using $3 \times 3$ Jacobi diagonalization of $(M - \lambda I)^T (M - \lambda I)$ (exact even when $\lambda = 0$ on noise-free ellipses).
5. Convert the conic eigenvector satisfying $4AC - B^2 > 0$ into canonical parameters $(c_x, c_y, a, b, \theta)$.

### Stage 2: Envelope-Theorem Orthogonal-Distance Levenberg-Marquardt
1. Transform each point $P_i$ into the ellipse's local first-quadrant frame $(|u|, |v|)$ and find the exact closest point $(a \cos t^*, b \sin t^*)$ on $[0, \pi/2]$ by solving $(a^2 - b^2)\cos t \sin t - a|u|\sin t + b|v|\cos t = 0$ via bracketed Newton-Raphson (with closed-form handling inside the evolute on coordinate axes).
2. By the **Envelope Theorem**, the exact gradient of the signed orthogonal distance $r_i$ with respect to $(c_x, c_y, a, b, \theta)$ uses only the outward unit normal $\mathbf{n}_i$ at the closest point:
   $$\frac{\partial r_i}{\partial c_x} = -n_x, \quad \frac{\partial r_i}{\partial c_y} = -n_y, \quad \frac{\partial r_i}{\partial a} = -n_u \operatorname{sgn}(u)\cos t^*, \quad \frac{\partial r_i}{\partial b} = -n_v \operatorname{sgn}(v)\sin t^*, \quad \frac{\partial r_i}{\partial \theta} = n_u e_v - n_v e_u$$
3. Refine $(c_x, c_y, a, b, \theta)$ via $5 \times 5$ damped Levenberg-Marquardt. For $2 \le n \le 4$ points (where a 5-DOF ellipse is underdetermined), `EllipseFitter` delegates to `CircleFitter` to return the minimum-eccentricity ellipse.
