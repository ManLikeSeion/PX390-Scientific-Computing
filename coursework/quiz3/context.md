# Assignment 3 project context

This file is a working reference for agents helping with `quiz3`. It separates the official course requirements from the student's additional working preferences. If there is a conflict, follow the formal specification for submission behavior and the student's preferences for how assistance and code changes should be handled.

## Source documents

- Official specification: `PX390_Assignment3_02Dec2026.pdf` in this folder (PX390, 2026-27, Assignment 3: waves on a non-uniform string).
- Moodle course page export: `C:\Users\seion\Downloads\Course_ PX390_Scientific Computing _ Moodle@Warwick.htm`.
- Moodle identifies the assignment as worth 25%, released 02-Dec-2026, due Wednesday 20-Jan-2027 at 24:00 (week 16). The Moodle section says submission is one C source file through Moodle; multiple submissions are allowed before the deadline, but a submission made before the deadline prevents a later submission after the deadline. Otherwise late submissions follow the usual penalties.

## Official assignment requirements

### Physical model and numerical task

Write a C program to compute the displacement of a stretched string with position-dependent tension. The PDE is

`rho * u_tt = d/dx [ T(x) * u_x ]`, for `0 <= x <= L`,

where `rho > 0` is constant and `T(x) > 0` is a smooth, arbitrary tension function supplied as grid values. The boundary conditions are mixed:

- Fixed left end: `u(0,t) = 0` (Dirichlet).
- Free right end: `u_x(L,t) = 0` (Neumann).

Initial conditions are `u(x,0) = f(x)` and `u_t(x,0) = g(x)`. The initial functions and supplied tension values must be consistent with the boundary conditions.

Use `N >= 3` equally spaced points, indexed `j = 0,...,N-1`, with `x_j = j*dx` and `dx = L/(N-1)`. Use an implicit finite-difference method and aim for at least second-order accuracy in both space and time.

The PDF suggests writing the spatial term as the derivative of `G(x)=T(x)*u_x`; it specifically advises against applying the product rule. It also suggests introducing velocity `v=u_t` and advancing displacement and velocity as two coupled first-order equations. These are suggestions to inform implementation, not a prescribed unique scheme.

### Input files

Read `input.txt`, exactly six lines, in this order:

1. `L`: positive `double`, string length.
2. `N`: `long int`, at least 3, number of grid points.
3. `dt`: positive `double`, time step.
4. `tf`: non-negative `double`, final simulation time.
5. `tD`: positive `double`, interval between requested output times.
6. `rho`: positive `double`, mass per unit length.

Read `coefficients.txt` with exactly `N` rows and three whitespace-separated columns, ordered by increasing `j`: `T(x_j)`, `f(x_j)`, `g(x_j)`. Positions are not in this file. All tension values are positive.

### Output file and requested times

Write `output.dat` with three whitespace-separated columns in this order: `time position displacement`. Do not write a header. For each requested time, write exactly `N` rows with positions in increasing order and at least 10 significant digits.

Requested output times are `0, tD, 2*tD, ...` strictly less than `tf`, followed by `tf` once (without duplication). If `tf == 0`, output only the initial state. Output times must match the requested values to numerical roundoff. The internal timestep may be shortened as needed to land exactly on an output time; internal steps need not equal `tD`.

### Build and submission constraints

- The submitted artifact must be a single C source file named `prog3.c`, containing all needed code. Do not require separate user-defined headers or source files. Standard C and MKL headers are permitted.
- On von Neumann, the PDF specifies:

  ```sh
  module purge
  module load intel impi imkl
  gcc -Wall -Wextra -std=c99 -o prog3 prog3.c -lm -lmkl -liomp5
  ```

- The program must compile without errors or warnings and must not require libraries beyond the provided setup. For LAPACK, include `#include <mkl_lapacke.h>`.
- The PDF spells the library “LAPACK”; Moodle's section has a typo (“LAPAC”). Use LAPACK.
- If using functions from `band_utility.c`, copy the needed function code into `prog3.c`; the submitted program cannot depend on the separate template file. Moodle links `band_utility.c` as a template for setting up the coupling coefficient matrix. The PDF says acknowledgment is not required, but the student's stricter inline attribution preference below applies to copied/adapted code.
- Moodle explicitly warns that its example `input.txt`, `coefficients.txt`, and `output.txt` files demonstrate formatting only; their values/results are not guaranteed to form a valid matching test case. The local `eg_inputs.txt`, `eg_coefficients.txt`, and `eg_outputs.txt` are these formatting examples, not a correctness oracle.

### Suggested verification cases

For constant tension `T(x)=T0`, use `f(x)=sin(pi*x/(2*L))` and `g(x)=0`. The exact solution is

`u(x,t) = sin(pi*x/(2*L)) * cos((pi*t/(2*L))*sqrt(T0/rho))`.

Check the solution and both boundary conditions. Also test nonzero initial velocity and varying tension. Compare results as grid spacing and timestep are reduced to assess accuracy and stability. The assignment will use multiple input files, not just the example.

## Student's additional preferences for assistance

These are the student's instructions for project collaboration, not extra text from Moodle:

- The work should remain originally the student's. Preserve their existing approach and overarching program logic.
- If code fails or does not meet the specification, help debug it while keeping that overarching logic; explain before proposing any substantial redesign.
- Do not leave unused variables.
- Keep memory use optimal and free every allocation before program exit.
- Comment all code. Any code snippet or implementation material that is not original to the student must have an inline source citation in a code comment. This includes adapted/copied template or externally sourced code, even though the PDF says acknowledging `band_utility.c` is optional.
- Inputs can generally be treated as non-malicious. Still satisfy the stated input constraints and handle ordinary I/O/allocation/solver failures sensibly.

## Current folder snapshot (2026-12-02)

- `prog3.c` and `band_utility.c` exist but were empty when this context was assembled.
- `PX390_Assignment3_02Dec2026.pdf` is the official specification.
- `eg_inputs.txt`, `eg_coefficients.txt`, and `eg_outputs.txt` are local example-format files and should not be used as an expected correct solution.

When assisting, check the current source and this context together. Treat the PDF as authoritative for assignment behavior and this file's student-preference section as authoritative for how to make changes.
