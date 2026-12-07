# Math helpers

Xenosaga Episode III has no single math library. Vector, matrix, quaternion and curve code is spread over several small libraries that follow different habits: the `MMath` library of the effect, battle and field code, a family of "current matrix" functions that keep a matrix inside the VU0 vector unit, the quaternion helpers of the effect and animation code, and a handful of small files with line tests, easing curves, wrap-around counters and the pulsing values of the menus.

All of them use the same vector and matrix types and the same layout conventions, and almost all arithmetic runs on the VU0 unit of the PlayStation 2. The system library that owns the plain `xgl` vector and matrix functions (`src/main/xgl_2.c`) is described in [xgl.md](xgl.md). The model library that draws with the current matrix is described in [pxy.md](pxy.md), the effect code that is the largest user of `MMath` in [sef.md](sef.md) and [sdv.md](sdv.md), and the animation library that is the largest user of the `xglCur` functions in [animation.md](animation.md).

[← Back to the overview](../README.md)

## Files

| File | Prefix | Contents |
| --- | --- | --- |
| `src/main/m_math.c` | `MMath` | 76 functions. Mersenne Twister random numbers, angle differences, Hermite, Catmull-Rom, Bezier and B-spline points, vector lengths and distances, directions and angles, vector division and interpolation, rotation of a matrix about the axes, matrix multiply, scale, translate, transpose and inverse, projection to the screen with and without clipping, and two quaternion functions |
| `src/main/mmathHermite.c` | `MMath`, `vu0` | The evaluation of a Hermite key track at a time, a matrix copy that replaces row 3, and the conversion of a direction to pitch and yaw |
| `src/main/mmathMatrixBetweenVectors.c` | `MMath`, `matuzawaTest` | A hand-written matrix from two directions, and the two entry points of a small developer module whose name comes from a string in the game |
| `src/main/vu0_vector.c` | `vu0` | Normalising the vector in `vf20`, a vector copy that sets w, two matrix multiplies of the VU0 current matrix, and a counter of effect slots |
| `src/main/vu0_matrix.c` | `vu0` | A third multiply of the VU0 current matrix and its set-to-rotation functions for the three axes |
| `src/main/vu0_rotate.c` | `vu0` | The same current matrix: rotate about an axis, the three Euler orders, transform a point, translate, and build a rotation from a direction |
| `src/main/vu0Normalize.c` | `vu0` | Three vector normalisations that write to a destination |
| `src/main/vu0Geometry.c` | `vu0` | Quaternion product, dot product, quaternion from axis and angle, axis and angle from a quaternion |
| `src/main/vu0Rotation.c` | `vu0` | Three products of a quaternion with a single-axis rotation, and two spherical interpolations |
| `src/main/quaternionAxis.c` | `quaternion`, `quat` | Quaternions for rotations about one axis, the shortest-arc quaternion, a product with an axis-angle quaternion, and the three rows of the rotation matrix of a quaternion |
| `src/main/quaternionMatrix.c` | `vu0`, `rotationMatrix` | Quaternion to matrix, matrix to quaternion, and the same with the rows normalised first |
| `src/main/xgl_cur_matrix.c` | `xglCur`, `Xrg`, `xgl` | The VU0 current matrix in `vf27` to `vf30`: set, get, multiply, apply, set to a rotation, translation or scale, multiply by the same. Next to it two quaternion functions, five small vector copies and the matrices they use |
| `src/main/vec2.c` | `vec2` | Two-dimensional vector helpers and a distance in the XY plane |
| `src/main/xzVector.c` | `xz` | A length clamp and a direction test on the ground plane, and two debug printers |
| `src/main/progressCurve.c` | `progressCurve` | Two easing curves on a 15-bit fixed-point progress value and the plain conversion of that value to a float |
| `src/main/cyclicValue.c` | `cyclicValue` | Step a number up or down inside a range with the wrap rule of a menu cursor |
| `src/main/cycleStep.c` | `cycleStep` | 24 small functions that step the value of a debug channel table with fixed ranges |
| `src/main/sineWaves.c` | `sineWaves` | Three pulsing values that screens use for blinking, plus two functions that draw with them |
| `src/main/TiVu0.c` | `tiVu0` | A skew matrix loaded from three numbers for the animation library, two assert stubs and a constant vector |
| `include/vu0_macro.h` | `Vu0` | The recurring VU0 macro-mode blocks as macros |
| `include/quadword.h` | `Quadword` | The 128-bit copy and clear macros |

The math functions of the C runtime (`sinf`, `cosf`, `fmodf`, `acosf`) come from the bundled runtime libraries, described in [runtime-libraries.md](../architecture/runtime-libraries.md). Some game code calls them and other code calls the VU0 versions. The choice follows the library and not the task. The `xglCur` rotation functions call `cosf` and `sinf`, while all of `MMath` and all of the `vu0` functions use the VU0 sine and cosine routines.

