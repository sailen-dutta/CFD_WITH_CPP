# CFD_WITH_CPP

An ongoing open-source Computational Fluid Dynamics (CFD) project written in modern C++20.

The project is developed from scratch as a learning and research platform to connect CFD theory with practical scientific software engineering. Its initial focus is one-dimensional hyperbolic conservation laws, with a longer-term goal of developing a two-dimensional incompressible-flow solver.

## Objectives

- Implement numerical methods for CFD from first principles.
- Develop maintainable, modular modern C++ software.
- Build reusable infrastructure for scientific simulations.
- Establish correctness through unit tests and numerical verification.
- Explore high-performance computing techniques after the numerical foundations are established.

---

## Current Capabilities

### Core infrastructure

- Custom dynamic `Vector` class.
- Structured one-dimensional mesh (`Grid1D`).
- Multi-variable solution field abstraction (`Field1D`).
- Modular CMake build system using C++20.
- Unit testing with GoogleTest.
- JSON-driven runtime configuration.

### Governing equations

Implemented equation models:

- One-dimensional linear advection.
- One-dimensional inviscid Burgers equation.
- One-dimensional compressible Euler equations.

The Euler equation implementation is available; the Sod shock-tube problem remains part of the planned verification work.

### Spatial discretization

The solver uses a conservative finite-volume formulation with numerical fluxes and reconstruction at cell interfaces.

Implemented numerical flux:

- Rusanov (local Lax-Friedrichs) flux.

Implemented reconstruction methods:

- Piecewise constant reconstruction (first order).
- MUSCL reconstruction (second order).

Implemented slope limiters:

- Unlimited.
- Minmod.
- Van Leer.
- Superbee.

### Time integration

The time-integration framework currently provides:

- Forward Euler.
- Second-order Runge-Kutta (Heun's method).
- SSPRK3 (third-order strong-stability-preserving Runge-Kutta).

Integration of ghost cells and boundary conditions throughout the time-integration stages is under development. The intended treatment is to apply boundary conditions before every spatial-operator evaluation, including intermediate Runge-Kutta stages.

### Boundary conditions and ghost cells

The field infrastructure supports ghost-cell storage. Boundary-condition and time-integrator integration is being completed and tested; this capability should therefore be considered work in progress rather than a fully validated end-to-end solver feature.

---

## Software Architecture

The code is organised around interfaces between the time integrator, spatial operator, numerical flux, reconstruction, slope limiter, equation model, mesh and solution field.

The design uses:

- Abstract interfaces and runtime polymorphism.
- Factory-based component selection.
- Function-pointer-based registries.
- Dependency injection between solver components.

Implemented factories include:

- Time integrator factory.
- Output writer factory.
- Initial condition factory.
- Reconstruction factory.
- Numerical flux factory.
- Slope limiter factory.

A boundary-condition factory is not yet implemented.

---

## Input Configuration

Simulations are configured using JSON files. Numerical components can be selected at runtime through the configuration system.

For example, a configuration can specify the governing equation, numerical flux, reconstruction method, time integrator and initial condition. Refer to the files in `config/` for the configuration format supported by the current application.

---

## Output and Analysis

Supported output formats:

- CSV.
- Tecplot ASCII.
- VTK.

The project also includes Python utilities for:

- Solution visualization.
- Comparing numerical solutions.
- Regression comparisons.
- Numerical error analysis.

The Python utilities use NumPy, Pandas and Matplotlib.

---

## Testing and Verification

The project uses GoogleTest for unit testing. Tests cover core data structures and numerical components, including equation models, fluxes, spatial operators, reconstruction, limiters, boundary conditions, time integrators and factories as these components are developed.

Unit tests check individual component behaviour. Separate numerical verification cases are used to assess the accuracy and behaviour of complete simulations. The Sod shock-tube problem is a planned verification milestone for the Euler solver.

Run the test suite from the build directory:

```bash
ctest --output-on-failure
```

---

## Build Instructions

The project uses CMake and requires a C++20-capable compiler, CMake, Ninja (for the generator shown below), GoogleTest and nlohmann-json.

Configure the project from the repository root:

```bash
cmake -S . -B build -G Ninja
```

Build:

```bash
cmake --build build
```

Run the tests:

```bash
ctest --test-dir build --output-on-failure
```

The available applications are built as configured by CMake. Run an application from the build output directory using its generated executable name.

---

## Project Structure

The repository is organised broadly as follows:

```text
CFD_WITH_CPP/
├── include/
│   ├── core/              Core data structures
│   ├── numerics/
│   │   ├── boundary/      Boundary conditions
│   │   ├── flux/          Numerical fluxes
│   │   ├── limiter/       Slope limiters
│   │   ├── reconstruction/
│   │   ├── spatial/       Spatial operators
│   │   └── time/          Time integrators
│   ├── physics/
│   │   ├── equations/
│   │   ├── exact_solutions/
│   │   └── initial_conditions/
│   └── io/                Input/output infrastructure
├── src/                   Implementations
├── apps/                  Solver applications
├── tests/                 GoogleTest unit tests
├── python/                Visualization and analysis tools
├── config/                JSON simulation configurations
└── comparison/            Numerical comparison data and tools
```

---

## Development Roadmap

### 1D compressible flow

1. Complete ghost-cell and boundary-condition integration.
2. Validate Forward Euler, RK2 and SSPRK3 with boundary conditions, including intermediate Runge-Kutta stages.
3. Validate the Burgers solver with ghost cells.
4. Complete and verify the Sod shock-tube problem using the one-dimensional Euler equations.
5. Validate MUSCL reconstruction and the implemented slope limiters on Euler solutions.

### 2D incompressible flow

After establishing a reliable one-dimensional compressible-flow solver, move to a separate two-dimensional incompressible-flow formulation. This will require appropriate discretization of the incompressible governing equations and a suitable pressure-velocity coupling strategy, rather than assuming that the existing hyperbolic-equation framework can be reused unchanged.

Planned work includes:

- Develop the two-dimensional mesh and field infrastructure required by the solver.
- Implement the incompressible governing equations and pressure-velocity coupling.
- Implement appropriate spatial discretization and boundary conditions.
- Verify the solver against standard incompressible-flow benchmark problems.

### High-performance computing

Once the numerical methods and solver behaviour are validated:

- Explore MPI-based domain decomposition and parallel execution.
- Investigate performance and scalability for larger simulations.

---

## Long-Term Vision

The long-term goal is to evolve this repository into a small, well-structured CFD research framework. The emphasis is on numerical correctness, clear architecture, maintainability and a sound understanding of the underlying methods. Performance and parallel execution will be introduced progressively, after establishing a reliable numerical foundation.
