#include "numerics/time/ForwardEuler.h"

void ForwardEuler :: advance(Field1D& u, const SpatialOperator& op, const BoundaryCondition& bc, double time, double dt) const {
    bc.apply(u, time);
    Field1D rhs(u.grid(), u.numVariables(), u.numGhostCells());
    op.computeRHS(u, rhs);

    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
        const std::size_t j = u.physicalIndex(i);
        u[j] += dt * rhs[j];
    }
    /*
      Forward Euler computational sequence:
      1. Apply boundary conditions to populate ghost cells at time t.
      2. Compute the spatial RHS using the solution and ghost cells.
      3. Update only physical cells using U^(n+1) = U^n + dt * RHS.
      4. Ghost cells are not updated; they will be populated by the boundary condition before the next RHS evaluation.
    */
}