The file `src/main/cur_matrix_asm.c` holds the other half of the current matrix: projection to the screen, the view scale and the box test. It belongs to [pxy.md](pxy.md) and is summarised in [Projection and clipping](#projection-and-clipping) below because the functions that set and read the same VU0 registers are on this page.

The flowchart below shows which part of the game uses which math library. The overlays use the macros of `include/vu0_macro.h` directly (`Vu0AddVectorXYZ`, `Vu0SubVectorXYZ`, `Vu0AddVector` and `Vu0SetOrigin` in `src/ov02/robo.c`, `robo_battle.c`, `robo_attackseq_state.c`, `movescript.c`, `battleFogLight.c` and `src/ov04/get.c`). The minigame overlay file `src/ov04/lights.c` calls `MMathNormalizeVector2` of the main executable.

```mermaid
flowchart LR
    subgraph users["Users"]
        EFF["effects: sef, sdv, sv"]
        ANI["Ti animation library,<br/>XenoActor"]
        FLD["field, actors, spawners,<br/>sound emitters"]
        OVL["overlays OV02 and OV04"]
        CAM["cameras"]
        MNU["menus and debug screens"]
        SCR["SB scripts"]
    end
    subgraph libs["Math libraries"]
        MM["MMath<br/>m_math.c, mmathHermite.c"]
        VU["vu0 current matrix<br/>vf26-vf29"]
        QT["quaternions<br/>vu0Geometry, vu0Rotation,<br/>quaternionAxis, quaternionMatrix"]
        CUR["xglCur current matrix<br/>vf27-vf30"]
        SM["small helpers:<br/>distance, xzVector,<br/>progressCurve"]
        UI["cyclicValue, cycleStep,<br/>sineWaves"]
        VM["vu0_macro.h macros"]
        NAT["math natives"]
    end
    EFF --> MM
    EFF --> VU
    EFF --> QT
    ANI --> CUR
    ANI --> QT
    FLD --> MM
    FLD --> SM
    OVL --> VM
    OVL --> MM
    CAM --> SM
    MNU --> UI
    SCR --> NAT
    NAT --> MM
```

## Conventions

### Types

All libraries use the types of `include/shared.h`, plus a few that live in library headers or inside a single source file.

| Type | Definition | Use |
| --- | --- | --- |
| `Vector4` | struct of four floats `x`, `y`, `z`, `w` | Points, directions, colours, Euler angles, quaternions |
| `AlignedVector4` | `Vector4` aligned to 16 bytes | Vectors that are moved as whole quadwords. Most quaternion functions take this type. `vu0QuaternionRotateAboutX`, `Y` and `Z`, the `MMathQuat` functions and `XrgQuaternionFromVectors` take a plain `Vector4` |
| `DoublewordAlignedVector4` | `Vector4` aligned to 8 bytes | Vectors copied as two 64-bit words |
| `DoublewordVector4` | union of a `Vector4` and two 64-bit words `words[2]` | Vectors where the code really reads the two words |
| `Matrix4` | `float[4][4]` | A 4 x 4 matrix of 64 bytes |
| `Matrix` (`include/main/xgl_2.h`) | union of 16 floats `elements`, a `Matrix4` `rows`, 4 x 4 ints `words`, four 128-bit `quadwords` and four `Vector4` `vectors` | One matrix seen in five ways. The quaternion code uses `elements` and `vectors` |
| `ScreenVector4` (`include/main/xgl_2.h`) | ints `x`, `y`, `z` and a float `w` | A projected point in GS fixed point |
| `HermiteVector` (`src/main/m_math.c`) | another name for `Vector4` | Control points and tangents of Hermite curves |
| `MMathHermiteKey` (`src/main/mmathHermite.c`) | 16-byte record, see [Hermite key tracks](#hermite-key-tracks) | One key of a track |
| `QuaternionView` (`src/main/quaternionMatrix.c`) | union of `float components[4]` and a `Vector4` | A quaternion the code indexes |
| `XzPoint` (`src/main/xzVector.c`) | floats `x`, `unk_04`, `z` | A direction on the ground plane. Its y field is never read |

A vector always has four floats, also when only x, y and z mean something. VU0 loads and stores 16 bytes at a time, so a three-float vector would not be cheaper and would not fit the registers.

Many functions come in two versions. The plain version works on all four components. The `XYZ` version works on x, y and z and passes w through from one of its sources. The source of w is not always the same operand. `MMathVectorInterpolation` and `MMathSubVectorMulS` keep the w of the first vector, `MMathNormalizeVector2` and `MMathVectorCrossProduct` set w to 1, and `MMathDivVector4` divides w like the other lanes.

### Matrix layout: rows

A `Matrix4` is four rows of four floats. Rows 0, 1 and 2 are the X, Y and Z axes of the transformed space and row 3 is the translation. The macro `Vu0MMathSetTranslation` in `include/vu0_macro.h` stores a point as "row 3, +48". The same layout is visible in the quaternion code, where `vu0QuatToMatrix` stores row 3 as (0, 0, 0, 1) from `vf0`.

```
            lane x   lane y   lane z   lane w        byte offset
 m[0] = (    Xx,      Xy,      Xz,      0   )        +0     X axis
 m[1] = (    Yx,      Yy,      Yz,      0   )        +16    Y axis
 m[2] = (    Zx,      Zy,      Zz,      0   )        +32    Z axis
 m[3] = (    Tx,      Ty,      Tz,      1   )        +48    translation
```

A vector is a **row vector** and the matrix stands on its right. The transformed vector is a weighted sum of the four rows:

```
v' = v.x * m[0] + v.y * m[1] + v.z * m[2] + v.w * m[3]
```

This is what `MMathApplyMatrix` does on VU0 with one multiply for the first row and three multiply-adds into the accumulator. A point has w = 1 and therefore picks up the translation row. Several helpers do not read w at all and add the translation row unconditionally (`Vu0ApplyMatrixXYZ`, `Vu0ApplyCurrentMatrix`, `_CurTransformPoint`). `vu0TransformPoint` is not one of them: it weights row 3 by the w of its input like `MMathApplyMatrix`. The 3 x 3 versions stop after row 2 and so rotate a direction without moving it (`Vu0ApplyMatrix33XYZ`, `_CurTransformDirection`).

Each row fits one VU0 register. A matrix that is kept in VU0 as the current matrix therefore takes four registers, one per row.

### Order of multiplication

Every function that multiplies a matrix by something states its order in the code, and all of them follow one rule. The operand that is named first in the call is the one that is applied to a vertex first.

| Function | Result | Reading |
| --- | --- | --- |
| `MMathMulMatrix(out, rhs, lhs)` | each row of `lhs` weighted by the rows of `rhs` | `lhs` × `rhs`. A vertex goes through `lhs` and then through `rhs` |
| `xglCurMatrixMul(m)`, `_CurMatrixMul(m)`, `vu0CurMatrixMul(m)` | each row of `m` weighted by the rows of the current matrix | `m` × current. A vertex goes through `m` first |
| `vu0CurMatrixMulRight(rows)` | each row of the current matrix weighted by the four given rows | current × `rows`. A vertex goes through the current matrix first |
| `vu0CurMatrixMulRightAffine(rows)` | the same, with three given rows and (0, 0, 0, 1) as the fourth | current × `rows` for rows 0 to 2 of the current matrix. Row 3 is not touched |
| `MMathRotateMatrixX` and its siblings | the rotation applied to the rows of the given matrix | rotation × matrix |
| `MMathTranslateMatrix(out, m, t)` | row 3 plus `t.x` times row 0, `t.y` times row 1 and `t.z` times row 2 | translation × matrix. The offset is in the local axes of `m` |
| `vu0TranslateCurrent(t)` | the translation matrix on the right of the current matrix | current × translation. `t` is added to row 3 as it is, in world axes |

The consequence for the `xglCur` functions is the usual stack behaviour. The first call of a chain is the outermost transform, and each later call is applied to the vertices before the earlier ones. The joint code of the animation library, for example, calls `xglCurMulTranslate` with a rotation pivot and then the rotations, and later brackets the shear and `xglCurMulScaleXYZ` between `xglCurMulTranslate` with a scale pivot and `xglCurMulTranslate` with the negated scale pivot (see [animation.md](animation.md)). The rotation pivot is never subtracted again, as the chain under [The xglCur current matrix](#the-xglcur-current-matrix) shows.

The two translations differ on purpose. `vu0TranslateCurrent` moves the origin of the matrix by a world offset. `xglCurMulTranslate` and `MMathTranslateMatrix` move it along its own axes, which is how a child object is placed relative to a parent that is already in the current matrix.

### Axes, headings and pitch

The functions that turn a direction into angles agree with each other. `MMathCalcAngle`, `vu0DirectionToAngles` and `vu0SetRotationFromDirection` all compute

```
pitch = srsAtan2(-dy, sqrt(dx*dx + dz*dz))
yaw   = srsAtan2(dx, dz)
```

where `srsAtan2(a, b)` is the arc tangent of a / b with the quadrant fixed up (the function is in `src/main/seft.c` and works from `gSrsAtanTable`, a table of 1025 values atan(n / 1024) for n from 0 to 1024). A direction along +Z therefore has yaw 0, a direction along +X has yaw π/2, and a direction pointing up has a negative pitch. Rotation about Y by the yaw and then about X by the pitch turns the Z axis row of a matrix onto the direction. The vertical axis is y, and the functions with `XZ` in their name (`MMathCalcLengthXZ`, `MMathCalcDistXZ`, `xzClampVectorLength`, `xzDotWithinLimit`) work on the ground plane.

Rotation matrices follow from the row layout. A rotation by angle a about each axis is

```
 about X                 about Y                 about Z
 | 1    0    0 |         | c    0   -s |         |  c    s    0 |
 | 0    c    s |         | 0    1    0 |         | -s    c    0 |
 | 0   -s    c |         | s    0    c |         |  0    0    1 |
```

with c = cos a and s = sin a. These are the matrices that `vu0SetCurrentRotationX`, `Y` and `Z` build and that `xglCurSetRotateX`, `Y` and `Z` write into their matrices.

### Angles

Angles are radians in all functions of this page. The exceptions are the helpers named for degrees: `MMathDeg2RadVector` multiplies x, y and z by 0.017453292 and `MMathRad2DegVector` by 57.29578. Neither helper has a caller. The effect code stores its angles in degrees and converts them with constants of its own before it calls the rotation functions (`SEF_DEG_TO_RAD` in `src/main/sefGeometry.c`, `SDV_DEG_TO_RAD` in `src/main/sdv.c`, and the same factor in `src/main/seft.c`). The script natives of the `math` module take angles in hundredths of a degree and return their result times 10000, see [Script math natives](#script-math-natives).

`MMathCalcRotNear(from, to)` returns the signed difference `to - from` taken modulo 2π and then moved into the range -π to π, which is the shorter way round. `MMathCalcRotFar` moves the difference to the other half, so that its size is at least π, which is the longer way round. The code that turns an object towards a target uses the first one. `mapUnitRotateStart` in `src/main/stepMove.c` calls it for x, y and z and divides each result by the frame count to get a step per frame.

### Screen coordinates

The projection functions store a point the way the GS wants a vertex. X and y are fixed-point numbers with 4 fraction bits (the VU0 converts with `vftoi4`, a multiplication by 16 before the cut to an integer), z is an integer (`vftoi0`) and w is either a float or a clip mark. The camera supplies the scale and the offset: `XglCamera.screen.screenScale` and `screenOffset` in `include/main/xgl_2.h` are two `Vector4` values, and the position that comes out is `point × scale / w + offset`. [xgl.md](xgl.md) describes the camera and [rendering.md](../architecture/rendering.md) the GS side.

## The VU0 unit in plain terms

The main processor of the PlayStation 2 (the EE) has two vector units. VU1 runs the geometry programs of the model library (see [pxy.md](pxy.md)). **VU0** is tightly coupled to the EE and is the unit all the math code on this page uses.

VU0 has 32 vector registers, `vf0` to `vf31`. Each holds four floats in the lanes x, y, z and w, and one instruction works on all four lanes at once. `vf0` is the constant (0, 0, 0, 1), which the code uses as its source of 0 and 1. There are 16 integer registers `vi0` to `vi15`, an accumulator `ACC` for multiply-add chains and a `Q` register that receives the result of a divide or a square root. The control registers named in the `ctc2` and `cfc2` instructions of this code are `vi18`, the clip flag register, and `vi27`, the start address for a microprogram call.

### Macro mode

In **macro mode** VU0 behaves like coprocessor 2 of the EE. The EE executes VU0 instructions one by one inside its own instruction stream. Data moves with these instructions:

- `lqc2` and `sqc2` load and store a vector register from memory.
- `qmtc2` and `qmfc2` move 128 bits between an EE register and a vector register. Only the low 32 bits matter when the value is one float. The variants `qmtc2.ni` and `qmfc2.ni` do not interlock with a running microprogram.
- `ctc2` and `cfc2` write and read VU0 integer and control registers.

The arithmetic instructions have a lane mask (`.xyz`, `.x` and so on) and can take one lane of the second operand as a scalar (`vmulx`, `vaddy`). `vopmula` and `vopmsub` together form a cross product. `vdiv`, `vsqrt` and `vrsqrt` put their result in `Q`, and `vwaitq` waits for it. The length of a vector in `MMathCalcLength` is computed like this:

```c
__asm__ __volatile__(
    "lqc2 vf1, 0(%1)\n\t"         /* load the vector */
    "vmul.xyz vf1, vf1, vf1\n\t"  /* square x, y, z */
    "vaddy.x vf1, vf1, vf1y\n\t"  /* x*x + y*y */
    "vaddz.x vf1, vf1, vf1z\n\t"  /* + z*z */
    "vsqrt Q, vf1x\n\t"           /* square root into Q */
    "vwaitq\n\t"
    "vaddq.x vf1, vf0, Q\n\t"     /* move Q into a register */
    "qmfc2.ni $8, vf1\n\t"
    "mtc1 $8, %0"                 /* the float result */
    : "=f"(length.x) : "r"(vector) : "$8", "memory");
```

Blocks of this kind are hardware code. They are written as inline assembly and the ones that repeat are collected as macros in `include/vu0_macro.h` (see [VU0 macros](#vu0-macros)). A few blocks need the clip flags of the unit. `ctc2 $0, $vi18` clears them, `vclipw.xyz` compares a transformed point with its own w, and `cfc2 $2, $vi18` reads the result. The projection functions mask it with 0x3f, six bits for the six clip planes.

### Micro mode and the resident microprogram

In **micro mode** VU0 runs a program from its own instruction memory while the EE continues. The EE starts a routine with `vcallms address`, or with `vcallmsr vi27` after it has written the address to the control register. The EE puts the arguments in agreed vector registers first and reads the result from agreed registers afterwards. To be sure the routine has ended, it reads the result with an interlocked transfer such as `qmfc2.i`, which waits until the running routine stops.

The game keeps one microprogram in VU0 for its whole run. `xglGeometryInit` in `src/main/xgl_2.c` initialises the random register of the unit and sends the DMA chain `xglVu0ResidentMicroprogram` on channel 0. The program itself is machine code of the unit and has no C source. What the C code shows about it is its list of entries and how they are called.

The code on this page calls two of them:

| Entry (byte address) | Callers | Passed in | Work | Result |
| --- | --- | --- | --- | --- |
| `0x20` | `xglSin`, `Vu0Sin`, the `vcallms 0x20` blocks of the `vu0`, `MMath` and quaternion code, the script native `sbNativeSine` | angle in radians in `vf4.x` | Sine | `vf1.x` |
| `0xE8` | `xglCos`, `Vu0Cos`, the `vcallms 0xE8` blocks, the script native `sbNativeCosine` | angle in radians in `vf4.x` | Cosine | `vf1.x` |

The other entries belong to the matrix stack of `xgl_2.c` and are named in that file `gXglMicroMatrixStackUnit`, `Mul`, `Reverse`, `Inverse`, `Scale`, `Trans`, `RotV`, `RotX`, `RotY`, `RotZ`, `PushUnit`, `Push`, `Pop`, `MulVector` and `RTPS`. They are described in [xgl.md](xgl.md).

A routine that needs both the sine and the cosine of one angle calls the program twice, as the three single-axis rotation functions of `src/main/vu0_matrix.c` do:

```mermaid
sequenceDiagram
    participant EE as EE (vu0SetCurrentRotationX)
    participant VU as VU0 microprogram
    EE->>VU: mfc1 + qmtc2.ni: angle into vf4
    EE->>VU: vcallms 0xE8
    Note over VU: cosine in vf1.x
    EE->>EE: vaddx.y vf27, vf0, vf1x and vaddx.z vf28, vf0, vf1x
    EE->>VU: qmtc2.ni: angle into vf4 again
    EE->>VU: vcallms 0x20
    Note over VU: sine in vf1.x
    EE->>EE: vaddx.z vf27, vf0, vf1x and vsubx.y vf28, vf0, vf1x
```

The code writes the argument with the non-interlocking `qmtc2.ni` and reads the result with an ordinary or interlocked transfer (`qmfc2.i`). The read waits until the routine has finished.

### Two current matrices

A "current matrix" is a matrix that stays in VU0 registers between calls, so that a chain of small functions can build it step by step without loading and storing 64 bytes each time. This page covers two interfaces of this kind. Each one keeps its matrix in a different set of four registers.

| Interface | Registers | Files | Main users |
| --- | --- | --- | --- |
| `xglCur`, `_Cur`, `Vu0SetCurrentMatrix` | `vf27` to `vf30`, one row per register | `src/main/xgl_cur_matrix.c`, `src/main/cur_matrix_asm.c` | The `Ti` animation library (`TiMotionSolver.c`, `TiGlobalColl.c`, `TiPartsAnim.c`, `TiDynamicsColl.c`), `XenoActor`, the model library |
| `vu0...` | `vf26` to `vf29` | `src/main/vu0_matrix.c`, `src/main/vu0_rotate.c`, `src/main/vu0_vector.c` | The effect code (`seft.c`, `sefGeometry.c`, `sefRibbon.c`), `sv_get_image_item.c` |
| `xglMatrixStack...` | `vf28` to `vf31`, the top of the matrix stack | `src/main/xgl_2.c` and the resident VU0 microprogram | The matrix stack of the system library, described on [xgl](xgl.md) |

The register sets overlap, as the layout below shows. Row 0 of the `vu0` interface is row 1 of the `xglCur` interface, and the top of the matrix stack shares three registers with both. The projection functions add two more registers to the `xglCur` set: `vf25` holds the view scale and `vf26` the view translation (`Vu0SetViewScaleTranslation`), and `vf12` to `vf19` hold the clip matrices (`Vu0SetClipMatrices`).

```
 register        vf25    vf26    vf27    vf28    vf29    vf30    vf31
 vu0 functions           row 0   row 1   row 2   row 3
 xglCur / _Cur                   row 0   row 1   row 2   row 3   scratch
 matrix stack                            row 0   row 1   row 2   row 3
 _Cur projection scale   trans                                   point
```

A library therefore cannot trust its matrix after another library has run. The users of the `xglCur` functions load their matrix at the start of each chain (`xglCurMatrixSet`, or `tiVu0LoadIdentityMatrix`, which nine source files reference, most of them in the animation and actor code but also `seft.c` and `gifState.c`) and store the result to memory at the end (`xglCurMatrixGet`), so no chain depends on what an earlier one left behind. The effect code does the same with `vu0SetCurrentRotationY` or its own inline helper `VuLoadCurrentMatrix` in `src/main/sefGeometry.c`, which loads rows 0 to 2 of a matrix into `vf26` to `vf28` and sets `vf29` to (0, 0, 0, 1). The macro `SEF_ROTATE_CURRENT_MATRIX` of the same file loads the identity this way and then turns it about X and Z.

A few functions write the other set as a side effect. The macros `Vu0ApplyMatrixXYZ`, `Vu0ApplyMatrix33XYZ` and `Vu0ApplyMatrix2XYZ` load their matrix into `vf27` to `vf30` and so replace the `xglCur` matrix. `vu0CopyMatrixWithTranslation` in `src/main/mmathHermite.c` moves its result through `vf26` to `vf29`, so afterwards the `vu0` current matrix equals the copied matrix. Every `vu0` set or rotate function writes `vf26`, which is also the view translation of the projection, so after a `vu0` chain the projection needs a fresh `_CurSetViewScaleTrans` before the next `_CurRotTransPersClipScreen`.

The flowchart shows which functions write which registers.

```mermaid
flowchart TD
    V["vu0SetCurrentRotation*, vu0RotateCurrent*<br/>vu0CopyMatrixWithTranslation"] -->|"write"| A["vf26 to vf29<br/>vu0 current matrix"]
    X["xglCurMatrixSet, _CurMatrixSet<br/>Vu0ApplyMatrix*XYZ"] -->|"write"| B["vf27 to vf30<br/>xglCur current matrix"]
    T["_CurSetViewScaleTrans"] -->|"write"| C["vf25 scale<br/>vf26 translation"]
    A -.->|"share vf27 to vf29"| B
    A -.->|"share vf26"| C
```

## Quadword copies

File: `include/quadword.h`

The EE has 128-bit general registers. The instructions `lq` and `sq` load and store 16 bytes at once, so a whole `Vector4` moves in two instructions and a whole `Matrix4` in eight. The game writes these copies as small inline-assembly blocks and the header collects them as 11 macros.

| Macro | Effect |
| --- | --- |
| `QuadwordCopy(d, v)` | `*d = *v`, one 16-byte vector, through register `$2` |
| `QuadwordZero(d)` | `*d = 0`, stored from the zero register |
| `QuadwordCopyMatrix(d, v)` | Copy a 64-byte matrix, load and store interleaved row by row |
| `QuadwordZeroMatrix(d)` | Clear a matrix |
| `QuadwordCopyT0(d, v)` | One vector through register `$8` |
| `QuadwordCopyA0(d, v)` | One vector through register `$4` |
| `QuadwordCopyT0NoClobber(d, v)` | The same as `QuadwordCopyT0` without the memory clobber, so the surrounding C code may keep memory values in registers across it |
| `QuadwordCopyMatrixT0(d, v)` | A matrix with all four loads first, through `$8` to `$11` |
| `QuadwordMergeMatrixPosition(d, m, p)` | Rows 0 to 2 from `m`, row 3 from the vector `p` |
| `QuadwordCopyArray(d, v, n)` | A loop over `n` quadwords |
| `QuadwordCopyMatrixArray(d, v, n)` | A loop over `n` blocks of 64 bytes |

`lq` and `sq` ignore the low four bits of the address, so both addresses must be 16-byte aligned. This is why so many structures keep their vectors on 16-byte boundaries and why `AlignedVector4` exists.

`QuadwordMergeMatrixPosition` relies on the row layout: a matrix with a new position is the three axis rows of the old matrix plus a point as row 3. The two loop macros advance their pointers and count down, so they need at least one element. A count of 0 would wrap around and copy about four billion elements.

On this page `QuadwordCopyT0` is used by `vu0CopyVectorSetW` and `QuadwordCopyMatrixT0` by `MMathCalcVectorMatrixZ`. The macro `QuadwordCopyT0` appears in 22 source files of the executable and `QuadwordCopy` in 20.

The vector comparison functions of `MMath` use the multimedia instructions of the EE instead of VU0. `MMathIsVectorEqual` loads both vectors with `lq`, takes their bit difference with `pxor` and clears a result of 1 with two `movn`. The first `movn` tests the low 64 bits of the difference, which hold x and y. Between the two tests `MMathIsVectorEqual` runs `pexew`, which exchanges words 0 and 2, so the second test sees z and y again and w is never compared. The function therefore tests x, y and z, although its comment calls it a 128-bit test. `MMathIsVectorEqual4` brings the upper 64 bits down with `pcpyud` instead and so compares all four lanes. The comparison is bitwise, so `-0.0` and `0.0` are different and a NaN equals itself. Only `MMathIsVectorEqual` has callers, in `src/main/seft.c` and `src/main/sv_get_image_item.c`.

## VU0 macros

File: `include/vu0_macro.h`

Each macro is one macro-mode block. It loads its operands into fixed VU0 registers with `lqc2`, runs a few VU0 instructions and stores the result with `sqc2`. The comment at the top of the header gives the rule behind the file. Each library has its own register convention, so the same operation written by two libraries is two macros. The header defines 40 of them.

| Group | Macros | Registers |
| --- | --- | --- |
| Shared vector operations | `Vu0AddVectorXYZ`, `Vu0SubVectorXYZ` | `vf2`, `vf3`, second operand loaded first |
| The same through other registers | `Vu0SubVectorXYZ12` (`vf1`, `vf2`), `Vu0SubVector`, `Vu0AddVector`, `Vu0MulVector` (all four lanes) | `vf1`, `vf2`, or `vf20`, `vf21` |
| Effect library | `Vu0SefAddVectorXYZ`, `Vu0SefSubVectorXYZ`, `Vu0SefMulVectorXYZ`, `Vu0SefScaleVectorXYZ`, `Vu0SefScaleVectorXYZNI`, `Vu0SefIntToFloatVector` | `vf1`, `vf2` |
| Effect library particle state | `Vu0SefSetInverseView`, `Vu0SefSetRotation`, `Vu0SefQuadCornersXY`, `...XZ`, `...YZ` | `vf16` to `vf19`, `vf13` to `vf15`, `vf1` to `vf7` |
| Matrices | `Vu0ApplyMatrixXYZ`, `Vu0ApplyMatrix33XYZ`, `Vu0ApplyMatrix2XYZ` | Matrix in `vf27` to `vf30`, vector in `vf31` |
| Constants | `Vu0UnitMatrix`, `Vu0CopyUnitMatrix`, `Vu0SetOrigin`, `Vu0MMathCopyPoint`, `Vu0MMathSetTranslation` | `vf0` to `vf3` |
| Current matrix `vf26` to `vf29` | `Vu0SetCurrentIdentity` | `vf26` to `vf29` |
| Current matrix `vf27` to `vf30` | `Vu0SetCurrentMatrix`, `Vu0GetCurrentMatrix`, `Vu0ApplyCurrentMatrix`, `Vu0CurrentRotTransPersClip` | `vf27` to `vf31`, `vf23`, `vf25`, `vf26` |
| Projection and clip state | `Vu0SetViewScaleTranslation`, `Vu0SetClipMatrices` | `vf25`, `vf26`, and `vf12` to `vf19` |
| Model library | `Vu0DistanceSquaredXYZ` | `vf10`, `vf11` |
| Micro subroutine calls | `Vu0Sin`, `Vu0SinNI`, `Vu0Cos`, `Vu0CallMicro`, `Vu0CallMicroArgument`, `Vu0CallMicroVector`, `Vu0CallMicroResult` | `vf4` in, `vf1` out, `vi27` |

`Vu0UnitMatrix` builds the identity without reading memory. `vf0` is (0, 0, 0, 1). The instruction `vmr32` rotates the four lanes of a register by one place, so three rotations of `vf0` give (0, 0, 1, 0), (0, 1, 0, 0) and (1, 0, 0, 0), and the four registers are stored as rows 3 down to 0. `Vu0SetOrigin` stores `vf0` itself, the point (0, 0, 0, 1). `Vu0MMathCopyPoint` copies a vector and forces its w to 1, and `Vu0MMathSetTranslation` does the same into row 3 of a matrix. `Vu0CopyUnitMatrix` copies the identity table `MMathUnitMatrix` for rows 0 to 2 and takes row 3 from `vf0`.

The three `Vu0SefQuadCorners` macros build the four corners of a sprite quad around a centre point, in the XY, XZ or YZ plane. They take the half width and the half height as floats and leave the corners in `vf1` to `vf4`. The effect library uses them for its particles, as described in [sef-drawing.md](sef-drawing.md).

`Vu0CurrentRotTransPersClip` is the "rotate, translate, perspective" step as one macro. It transforms a point by the current matrix in `vf27` to `vf30`, runs the clip test against w, multiplies by 1 / w, applies the scale in `vf25` and the offset in `vf26`, converts x and y to 12.4 fixed point and z to an integer, and returns the low six clip flag bits. `_CurRotTransPersClipScreen` in `src/main/cur_matrix_asm.c` is the same block as a function, with differences described in [Projection and clipping](#projection-and-clipping).

`Vu0Sin` and `Vu0Cos` call the two trigonometry entries of the resident microprogram directly with `vcallms`. `Vu0SinNI` differs only in using the non-interlocked move `qmtc2.ni` for the argument. The four `Vu0CallMicro` macros are the building blocks of the matrix stack functions: write the entry address divided by 8 to `vi27`, optionally place one argument in `vf4`, call with `vcallmsr` and optionally read `vf1`.

The macros are the shared vocabulary of the game code. `Vu0SubVectorXYZ` is used by 11 source files, `Vu0AddVectorXYZ` by 10, `Vu0SetOrigin` by 9 and `Vu0AddVector` by 8, among them the battle and minigame overlays.

## MMath

Files: `src/main/m_math.c`, `src/main/mmathHermite.c`, `src/main/mmathMatrixBetweenVectors.c`

`MMath` is the general vector library of the game. Its 76 functions in `src/main/m_math.c` are almost all written as one block of VU0 macro-mode code each, and most take the destination as their first parameter and return it. The two constants `MMathUnitVector` (the point (0, 0, 0, 1)) and `MMathUnitMatrix` (the identity) are defined at the top of the file. Several functions use them as the default when a pointer parameter is null: `MMathCalcAngle` replaces a null source or target by `MMathUnitVector` and the rotation functions replace a null matrix by `MMathUnitMatrix`. The assembler idiom is `lui`, `addiu` and `movz` inside the block.

The largest users are the effect code (`seft.c`, `sefGeometry.c`, `sefLinkedObject.c`, `sefRibbon.c`, `sdv.c`), `sv_get_image_item.c`, and the field code for actors and spawners (`doorSpawner.c`, `treasureBoxSpawn.c`, `breakablePart.c`, `playerController.c`, `stageState.c`, `stepMove.c`). Of the 76 functions, 33 have no caller outside `m_math.c`, and five of those are used by other functions of the same file (the two static helpers of the B-spline function, `MMathCalcAngle`, `MMathRotateMatrixYX` and `MMathCalcVectorMatrixZ`). The tables below mark these functions.

### Mersenne Twister

The random number generator of `MMath` is the Mersenne Twister MT19937 in its 32-bit form. Its state is the array `MMathRandomState[624]` together with the index `MMathRandomIndex` and the last seed `MMathRandomLastSeed`.

| Constant | Value |
| --- | --- |
| State words `MT_STATE_WORDS` | 624 |
| Twist offset `MT_TWIST_OFFSET` | 397 |
| Upper and lower masks | `0x80000000` and `0x7FFFFFFF` |
| `MMathRandomMag01` | { 0, `0x9908B0DF` } |
| Seeding multiplier | 1812433253 |
| Tempering masks | `0x9D2C5680` and `0xEFC60000`, with shifts 11, 7, 15 and 18 |
| Initial `MMathRandomIndex` | 625 |

`MMathRandomSeed(seed)` fills the state: word 0 is the seed and word i is 1812433253 × (previous word xor previous word >> 30) + i. A seed of 0 does not mean zero. It means the previous seed plus `0x1571`, and because the previous seed starts at 0 the first call with 0 seeds the generator with 5489, the usual default seed of the algorithm.

`MMathRandomNext` returns the next tempered 32-bit word. When the 624 words are used up it regenerates all of them first. The initial index of 625 means "never seeded", and the function then calls `MMathRandomSeed(0)` itself. The only call of `MMathRandomSeed` in the source is `MMathRandomSeed(0)` in `sefNoiseInit` (`src/main/sefGeometry.c`), which then draws the 1027 samples of the noise table of the effect code. When that call is the first seeding, the seed is 5489. When `MMathRandomNext` has already seeded the generator itself, the last seed is 5489 and the call seeds it with 10978. No code seeds it from a clock or a counter. The field step `gameMainPlayStep` in `src/main/gameScene.c` calls `MMathRandomNext` once per frame and throws the value away, so the numbers drawn later depend on the number of frames played.

```mermaid
flowchart TD
    A["MMathRandomNext"] --> B{"index >= 624?"}
    B -- no --> E["y = state[index], index + 1"]
    B -- yes --> C{"index == 625?"}
    C -- yes --> D["MMathRandomSeed(0):<br/>seed 5489"]
    C -- no --> F["regenerate the 624 words:<br/>twist with offset 397"]
    D --> F
    F --> G["index = 0"]
    G --> E
    E --> H["temper:<br/>y ^= y >> 11<br/>y ^= (y << 7) & 0x9D2C5680<br/>y ^= (y << 15) & 0xEFC60000<br/>y ^= y >> 18"]
    H --> I["return y"]
```

The other functions scale the 32-bit word:

| Function | Result | Scale |
| --- | --- | --- |
| `MMathRandomNext` | 32-bit integer | none |
| `MMathMakeRandomInt` | integer in 0 to 2³¹ - 1 | word >> 1 |
| `MMathMakeRandom` | float in [0, 1) | word × 2.3283064e-10, which is 2⁻³² |
| `MMathMakeRandomSigned` | float in [-1, 1) | word × 4.656613e-10 - 1, which is 2⁻³¹ - 1 |
| `MMathMakeRandom2PI` | angle in [0, 2π) | word × 1.462918e-09, which is 2π / 2³² |
| `MMathMakeRandomPI` | angle in [-π, π) | the same minus 3.1415927 |

`MMathMakeRandomInt` is the generator behind the script native `sbNativeRandomRange` (low + random % (span + 1)), the spawn counts in `mapUnitHelpers.c` and the choice of one of three voices in `playerController.c`. `MMathMakeRandom2PI` gives the random angles of the jitter marks in `damageNumbers.c`. `MMathMakeRandomPI` has no caller. A second generator exists in `src/main/xgl_2.c` and is covered in [xgl.md](xgl.md).

### Angle differences

`MMathCalcRotNear` and `MMathCalcRotFar` take two angles in radians. Both compute `fmodf(to - from, 2π)`. The near version then adds or subtracts 2π when the result is larger than π in size, so the result lies in [-π, π]. The far version adds or subtracts 2π when the result is smaller than π in size, so the result is at least π in size. `MMathCalcRotFar` has no caller.

### Lengths and distances

All length and distance functions return a float and read x, y and z (or the lanes in their name). The VU0 computes the squares, adds the lanes into x, and takes the square root with `vsqrt`.

| Function | Value |
| --- | --- |
| `MMathCalcLength` | √(x² + y² + z²) |
| `MMathCalcLengthSquared` | x² + y² + z², no square root. The effect code compares it with squared radii |
| `MMathCalcLengthXY`, `MMathCalcLengthXZ`, `MMathCalcLengthYZ` | The length of two lanes. `MMathCalcLengthYZ` has no caller |
| `MMathCalcDist(a, b)` | The distance from `a` to `b` in 3D |
| `MMathCalcDistSquared(a, b)` | The squared distance. The effect code compares it with a squared step |
| `MMathCalcDistXZ(a, b)` | The distance on the ground plane |

### Directions and angles

| Function | Result |
| --- | --- |
| `MMathNormalizeVector2(out, v)` | `v` divided by its length in xyz through `vrsqrt`, w set to 1. A zero vector is not tested |
| `MMathCalcDirVector(out, from, to)` | The unit vector from `from` to `to`. It stores the difference and normalises it in place |
| `MMathCalcDir(from, to)` | The heading from `from` to `to` on the ground plane, `srsAtan2(to.x - from.x, to.z - from.z)`. The definition says `void`, but the value stays in the float result register and the callers (`playerSpawner.c`, `stageState.c`, `rgDispModelRecord.c`, `playerController.c`) take it as a float heading |
| `MMathCalcAngle(out, from, to)` | out.x = pitch, out.y = yaw, see [Axes, headings and pitch](#axes-headings-and-pitch). A null pointer stands for the origin. Its users are the other functions of `m_math.c` (`MMathCalcLookAtMatrix`, `MMathCalcMatrixVector` and `MMathCalcAngleMatrixZ`) |
| `MMathCalcOffset(out, p, d)` | The point `p.xyz + d.w × (sin a cos b, sin b, cos a cos b)` with `a = p.w + d.y` and `b = d.x`. w is taken from `p`. No caller |
| `MMathCalcOffsetXYZ(out, p, d)` | `p.xyz + d.xyz` with `d` turned about the Y axis by the angle in `p.w`. Heading-relative offset of a point. No caller |

### Vector arithmetic

| Function | Result |
| --- | --- |
| `MMathSubVectorMulS(out, a, b, s)` | (a - b) × s in xyz, w from `a` |
| `MMathSubVectorDivS(out, a, b, s)` | (a - b) / s in xyz, through one `vdiv` for 1 / s. Used by `stepMove.c` |
| `MMathDivVector(out, a, b)` | Lane-wise `a / b` in x, y and z, three separate `vdiv`, w from `a`. No caller |
| `MMathDivVector4(out, a, b)` | The same for all four lanes. No caller |
| `MMathDivVectorS(out, v, s)` | `v.xyz / s`, w from `v` |
| `MMathDivVectorS4(out, v, s)` | All four lanes divided by `s`. No caller |
| `MMathVectorDotProduct(a, b)` | Dot product of xyz as a float |
| `MMathVectorCrossProduct(out, a, b)` | Cross product of xyz, w set to 1 |
| `MMathVectorInterpolation(out, a, b, t)` | a × (1 - t) + b × t in xyz, w from `a`. No caller |
| `MMathClampVectorXYZ(out, v, min, max)` | x, y and z limited to the range with `vmaxx` and `vminix`, w kept |
| `MMathIsVectorEqual(a, b)`, `MMathIsVectorEqual4(a, b)` | Bit equality of x, y and z, or of all four lanes, see [Quadword copies](#quadword-copies) |
| `MMathDeg2RadVector`, `MMathDeg2RadVectorI` | xyz × 0.017453292. The `I` form converts an integer vector to float first. No caller |
| `MMathRad2DegVector`, `MMathRad2DegVectorI` | xyz × 57.29578. The `I` form converts the result to integer. No caller |
| `MMathScaleVectorXYZ`, `MMathAddVectorXYZ` | Two static helpers of the B-spline function. xyz × s and xyz + xyz |

The division functions do not test for a zero divisor.

### Rotations and matrices

The nine rotation functions have the same shape: `MMathRotateMatrixX(out, matrix, angle)` for one axis, and `MMathRotateMatrixXY(out, matrix, angles)` for two or three axes with the angles taken from a `Vector4` (x for the X rotation, y for Y, z for Z). Their names give the order in which the axes are applied. A null `matrix` stands for the identity, so `MMathRotateMatrixYXZ(out, 0, angles)` builds a rotation from scratch. The sine and cosine of each angle come from the two micro entries one after the other, and the result is rotation × matrix.

| Function | Order of axes | Callers |
| --- | --- | --- |
| `MMathRotateMatrixX`, `Y`, `Z` | one axis | `X` in `sefLinkedObject.c`, `treasureBoxSpawn.c`, `breakablePart.c`, `doorSpawner.c` and `modelViewer.c`. `Y` in the same files and in `gameLoop.c` and `playerController.c`. `Z` only in `sefLinkedObject.c` |
| `MMathRotateMatrixXY`, `YX` | two axes | none |
| `MMathRotateMatrixXYZ` | X, Y, Z | `sdv.c` |
| `MMathRotateMatrixYXZ` | Y, X, Z | `seft.c`, `rg_dispmodel.c`, and `MMathCalcLookAtMatrix` |
| `MMathRotateMatrixZXY` | Z, X, Y | none |
| `MMathRotateMatrixZYX` | Z, Y, X | `sefGeometry.c` |

The other matrix functions are:

| Function | Result |
| --- | --- |
| `MMathApplyMatrix(out, m, v)` | `v` times `m` for all four lanes, see [Matrix layout: rows](#matrix-layout-rows). The most used function of the library, with callers in 13 files |
| `MMathMulMatrix(out, rhs, lhs)` | lhs × rhs, see [Order of multiplication](#order-of-multiplication) |
| `MMathScaleMatrix(out, m, s)` | Row i of `m` times lane i of the vector `s`, so x, y and z scale rows 0 to 2 and w scales the translation row |
| `MMathScaleMatrixRotS(out, m, s)` | Rows 0 to 2 times the float `s`, row 3 copied unchanged. A uniform scale that leaves the position alone |
| `MMathScaleMatrixS(out, m, s)` | All four rows times `s`, except that the w of row 3 stays. No caller |
| `MMathTranslateMatrix(out, m, t)` | Rows 0 to 2 copied, row 3 = row 3 + t.x × row 0 + t.y × row 1 + t.z × row 2 |
| `MMathTransposeMatrix3(out, m)` | The 3 x 3 block transposed, the fourth column kept. No caller |
| `MMathTransposeMatrix(out, m)` | The full 4 x 4 transpose. No caller |
| `MMathInvertAffineMatrix(out, m)` | The inverse, see below |
| `MMathCalcLookAtMatrix(out, from, to, position, roll)` | The angles from `MMathCalcAngle`, with `roll` as the z angle, turned into a YXZ rotation of the identity. A non-null `position` is stored in row 3 with w = 1. No caller |
| `MMathCalcMatrixVector(out, to)` | A Y, X rotation that turns the Z axis towards `to`, as seen from the origin. No caller |
| `MMathCalcVectorMatrixZ(out, m)` | The point (0, 0, 1, 1) transformed by a copy of `m` whose row 3 is the origin. That is the Z axis of `m` as a direction |
| `MMathCalcAngleMatrixZ(out, m)` | The pitch and yaw of that direction, used by the spawners |

`MMathInvertAffineMatrix` inverts a matrix whose upper 3 x 3 block is any invertible matrix and whose last column is (0, 0, 0, 1). It forms the three cross products of the rows (row 1 × row 2, row 2 × row 0 and row 0 × row 1), divides by the determinant row 0 · (row 1 × row 2), and stores them transposed. That is the inverse of the 3 x 3 block. The new translation is minus the old translation times the inverse block. The result has w = 0 in rows 0 to 2 and w = 1 in row 3. The function does not test the determinant. `gameLoop.c` inverts the view matrix of the active camera with it, `sdv.c` inverts camera and effect matrices, `sv_get_image_item.c` inverts the view matrix of the active camera before it builds the item matrices, and `seft.c` inverts the frame of a kind-pair line.

### Curves

The curve functions work on points of the type `Vector4`. All of them evaluate a cubic with one parameter `t` from 0 to 1.

**Hermite.** `MMathCalcHermite(out, tangent0, tangent1, point0, point1, t)` evaluates the cubic Hermite curve between `point0` and `point1` with the two tangents. The VU0 block builds t² and t³ and then the four blend weights:

```
 weight of tangent0 =  t³ - 2t² + t
 weight of tangent1 =  t³ -  t²
 weight of point0   = 2t³ - 3t² + 1
 weight of point1   = 3t² - 2t³
```

and adds the four weighted vectors. The result gets w = 1. The parameter arrives in a float register and is moved into the unit through the general register `$10`, because `$8` already holds the fifth argument, `point1`.

`MMathCalcHermitePrm(tangent0, tangent1, prev, start, end, next)` computes the Catmull-Rom tangents of the segment from `start` to `end`: `tangent0 = (end - prev) / 2` and `tangent1 = (next - start) / 2`. The factor one half is built in the unit from the integer 8 with `vitof4`, which divides by 16.

`MMathLerpKeyPoint(out, a, b, t)` is the plain linear case: a + (b - a) × t on x, y and z, w set to 1. It is used by the effect code (`seft.c`, `sefGeometry.c`, `sdvFlareTable.c`, `sefRibbon.c`) and by the track evaluation below.

**Catmull-Rom, Bezier and B-spline.** Three more functions evaluate cubic curves through a basis matrix. They have no callers in the executable. `MMathEvalCatmullRom` and `MMathEvalBezier` compute the row vector (t³, t², t, 1) times a 4 x 4 basis matrix (`MMathCatmullRomBasis` or `MMathBezierBasis`) with `MMathApplyMatrix` and use the four results as blend weights of their four points. The `XYZ` versions use a second copy of the same basis and force w to 1.

| Curve | Basis rows | Weights |
| --- | --- | --- |
| Catmull-Rom | (-0.5, 1.5, -1.5, 0.5), (1, -2.5, 2, -0.5), (-0.5, 0, 0.5, 0), (0, 1, 0, 0) | -0.5t³ + t² - 0.5t for the previous point, 1.5t³ - 2.5t² + 1 for the start, -1.5t³ + 2t² + 0.5t for the end, 0.5t³ - 0.5t² for the next point |
| Bezier | (-1, 3, -3, 1), (3, -6, 3, 0), (-3, 3, 0, 0), (1, 0, 0, 0) | (1-t)³, 3t(1-t)², 3t²(1-t), t³ |

`MMathCubicBSplinePoint(out, before, start, end, after, t)` blends four control points of a uniform cubic B-spline with the weights (1-t)³/6, 0.5t³ - t² + 2/3, -0.5t³ + 0.5t² + 0.5t + 1/6 and t³/6. The weights sum to 1. Only x, y and z are blended and w is set to 1.

### Hermite key tracks

File: `src/main/mmathHermite.c`

A key track is an array of 16-byte keys that describes a path over time. The effect library keeps tracks of this kind (the type `SefHermiteKey` in `src/main/seft.c`) and `MMathEvalHermiteKeys` is called from there. The functions of the effect library are described in [sef.md](sef.md).

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| +0x00 | float | `x` | Point |
| +0x04 | float | `y` | Point |
| +0x08 | float | `z` | Point |
| +0x0C | short | `time` | Key time in frames. The value `0x1000` ends the track |
| +0x0E | byte | unmodelled | Not read here |
| +0x0F | byte | `curveAndEase` | Low nibble: curve type. High nibble: ease mode |

`MMathEvalHermiteKeys(out, keys, time)` returns the point of the track at `time`:

1. It counts the keys up to the end marker and finds the first key whose time is later than the frame (the integer part of `time`). The segment is the one before it.
2. A track without keys gives the origin (0, 0, 0, 1) and a track with one key gives that key's point with w forced to 1.
3. A time before the first key, or at and after the last key, gives the first or the last key's point.
4. Otherwise the ease mode in the high nibble turns the position inside the segment into a parameter from 0 to 1. The function `sefEaseCurve(mode, time, duration)` in `src/main/seft.c` does this: mode 1 is an in-out quartic, mode 2 an ease-in square, mode 3 an ease-out square and every other mode is linear.
5. Curve type 1 is Hermite. `MMathHermiteKeyNeighbors` (in `seft.c`) supplies the previous, current, next and following key, `MMathCalcHermitePrm` turns them into tangents and `MMathCalcHermite` evaluates the curve. Every other type is a straight line from key to key through `MMathLerpKeyPoint`.

```mermaid
flowchart TD
    A["MMathEvalHermiteKeys(out, keys, time)"] --> B["count keys until time == 0x1000,<br/>find segment"]
    B --> C{"key count"}
    C -- 0 --> D["origin"]
    C -- 1 --> E["that key, w = 1"]
    C -- more --> F{"time outside<br/>the keys?"}
    F -- yes --> G["first or last key, w = 1"]
    F -- no --> H["sefEaseCurve:<br/>parameter t"]
    H --> I{"curve type<br/>(low nibble)"}
    I -- 1 --> J["neighbours, Catmull-Rom tangents,<br/>MMathCalcHermite"]
    I -- other --> K["MMathLerpKeyPoint"]
```

Two more functions in the file belong to this group of helpers. `vu0CopyMatrixWithTranslation(dst, src, translation, direction)` copies rows 0 to 2 of a matrix and puts the vector `translation` in row 3, and it returns `MMathCalcDist(translation, direction)` as the distance between the two points. `vu0DirectionToAngles(angles, direction)` writes pitch to `angles->x` and yaw to `angles->y` as described under [Axes, headings and pitch](#axes-headings-and-pitch), with w = 1 from `vf0` for the rest. Both are called by the effect code (`seft.c` and `sefGeometry.c`).

### Projection

Two functions project a point to the screen with an explicit camera. Both transform the point by the given matrix, divide x, y and z by w and multiply by the camera's `screenScale`, add `screenOffset` and convert to fixed point.

| Function | Result |
| --- | --- |
| `MMathRotTransPers(out, camera, m, point)` | x and y with 4 fraction bits (`vftoi4`), z as an integer, and w stored as 0. Callers: `sefLinkedObject.c` |
| `MMathRotTransPersClip(out, camera, m, point)` | x and y with 4 fraction bits and z as an integer. The clip test of the unit runs on the divided point against ±1 in w. The fourth lane of `out` and the return value are 0x8000 when any clip flag is set and 0 otherwise. Callers: `sdv.c`, `rg_dispmodel.c` |

The clip variant differs from `_CurRotTransPersClipScreen` (below) in four ways. It takes the matrix and the camera as parameters instead of using the resident registers, it clips the divided point against the unit cube and not the undivided point against its own w, and it returns a mark in place of the flag bits. It also weights the translation row by the w of the input point (`vmaddw` with the w lane of the point), while `_CurRotTransPersClipScreen` adds the translation row whatever the input w is. A point passed with w = 0 is therefore projected as a direction by the `MMath` function and as a point by the `_Cur` function.

### Quaternions in MMath

`MMathQuatBetweenVectors(out, from, to)` builds the shortest-arc quaternion between two unit vectors and `MMathQuatToMatrix(out, q)` turns a quaternion into the four rows of a rotation matrix. `MMathQuatToMatrixReordered` is a second copy of the same maths with another instruction order and has no caller. `MMathMatrixBetweenVectors(rotation, from, to)` in `src/main/mmathMatrixBetweenVectors.c` combines the two: it builds the rotation matrix of the shortest arc directly in one block of VU0 code and returns 1, or 0 when the vectors are opposite. The maths is described with the other quaternion code under [Quaternions](#quaternions). `MMathQuatToMatrix` is called by `seft.c`, `sv_get_image_item.c` and `sdv.c` and `MMathQuatBetweenVectors` by `sdv.c`.

## The vu0 current matrix

Files: `src/main/vu0_matrix.c`, `src/main/vu0_rotate.c`, `src/main/vu0_vector.c`

The `vu0` functions keep one matrix in `vf26` to `vf29` (rows 0 to 3) between calls. The effect code builds its object matrices in it, and `sv_get_image_item.c` uses it for the matrices of image items (see [sv.md](sv.md)). Every chain starts with a set function that overwrites the registers and ends with a store of `vf26` to `vf29` into a matrix in memory, as `vu0SetRotationFromDirection` does.

The identity that the set functions load is the constant `vu0IdentityMatrix`, which is defined in `src/main/seft.c`.

| Function | Effect | Callers |
| --- | --- | --- |
| `vu0SetCurrentRotationX(angle)`, `...Y`, `...Z` | The current matrix becomes the rotation about one axis (the matrices in [Axes, headings and pitch](#axes-headings-and-pitch)), with row 3 = (0, 0, 0, 1). An angle of exactly 0 loads the identity without calling the microprogram | `Z` in `seft.c`, `Y` in `sefEffectTable.c`, `vu0SetCurrentRotationYXZ` and `vu0SetRotationFromDirection`, `X` none |
| `vu0RotateCurrentX(angle)`, `...Y`, `...Z` | The current matrix is multiplied from the left by a rotation. An angle of 0 does nothing | `X` in `sefGeometry.c`, `Z` in the effect geometry and drawing files and `sv_get_image_item.c`, `Y` only through `vu0RotateCurrentYXZ` |
| `vu0RotateCurrentXYZ(angles)`, `...YXZ`, `...ZYX` | The three single-axis rotations in the order of the name, with the angles from the x, y and z fields | `YXZ` in `seft.c`, the others none |
| `vu0SetCurrentRotationYXZ(angles)` | Set to the Y rotation, then rotate by X and Z | none |
| `vu0CurMatrixMul(m)` | current = `m` × current | `sv_get_image_item.c` |
| `vu0CurMatrixMulRight(rows)` | current = current × `rows` (four rows) | `sv_get_image_item.c` and the effect drawing |
| `vu0CurMatrixMulRightAffine(rows)` | rows 0 to 2 of the current matrix multiplied by three given rows, row 3 untouched | `sv_get_image_item.c` |
| `vu0TransformPoint(point)` | Transforms the point by the current matrix, with the w of the point as the weight of row 3, and stores the result in row 3 (`vf29`), replacing the old translation. The callers use it to move the origin of the current matrix to the image of a point | `sefGeometry.c` and `sv_get_image_item.c`, 17 calls |
| `vu0TranslateCurrent(t)` | current × translation, so `t` is added to row 3 as it is | none |
| `vu0SetRotationFromDirection(m, target, source)` | See below | `seft.c` |

The three rotation functions mix two rows of the current matrix with the cosine `c` and the sine `s` of the angle. Rows that are not named keep their values, and row 3 is never touched.

| Function | New rows |
| --- | --- |
| `vu0RotateCurrentX` | row 1 = c × row 1 + s × row 2, row 2 = c × row 2 - s × row 1 |
| `vu0RotateCurrentY` | row 0 = c × row 0 - s × row 2, row 2 = c × row 2 + s × row 0 |
| `vu0RotateCurrentZ` | row 0 = c × row 0 + s × row 1, row 1 = c × row 1 - s × row 0 |

This is the product rotation × current of [Order of multiplication](#order-of-multiplication).

`vu0SetRotationFromDirection(matrix, target, source)` builds the matrix that turns the Z axis towards `target - source`. It first stores the difference in row 3 of the given matrix as scratch. If x, y and z of the difference are all zero (the code tests the first two as one 64-bit word and z as a 32-bit word) it loads the identity into the current matrix and returns 0. Otherwise it computes the horizontal length with the unit, writes the pitch to `matrix[2][0]` and the yaw to `matrix[2][1]`, sets the current matrix to the Y rotation by the yaw, rotates it by the pitch about X and returns 1. In both cases it ends by storing `vf26` to `vf29` into the given matrix, which overwrites the scratch rows, so row 3 of the result is (0, 0, 0, 1).

```mermaid
flowchart TD
    A["vu0SetRotationFromDirection<br/>(matrix, target, source)"] --> B["row 3 = target - source"]
    B --> C{"x, y, z all 0?"}
    C -- yes --> D["current matrix = identity<br/>result 0"]
    C -- no --> E["pitch = srsAtan2(-y, sqrt(x² + z²))<br/>yaw = srsAtan2(x, z)"]
    E --> F["vu0SetCurrentRotationY(yaw)"]
    F --> G["vu0RotateCurrentX(pitch)"]
    G --> H["result 1"]
    D --> I["store vf26-vf29 into matrix"]
    H --> I
```

Four more functions share the file `vu0_vector.c` with the multiplies:

| Function | Effect | Callers |
| --- | --- | --- |
| `vu0NormalizeVf20()` | Normalises xyz of `vf20` in place (xyz × 1 / √(x² + y² + z²)) and sets w to 1 | `seft.c` |
| `vu0NormalizeVector(v)` | Loads `v` into `vf20` and calls `vu0NormalizeVf20`. Nothing is stored back, so the result stays in the register | none |
| `vu0CopyVectorSetW(dst, src, w)` | Copies a vector as one quadword and then writes `w` into its w field | none |
| `sefCountFlaggedEffects(owner)` | Not math. See below | `sefEffectRuntime.c` |

`sefCountFlaggedEffects` counts the effects of one owner that carry a flag. The owner is a scheduler entry of the effect runtime, and it has a table of 32 short slot numbers at offset 0xFC. For each number the function asks `sefGetEffectSlot` for the slot and counts those that have a non-zero effect id (offset 0x60 of the 0x6C-byte slot) and bit 0x2 in the flags word at offset 0x64. `sefEffectRuntime.c` calls it once for the scheduler entry it has just picked. The flags of that entry then get bit `0x08000000` set and bit `0x02000000` cleared when the count is 0, and both bits set otherwise (see [sef.md](sef.md)).

## Normalising and dot products

Files: `src/main/vu0Normalize.c`, `src/main/vu0Geometry.c`

| Function | Effect | Callers |
| --- | --- | --- |
| `vu0NormalizeXyzwTo(dst, src)` | Divides all four lanes by √(x² + y² + z² + w²) and returns `dst` | `seft.c`, 6 calls |
| `vu0NormalizeXyzTo(dst, src)` | Divides x, y and z by their length and keeps w from the source | none |
| `vu0NormalizeNegatedXyzTo(dst, src)` | Negates x, y and z, then divides all four lanes by the four-lane length | none |
| `vu0Dot(a, b)` | The dot product over all four lanes as a float | none |

All three normalisations use `vrsqrt` and a multiply, not a divide by a square root. None tests for a zero length. The four-lane versions suit quaternions, the three-lane version suits directions.

## Quaternions

Files: `src/main/vu0Geometry.c`, `src/main/vu0Rotation.c`, `src/main/quaternionAxis.c`, `src/main/quaternionMatrix.c`, `src/main/mmathMatrixBetweenVectors.c`

A quaternion is a `Vector4` with the vector part in x, y and z and the scalar part in w. A rotation by the angle `a` about the unit axis `n` is the quaternion (n × sin(a / 2), cos(a / 2)). Most functions take `AlignedVector4 *` because the unit loads whole quadwords. The sine and cosine come from the two micro entries, each called with the half angle.

The flowchart shows how the functions convert between the three forms that the game uses: axis and angle, quaternion and matrix.

```mermaid
flowchart LR
    AA["axis and angle"]
    Q["quaternion<br/>(x, y, z, w)"]
    M["rotation matrix<br/>4 rows"]
    FT["two unit vectors<br/>from, to"]
    AA -->|"vu0AxisAngleToQuaternion<br/>quaternionFromAngleX/Y/Z"| Q
    Q -->|"quaternionToAxisAngle"| AA
    Q -->|"vu0QuatToMatrix<br/>MMathQuatToMatrix<br/>quatRotationRowX/Y/Z"| M
    M -->|"rotationMatrixToQuaternion<br/>rotationMatrixNormalizedToQuaternion<br/>XrgMatrixToQuaternion"| Q
    FT -->|"quaternionFromToRotation<br/>MMathQuatBetweenVectors<br/>XrgQuaternionFromVectors"| Q
    FT -->|"MMathMatrixBetweenVectors"| M
    Q -->|"vu0QuaternionMultiply<br/>quaternionMulAxisAngle<br/>vu0QuaternionRotateAbout X/Y/Z"| Q
    Q -->|"vu0QuaternionSlerp"| Q
```

### Products and axis rotations

| Function | Result | Callers |
| --- | --- | --- |
| `vu0QuaternionMultiply(out, a, b)` | The quaternion product `a × b`. The w part is a.w × b.w - a.xyz · b.xyz and the xyz part is a.xyz × b.xyz + a.w × b.xyz + b.w × a.xyz | `seft.c` |
| `vu0AxisAngleToQuaternion(out, axis, angle)` | w = cos(angle / 2), xyz = axis × sin(angle / 2). The w of `axis` is ignored | none |
| `quaternionFromAngleX(out, angle)`, `Y`, `Z` | The same for the three unit axes: w = cos(angle / 2) and one of x, y, z = sin(angle / 2) | `Y` in `seft.c` and `sefGeometry.c`, `Z` in `seft.c`, `X` none |
| `quaternionMulAxisAngle(out, left, axis, angle)` | `left` × the quaternion of the rotation about `axis` | none |
| `vu0QuaternionRotateAboutX(out, in, angle)`, `Y`, `Z` | `in` × the quaternion of a rotation about the named axis by `angle` | `X` in `seft.c` and `sefGeometry.c`, `Y` and `Z` only in `seft.c` |
| `quaternionToAxisAngle(axis, angle, q)` | angle = 2 × `acosf(q.w)` and axis = q.xyz divided by its length with w = 1. A zero length gives the axis (0, 1, 0) and the angle 0. Plain C with `acosf` | none |

The three `vu0QuaternionRotateAbout` functions share one block of VU0 code. They load the whole four-lane input, so they treat it as a quaternion. They compute the product of that quaternion with the single-axis quaternion, which turns an orientation quaternion by the given angle about the named axis. The arithmetic is the one of `vu0QuaternionMultiply` with the second quaternion built from `angle`.

### Shortest arc between two directions

Four functions turn two unit vectors into the rotation that carries the first onto the second. They use the same formula. With s = √(2 × (1 + from · to)), which equals the length of from + to, the quaternion is (from × to / s, s / 2). When s is smaller than 0.01 the vectors are opposite and there is no unique rotation.

| Function | File | Result | Opposite vectors |
| --- | --- | --- | --- |
| `quaternionFromToRotation(q, from, to)` | `quaternionAxis.c` | Quaternion | q = (0, 1, 0, 0), returns 0 |
| `MMathQuatBetweenVectors(q, from, to)` | `m_math.c` | Quaternion, one more VU0 block of the same maths | q = (0, 1, 0, 0), returns 0 |
| `XrgQuaternionFromVectors(q, from, to)` | `xgl_cur_matrix.c` | Quaternion in plain C with `xglVectorOuter` and `xglVectorInner`. It uses `length = √((dot + 1) × 2)` and `1 / length` | q = (0, 1, 0, 0), returns 0 |
| `MMathMatrixBetweenVectors(m, from, to)` | `mmathMatrixBetweenVectors.c` | The 4 x 4 rotation matrix of that quaternion, built in the same block | The matrix of the quaternion (0, 1, 0, 0), a half turn about Y, returns 0 |

The first two are used by the effect code (`quaternionFromToRotation` in `seft.c`, `MMathQuatBetweenVectors` in `sdv.c`), `XrgQuaternionFromVectors` by the animation code (`TiDrawJoint.c` and `ti_dynamics_node.c`), and `MMathMatrixBetweenVectors` by `seft.c`.

### Quaternion to matrix and back

`vu0QuatToMatrix(matrix, q)` and `MMathQuatToMatrix(out, q)` store the four rows of the rotation matrix of a unit quaternion (x, y, z, w) in the row layout of this page:

```
 row 0 = ( 1 - 2(y² + z²),   2(xy + zw),       2(xz - yw),       0 )
 row 1 = ( 2(xy - zw),       1 - 2(x² + z²),   2(yz + xw),       0 )
 row 2 = ( 2(xz + yw),       2(yz - xw),       1 - 2(x² + y²),   0 )
 row 3 = ( 0,                0,                0,                1 )
```

The three functions `quatRotationRowX`, `Y` and `Z` in `quaternionAxis.c` compute one row each of this matrix. `X` returns row 0, `Y` row 1 and `Z` row 2, each with w = 1, because the w lane is copied from `vf0`. None of the three has a caller.

The two copies `vu0QuatToMatrix` (`quaternionMatrix.c`) and `MMathQuatToMatrix` (`m_math.c`) do the same work, and `MMathQuatToMatrixReordered` is a third copy without a caller. The effect code uses `vu0QuatToMatrix` (`seft.c` and `sefRibbon.c`), and `MMathQuatToMatrix` is used by `seft.c`, `sv_get_image_item.c` and `sdv.c`.

The reverse direction has three versions:

| Function | Method |
| --- | --- |
| `rotationMatrixToQuaternion(q, m)` | Reads the matrix through its `elements`. If the trace m00 + m11 + m22 is above 0, w = √(trace + 1) / 2 and x, y, z are the differences m12 - m21, m20 - m02 and m01 - m10 divided by 4w. Otherwise the largest diagonal element picks the component that comes from the square root, and the other components are sums and differences of the matching off-diagonal pairs |
| `rotationMatrixNormalizedToQuaternion(q, m)` | First normalises the xyz of rows 0, 1 and 2 on the unit, into a local matrix, then calls the function above. Used where the matrix may carry a scale |
| `XrgMatrixToQuaternion(q, m)` (in `xgl_cur_matrix.c`) | The same idea in another arrangement. It adds m33 to the trace and tests that sum against 1, takes `√trace / 2` for w, and divides by 2 × √trace. The fallback picks the largest diagonal element with the helper index `(i + 1) % 3`. The only caller is the animation blend code `TiMtnBlend.c` |

`rotationMatrixToQuaternion` is the most used of the three, with 10 calls in `seft.c`, `sefGeometry.c` and `sefEffectTable.c`.

### Spherical interpolation

Two functions blend between two directions at a fixed fraction `t`. Both use the sine routine for the weights, `acosf` for the angle and the unit's reciprocal.

For the angle θ between the two inputs, the weights are sin((1 - t) × θ) / sin θ for the start and sin(t × θ) / sin θ for the end. The result is start × weight0 + end × weight1, and then its x, y and z are scaled to unit length.

| Function | Dot product | Output w | Callers |
| --- | --- | --- | --- |
| `vu0QuaternionSlerp(out, start, end, t)` | Over all four lanes. A negative dot product negates the end vector first, so the interpolation takes the short way round | The blended w, not scaled | none |
| `vu0VectorSlerp(out, start, end, t)` | Over x, y and z only, no negation | 1 | `sdv.c` |

The angle in `vu0QuaternionSlerp` comes from `acosf` of the dot product as it was before the negation. Both return 0 without writing the output when the dot product is 1 or more (the two inputs are already the same direction), and 1 otherwise.

## The xglCur current matrix

File: `src/main/xgl_cur_matrix.c`

The `xglCur` functions keep the current matrix in `vf27` to `vf30`. The animation library builds the matrix of each joint in it, and the actor and collision code transforms points with it. Most functions take their parameters in memory. The ones that build a rotation, translation or scale write the changed cells into a static 4 x 4 matrix that is otherwise the identity and then load or multiply with it. The file defines 14 such matrices, all initialised to the identity, and the identity `tiVu0IdentityMatrix` itself, 15 matrices in all.

| Group | Functions | Effect |
| --- | --- | --- |
| Load and store | `xglCurMatrixSet(m)`, `xglCurMatrixGet(m)`, `tiVu0LoadIdentityMatrix()` | Load the four rows from memory, store the four registers to memory, or load the identity from `tiVu0IdentityMatrix` |
| Multiply | `xglCurMatrixMul(m)` | current = `m` × current |
| Apply | `xglCurApplyVector(out, v)`, `xglCurApplyVectorXYZ(out, v)` | out = `v` times the current matrix. The first form computes all four lanes and uses `v.w` as the weight of row 3, so a point has w = 1 and a direction has w = 0. The second form computes only x, y and z and copies w from `v`. The second has no caller |
| Set to a transform | `xglCurSetRotateX(angle)`, `Y`, `Z`, `xglCurSetTranslate(v)`, `xglCurSetScale(s)`, `xglCurSetScaleXYZ(v)`, `xglCurMatrixSetLowerLeft(f)` | The current matrix becomes that transform. The rotations use `cosf` and `sinf` of the C runtime. `xglCurSetRotateY` has 7 calls in five files, `xglCurSetRotateZ` 3 calls in two files and `xglCurSetTranslate` 6 calls in five files. `xglCurSetRotateX`, `xglCurSetScale`, `xglCurSetScaleXYZ` and `xglCurMatrixSetLowerLeft` have no caller |
| Multiply by a transform | `xglCurMulRotateX(angle)`, `Y`, `Z`, `xglCurMulTranslate(v)`, `xglCurMulScale(s)`, `xglCurMulScaleXYZ(v)`, `xglCurMulInvScaleXYZ(v)` | current = transform × current |
| Empty | `xglCurDummy()` | No statements and no caller |

The multiply functions are the workhorses. `xglCurMulRotateX`, `Y` and `Z` have 25, 24 and 22 calls in 11, 11 and 10 files, `xglCurMulTranslate` 22 calls in six files and `xglCurMulScaleXYZ` 22 calls in seven files. `xglCurMulScale`, the uniform version, has none. `xglCurMatrixGet` has 39 calls in 11 files and `xglCurApplyVector` 21 calls in 11 files.

`xglCurMulInvScaleXYZ(v)` writes 1 / v[i] on the diagonal of its matrix for each component that is not zero. A zero component is skipped and the diagonal keeps whatever the matrix held before, which is 1 at the first call and the value of the previous call afterwards. Its user is the motion solver `TiMotionSolver.c`, which divides out the scale of the parent joint with it (see [animation.md](animation.md)).

`xglCurMatrixSetLowerLeft(f)` and `tiVu0CurMatrixMulShear(f)` in `src/main/TiVu0.c` both fill the three cells below the diagonal. The first writes `f[0]`, `f[1]` and `f[2]` into [1][0], [2][0] and [2][1] of its matrix and sets it as the current matrix. The second writes the same cells of `gTiVu0ShearMatrix` (float indexes 4, 8 and 9) and multiplies the current matrix by it. Such a matrix leaves the diagonal alone and shears one axis along another. `TiPartsAnim.c` calls the second function between the translation to a pivot and the scale of a joint whenever the sum of the three values `jointValues[21]` to `jointValues[23]` is not zero, which makes these values a shear of the joint (a reading of the call site, there is no name for them).

The animation code builds a joint matrix with one chain of multiply calls. The first call is the outermost transform, as [Order of multiplication](#order-of-multiplication) explains. The chain for one joint in `TiPartsAnim.c` starts from the identity and calls the functions in this order. Most steps are skipped when their values are zero or one. The meaning of the joint values belongs to [animation.md](animation.md).

```mermaid
sequenceDiagram
    participant J as TiPartsAnim
    participant C as xglCur functions
    J->>C: tiVu0LoadIdentityMatrix
    J->>C: xglCurMulTranslate: values 0 to 2 (only when non-zero)
    J->>C: xglCurMulTranslate: values 9 to 11
    J->>C: xglCurMulTranslate: values 6 to 8 (only when non-zero)
    J->>C: xglCurMulRotateZ, Y, X: values 5, 4, 3 (each only when non-zero)
    J->>C: xglCurMulTranslate: values 18 to 20
    J->>C: xglCurMulTranslate: values 15 to 17 (when any is non-zero)
    J->>C: tiVu0CurMatrixMulShear: values 21 to 23 (when their sum is non-zero)
    J->>C: xglCurMulScaleXYZ: values 12 to 14 (when any is not 1)
    J->>C: xglCurMulTranslate: the negated values 15 to 17 (when any is non-zero)
    J->>C: xglCurMatrixGet: store the joint matrix
```

The file also holds six small vector helpers written for VU0, and the matrix data:

| Function | Effect | Callers |
| --- | --- | --- |
| `xglVectorCopy(out, in)` | One vector through `vf2` | `xgl_light.c` |
| `xglVectorAddXYZ(out, a, b)` | xyz sum, w from `a` | `xenoActor.c` |
| `xglVectorSubXYZ(out, a, b)` | xyz difference, w from `a` | none |
| `xglVectorMul(out, a, b)` | Lane-wise product of all four lanes | none |
| `xglVectorNormalXyz(out, v)` | xyz divided by its length, w kept from `v` | none |
| `xglMatrixCopy(out, in)` | Four rows through `vf2` to `vf5` | none |

`xglVectorNormalXyz` does the same work as `xglVectorNormal` in `src/main/xgl_2.c`, which [xgl.md](xgl.md) describes.

## Projection and clipping

File: `src/main/cur_matrix_asm.c` (described in full in [pxy.md](pxy.md))

The functions of `cur_matrix_asm.c` with the prefix `_Cur` work on the same `vf27` to `vf30` matrix as the `xglCur` functions, and also use the projection registers `vf25` and `vf26`.

| Function | Effect |
| --- | --- |
| `_CurMatrixSet(m)` | The same as `xglCurMatrixSet` (through `Vu0SetCurrentMatrix`) |
| `_CurMatrixMul(m)` | current = `m` × current. The products for rows 0 to 2 are moved into `vf27` to `vf29` and row 3 is accumulated in `vf30` directly |
| `_CurTransformPoint(out, in)` | `in` times the current matrix with the translation row added (w of the input is not read), four lanes |
| `_CurTransformDirection(out, in)` | `in` times the 3 x 3 part, no translation |
| `_CurMatrixScale(s)` | Rows 0, 1 and 2 of the current matrix multiplied by `s.x`, `s.y` and `s.z` (x, y and z lanes only) |
| `_CurSetViewScaleTrans(scale, trans)` | Loads `vf25` (scale) and `vf26` (translation), the view part of the projection |
| `_CurRotTransPersClipScreen(out, point)` | Projects one point and returns the clip flags |
| `_CurBoxVisible(min, max)` | Tests a box against the view |
| `pxySetBlackFogFlag(flag)` | Stores a draw flag in `gPxyBlackFogFlag` for the packet state code |

**Projecting one point.** `_CurRotTransPersClipScreen` clears the clip flags, transforms the point by the current matrix (the w lane of the input is ignored, the translation row is added), compares x, y and z with the transformed w for the clip flags, divides by w, multiplies by the view scale of `vf25` and adds the view translation of `vf26`. It converts x and y to 12.4 fixed point and z to an integer, stores the three integers and the float 1 / w in a `ScreenVector4` and returns the low six clip flag bits. The macro `Vu0CurrentRotTransPersClip` is the same block with the difference that its stored w is 0.

```mermaid
flowchart LR
    A["point"] --> B["current matrix<br/>vf27-vf30"]
    B --> C["clip flags<br/>against w"]
    B --> D["divide by w<br/>Q = 1/w"]
    D --> E["x scale vf25<br/>+ translation vf26"]
    E --> F["x, y: 12.4 fixed<br/>z: integer"]
    D --> G["w lane = Q"]
    F --> H["ScreenVector4"]
    G --> H
    C --> I["return flags & 0x3f"]
```

**Box test.** `_CurBoxVisible(min, max)` builds the eight corners from the two points, transforms and divides each by its w, and keeps the smallest and the largest x, y and z of the eight results. The box counts as not visible when the smallest x or y is above 0.125, the largest x or y is below -0.125, or the largest z is below 0. The limits are the constants that the block loads into floating-point registers (0x3E000000 and 0xBE000000). The function returns 1 when none of the five tests rejects the box. It is a coarse test in the divided coordinates and does not look at the near and far planes.

The file has three more functions that build GS packets (`nmlPacketSendCircleTexture`, `nmlPacketSendFlipFrameState` and `nmlPacketSendScreenSampleState`). They are drawing code and belong to [pxy.md](pxy.md) and [rendering.md](../architecture/rendering.md).

## Flat vector helpers

Files: `src/main/vec2.c`, `src/main/xzVector.c`

Two small files hold flat vector helpers that do not use the VU0. They work on the x and y lanes or on the x and z lanes of a `Vector4` and use plain float code with `sqrtf`.

### Vectors in the XY plane

`vec2.c` holds the helpers of the two-dimensional geometry code. Only one of its seven functions measures a distance. The functions leave z and w of the output untouched.

| Function | Result | Callers |
| --- | --- | --- |
| `vec2Scale(out, v, s)` | out.xy = v.xy × s | `npcBalloon.c` |
| `vec2Add(out, a, b)` | out.xy = a.xy + b.xy | none |
| `vec2Sub(out, a, b)` | out.xy = a.xy - b.xy | `balloonTail.c` |
| `vec2ScaleAdd(out, v, add, s)` | out.xy = v.xy × s + add.xy | `balloonTail.c` |
| `vec2Length(&len, v)` | The length of v.xy, written through the pointer | `vec2Normalize` |
| `vec2Normalize(out, v)` | v.xy divided by its length. A zero vector is not tested | `balloonTail.c` |
| `CheckDist2DXY(a, b)` | The distance between two points in the XY plane | `balloonTail.c` |

The two-dimensional vectors are the edge segments of the geometry code in `balloonTail.c`, which pushes a hit point along an edge by a few units and measures the distance of an edge hit from the start of a segment. `npcBalloon.c` scales a two-component offset by the alpha of an effect slot.

### Vectors on the ground plane

`xzVector.c` treats the x and z lanes as the ground plane (y is up, see [Axes, headings and pitch](#axes-headings-and-pitch)). The struct `XzPoint` of the file is three floats with the unused second float named `unk_04` in the source. That field is the y lane of the vector and the functions never read it.

| Function | Result | Callers |
| --- | --- | --- |
| `xzClampVectorLength(p, max)` | When the length of (x, z) is greater than `max` the vector is scaled to length `max` with the same direction. A shorter vector is left unchanged | none |
| `xzDotWithinLimit(a, b, limit)` | 1 when `limit ≤ a.x × b.x + a.z × b.z + 1`, otherwise 0 | `locatorTrigger.c`, `fieldAiSlots.c`, `enepcNatives.c` |
| `xzDebugPrintMatrix4(name, rows)` | Prints the name and the four rows of a matrix with `printf` | none |
| `xzDebugPrintLabeledVector(name, v)` | Prints a name and the four lanes of a vector | none |

`xzDotWithinLimit` is the field-of-view test of the motion probe. The record in `locatorTrigger.c` stores `half_angle_weight = cos(angle / 2) + 1` and the test compares it with the dot product of two unit directions plus one. A direction lies inside the cone when its dot product with the facing direction is at least cos(angle / 2). The function is called with the facing or heading of an actor and the direction to a target in five places of `locatorTrigger.c`. Two more callers build the limit on the spot. `fieldAiSlots.c` passes `xglCos(facingAngle) + 1` from the proximity request of an actor, and `enepcNatives.c` passes `xglCos(1.0471976) + 1`, a cone of 60 degrees to each side of the facing, and turns the actor towards its target point when the point lies outside it.

The two print functions use the format strings `" %f %f %f %f \n"` for a matrix row and `" %s %f %f %f %f \n"` for a labelled vector. They are debug output with no caller.

## Progress curves

File: `src/main/progressCurve.c`

A progress curve maps the elapsed fraction of a motion to the fraction of the distance already covered. The three functions of the file work with progress values in fixed point Q15, where 0 to 32767 stands for 0 to almost 1. The camera blocks in `src/main/cameraBlend.c` are the main user (see [cameras.md](../game/cameras.md)), and curve A has two more direct callers, listed below. `cameraCurveProgress(kind, elapsed, duration)` converts the elapsed time to Q15 as `elapsed × 32768 / duration`, then picks the curve by its kind:

| Kind | Curve |
| --- | --- |
| 0, 1 and every kind not listed | Linear, through `fixedQ15ToFloat`. Kind 0 is what the script native `Cfcam` and two of the six entries of the effect sequences ask for |
| 2 | `cameraCurveQuickSlowQuick` (see [cameras.md](../game/cameras.md)) |
| 3 and 8 | `cameraCurveSmoothStep` |
| 4 | `progressCurveQ15A` |
| 5 | `progressCurveQ15B` |
| 6 | Finished at once, the progress is 1 |
| 7 | Sends a scratchpad command while the elapsed time is 1 frame or less and returns 0 then, afterwards the progress is 1 |

A duration of 0 gives the progress 1 for every kind.

`fixedQ15ToFloat(v)` multiplies by 1/32768 (the constant 0.000030517578). `progressCurveQ15A(n)` and `progressCurveQ15B(n)` return 0 for n ≤ 0 and 1 for n > 32767. Inside the range they build three points P0, P1 and P2 from n and interpolate in three levels with integer arithmetic. The first level gives L0 between P0 and P1 and L1 between P1 and P2, the second level gives the result between L0 and L1. Every interpolation is `a + ((b - a) × n >> 15)`. With t = n / 32768 the points are:

| Curve | P0 | P1 | P2 |
| --- | --- | --- | --- |
| A | n × 0x8280 >> 15, which is 1.0195 × t | 0x8280 + (n × -1312 >> 15), which is 1.0195 - 0.04 × t | 0x7D60 + (n × 672 >> 15), which is 0.9795 + 0.0205 × t |
| B | n × 1312 >> 15, which is 0.04 × t | 1312, the constant 0.04 | 1312 + (n × 31456 >> 15), which is 0.04 + 0.96 × t |

The values of the two curves at some sample points, computed with the integer formulas, show their shape:

| t | 0.1 | 0.25 | 0.5 | 0.75 | 0.9 | 1 |
| --- | --- | --- | --- | --- | --- | --- |
| Curve A | 0.275 | 0.583 | 0.875 | 0.978 | 0.994 | 1.000 |
| Curve B | 0.012 | 0.038 | 0.155 | 0.444 | 0.740 | 1.000 |

Curve A starts fast and settles slowly, an ease-out. Curve B starts slowly and finishes fast, an ease-in. The names say only "A" and "B". Curve B is used only by kind 5 of the camera curves. Curve A is kind 4, and two more places call it directly with a Q15 fraction of their own. `cameraAnimUpdate` in `src/main/cameraWave.c` uses it as the weight with which it moves the camera angles from the start to the end angles, and `src/main/battleCameraFraming.c` uses it for the weight of each ring slot, computed from `ringSlotIndex / ringSlotCount`. `cameraCurveProgress` itself has two users, `cameraBlendUpdate` in `cameraBlend.c` and the four timers of `src/main/cameraTrack.c`.

```mermaid
flowchart LR
    N["n: Q15 progress"] --> C{"n ≤ 0 or n > 32767?"}
    C -- "n ≤ 0" --> Z["return 0"]
    C -- "n > 32767" --> O["return 1"]
    C -- no --> P["control points P0, P1, P2<br/>from n"]
    P --> L1["L0 = lerp(P0, P1, n)<br/>L1 = lerp(P1, P2, n)"]
    L1 --> L2["v = lerp(L0, L1, n)"]
    L2 --> F["return v / 32768"]
```

## Cyclic values and the debug channel steps

Files: `src/main/cyclicValue.c`, `src/main/cycleStep.c`

### Cyclic values

`cyclicValue.c` adds a step to a value that is held in a closed range and that stops at the end before it wraps to the other end. The rule is the same in the three functions.

1. The new value is the old value plus the step (or minus it for `cyclicValueStepDown`).
2. When the new value is above the maximum, the result is the maximum. If the old value already was the maximum, the result is the minimum.
3. When the new value is below the minimum, the result is the minimum. If the old value already was the minimum, the result is the maximum.
4. Otherwise the result is the new value.

So a held button walks the value up to the limit, pauses there for one step and then jumps to the other end. `cyclicValueStepUp(value, step, min, max)` and `cyclicValueStepDown(value, step, min, max)` work on an `int`. `cyclicValueStepUpFloat(value, step, min, max)` is the same for a float and has no caller. All the callers are in `effectTestPages.c` and `cycleStep.c` and are described below.

```mermaid
flowchart TD
    A["new = old + step"] --> B{"new > max?"}
    B -- yes --> C{"old == max?"}
    C -- yes --> D["result = min"]
    C -- no --> E["result = max"]
    B -- no --> F{"new < min?"}
    F -- yes --> G{"old == min?"}
    G -- yes --> H["result = max"]
    G -- no --> I["result = min"]
    F -- no --> J["result = new"]
```

### Steppers of the debug channel table

The movie cue debug screen of `effectTestPages.c` is a table of labelled values that a developer edits with the pad. The table machinery is in `src/main/channelTableDebug.c`. Each `ChannelRecord` of a table is 0xA0 bytes. The rows of the table in `effectTestPages.c` list two function pointers one after the other, for example `cycleStepARange255, cycleStepBRange255`, where the first decrements and the second increments the value. The 22 range functions of `cycleStep.c` are those handlers (see [debug-tools.md](../game/debug-tools.md) and [test-menu.md](../game/test-menu.md)). Each pair has an `A` function (decrement, `cyclicValueStepDown`) and a `B` function (increment, `cyclicValueStepUp`). Each works on the cell at `channelTableSelectedRecordGet() + 4`, the word at offset 4 of the record that follows the last record of the selected table. That word is the edited value of the screen.

The step is 1. When bit 0x80 of the first entry of `gPad0HeldButtons` is set, the step is larger (a coarse step), 0xA for most ranges, 0x10 for the range ±4095 and 0x20 for the range of 16 bits. `gPad0HeldButtons` lies at 0x004B3498, which is offset 0x28 of `PadData` at 0x004B3470, the halfword `held` of the record of pad 0 (`PadRecord` in `include/main/xgl_pad.h`). Bit 0x80 of that halfword is `PAD_SQUARE`, so the coarse step is used while the Square button is held. The name of the variable does not describe this. `effectTestPages.c` writes the same choice for its own handlers with `PAD_SQUARE` by name.

| Pair | Range | Coarse step |
| --- | --- | --- |
| `cycleStepARange100`, `cycleStepBRange100` | 0 to 0x64 (100) | 0xA |
| `cycleStepARange128`, `cycleStepBRange128` | 0 to 0x80 (128) | 0xA |
| `cycleStepARange255`, `cycleStepBRange255` | 0 to 0xFF (255) | 0xA |
| `cycleStepARange360`, `cycleStepBRange360` | 0 to 0x168 (360) | 0xA |
| `cycleStepARange448`, `cycleStepBRange448` | 0 to 0x1C0 (448) | 0xA |
| `cycleStepARange512`, `cycleStepBRange512` | 0 to 0x200 (512) | 0xA |
| `cycleStepASymRange512`, `cycleStepBSymRange512` | -0x200 to 0x200 | 0xA |
| `cycleStepASymRange256`, `cycleStepBSymRange256` | -0x100 to 0x100 | 0xA |
| `cycleStepASymRange128`, `cycleStepBSymRange128` | -0x80 to 0x7F | 0xA |
| `cycleStepASymRange4095`, `cycleStepBSymRange4095` | -0xFFF to 0xFFF | 0x10 |
| `cycleStepARange65535`, `cycleStepBRange65535` | 0 to 0xFFFF | 0x20 |

Two more functions in the file do nothing. `cycleStepNoop` has no caller. `cycleStepIdle` is called every frame by `gameLoop.c` while bit 1 of the sub flags is set, which is the state toggled by the debug pad combination described in that file. Examples of rows are `gEffectTestLabelAlpha` with the range 0 to 255 and `gEffectTestLabelXDirection` with the range ±256.

## Sine waves for the UI

File: `src/main/sineWaves.c`

The menus and panels pulse some of their colours with a sine wave. The file keeps a phase counter and three derived values, all of one byte.

| Variable | Meaning |
| --- | --- |
| `gSineWavePhase` | Counter that grows by 1 per call of `sineWavesAdvance` |
| `gSineWaveFastValue` | 16 + 16 × sin(π × (phase mod 32) / 16), period 32 steps, range 0 to 32 |
| `gSineWaveMidValue` | 32 + 32 × sin(π × (phase mod 64) / 32), period 64 steps, range 0 to 64 |
| `gSineWaveSlowValue` | 64 + 64 × sin(π × (phase mod 128) / 64), period 128 steps, range 0 to 128 |

Each value is the truncated integer of the sine times its amplitude plus the same amplitude, so the wave stays in the range 0 to twice the amplitude. The sine is `xglSin` of the graphics library (see [xgl.md](xgl.md)).

| Function | Effect | Used by |
| --- | --- | --- |
| `sineWavesReset()` | Clears the phase and the three values | `dbEntryList.c`, `modelViewer.c`, `dataMode.c`, `hudSequence.c`, `hudScene.c`, `segmentFile.c`, `databaseScreen.c`, `categoryList.c` |
| `sineWavesAdvance()` | One step of the phase and a new set of values | `dataMode.c`, `hudSequence.c`, `hudScene.c`, `segmentFile.c`, `databaseScreen.c`, each once per frame of its screen |
| `sineWaveFastGet()` | The fast value | `boostGauge.c`, `selectPanel.c`, `sceneStateLayout.c`, `hudPanels.c` |
| `sineWaveMidGet()` | The mid value | `boostGauge.c`, `dbEntryList.c`, `modelViewer.c`, `dbEntryViewer.c`, `dataMode.c`, `segmentFile.c`, `categoryList.c`, `hudPanels.c` |
| `sineWaveSlowGet()` | The slow value | `dbEntryList.c`, and the two drawing functions below |
| `sineWavesSetPhase(p)` | Sets the phase only. The values change at the next advance. `dbEntryList.c` sets it to 96 right after the reset | `dbEntryList.c` |

The names of the three value functions give the amplitude (16, 32 and 64) and not the period. Most callers use the mid value as an alpha pulse. They take `(value >> 1) + 0x2A` or `(value >> 1) + 42` as the alpha byte of a frame colour, so the alpha pulses between 42 and 74. `categoryList.c` also uses `(value >> 1) + 10`, and `segmentFile.c` puts the value itself, `128 - value` or `value + 64` into the alpha byte of its text and frame colours.

Two functions at the end of the file draw with the slow value:

| Function | Effect |
| --- | --- |
| `planeSineFadeDraw(x, y)` | Called by `categoryList.c` with a third argument that the definition does not take. Draws a plane glyph (id 0x8B) at (x - 10, y) in mode 2 with the tint 128 and the level `(slow value >> 1) + 0x20`, so the glyph pulses between 32 and 96. The font colour index is saved and restored |
| `scaleRecordDrawLabel(x, y, alpha, record)` | Draws a label for one record of the timing panel. See below |

`scaleRecordDrawLabel` looks up a flag byte of the record in `gDatabaseEntryFlags[record->tableIndex]`. Bit 0 enables the label. Bit 3 (value 8), bit 2 (value 4) or bit 1 (value 2) picks the mode 3, 2 or 1 in this priority and the matching field of the record (`bit8Value`, `bit4Value` or `bit2Value`) as the value shown. When the value is 0x200 and the record state is not 9, the mode becomes 4. The label is emphasised when the value equals the master flag value (`storyProgressOrClearGet()`) or is 0x200, and always when the state is 9.

| Mode | Alpha | Colour word | Channel handle |
| --- | --- | --- | --- |
| 1 | (slow >> 1) + 0x20 | 0x5A1E6A69 | 0x23 |
| 2 and 3 | 0x30 - (slow >> 2) | 0x5AFFFF00 | 0x24 |
| 4, emphasised | (slow >> 1) + 0x20 | 0x5A003680 | 0x34 |
| 4, not emphasised | (slow >> 2) + 0x10 | 0x5A003680 | 0x34 |

The label is drawn with `xglFontDrawStringScaled` at the screen position ((x << 4) + 0x6EB8, (y << 4) + 0x7238), masked with 0xFFF8, using the string behind the channel handle and the size 0xE. The font colour index and alpha scale are saved first and restored at the end. The third parameter (alpha) is not used by the function. `dbEntryList.c` calls it for the labels of the records it shows.

## Script math natives

The script language has four numeric natives in `src/main/find_native_method.c`. Angles and results are integers, scaled by 100 for the argument and by 10000 for the result.

| Script name | Function | Result |
| --- | --- | --- |
| `sin` | `sbNativeSine` | The sine of an angle given in hundredths of a degree, times 10000. The angle is converted to radians and sent to the VU0 sine microprogram at entry 0x20 |
| `cos` | `sbNativeCosine` | The same with the cosine entry 0xE8 |
| `atan` | `sbNativeAtan2` | `srsAtan2` of the two arguments (each divided by 100), times 10000, as an integer |
| `random` | `sbNativeRandomRange` | A random integer from the first argument to the second argument, both included |

Each native checks the number of arguments (two for `atan` and `random`, one for the others) and requests a jump to the error slot 2 when the count is wrong. `random` computes `low + MMathMakeRandomInt() % (high - low + 1)`. A range of 0 or negative size gives a division by 0 or a negative modulus. The functions of this section are the script-visible part of the maths library. [sb-vm.md](../scripting/sb-vm.md) describes the script system.

## TiVu0 and the capsule end point

File: `src/main/TiVu0.c`

The file belongs to the `Ti` animation library and holds four small items.

| Item | Meaning |
| --- | --- |
| `tiVu0CurMatrixMulShear(v)` | Writes v[0], v[1] and v[2] into the cells 4, 8 and 9 of `gTiVu0ShearMatrix` (rows 1 and 2 below the diagonal, see [The xglCur current matrix](#the-xglcur-current-matrix)) and multiplies the current matrix by it |
| `gTiVu0ShearMatrix` | A 4 x 4 matrix, initially the identity |
| `tiVu0AssertLine802()`, `tiVu0AssertLine821()` | Each calls `assertFailed("0", "TiVu0.euc.c", line)` with the line 802 or 821. They are never called. The file name in the string is the original file name of the library source |
| `gCapsuleEndCenter` | The point (0, 0, 0, 1). `tiDynamicsCollPushOutCapsule` in `src/main/TiDynamicsColl.c` writes +capsule height and then -capsule height into its y lane and passes it each time to `tiDynamicsCollPushPointOutOfSphere` as the centre of one of the two end spheres of the capsule |

The multiplication by `gTiVu0ShearMatrix` is a shear because the cells 4, 8 and 9 are the elements [1][0], [2][0] and [2][1]. Its caller `TiPartsAnim.c` is shown in the sequence diagram under [The xglCur current matrix](#the-xglcur-current-matrix). The cells lie on the left of the diagonal and the translation is row 3.

## The MatuzawaTest module

File: `src/main/mmathMatrixBetweenVectors.c`

Apart from `MMathMatrixBetweenVectors` (see [Quaternions](#quaternions)), `mmathMatrixBetweenVectors.c` holds two functions of a debug module named `MatuzawaTest`. In the shipped build, `matuzawaTestReportNoDebug` prints the line `MatuzawaTest: NODEBUG`, which says that the module has no debug code, and `matuzawaTestEntry` jumps to `func_A949B0`, a function outside this file. Neither function has a caller in the C source.

## Inventory

| Source file | Functions |
| --- | --- |
| `src/main/m_math.c` | 76, of which 33 have no caller outside the file, see [MMath](#mmath) |
| `src/main/mmathHermite.c` | 3 |
| `src/main/mmathMatrixBetweenVectors.c` | 3, two of them module stubs without a caller |
| `src/main/vu0_matrix.c` | 4 |
| `src/main/vu0_rotate.c` | 10 |
| `src/main/vu0_vector.c` | 6 |
| `src/main/vu0Normalize.c` | 3 |
| `src/main/vu0Geometry.c` | 4 |
| `src/main/vu0Rotation.c` | 5 |
| `src/main/quaternionAxis.c` | 8 |
| `src/main/quaternionMatrix.c` | 3 |
| `src/main/xgl_cur_matrix.c` | 29 |
| `src/main/vec2.c` | 7 |
| `src/main/xzVector.c` | 4 |
| `src/main/progressCurve.c` | 3 |
| `src/main/cyclicValue.c` | 3 |
| `src/main/cycleStep.c` | 24 |
| `src/main/sineWaves.c` | 8 |
| `src/main/TiVu0.c` | 3 |
