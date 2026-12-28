#include "numerics/time/RK2.h"

void RK2::advance(Field1D& u, const SpatialOperator& op, const BoundaryCondition& bc, double time, double dt) const{
    bc.apply(u, time);
    Field1D u0(u);
    Field1D u1(u);

    Field1D k1(u.grid(), u.numVariables(), u.numGhostCells());
    Field1D k2(u.grid(), u.numVariables(), u.numGhostCells());

    const std::size_t N = u.numPhysicalCells();
    /* Stage 1 */
    op.computeRHS(u0, k1);

    for (std::size_t i = 0; i < N; ++i){
        const std::size_t j = u.physicalIndex(i);
        u1[j] = u0[j] + dt * k1[j];
    }

    /* Stage 2 */
    bc.apply(u1, time + dt);
    op.computeRHS(u1, k2);

    for (std::size_t i = 0; i < N; ++i){
        const std::size_t j = u.physicalIndex(i);
        u[j] = u0[j] + 0.5 * dt * (k1[j] + k2[j]);
    }
}

/* Create working fields */

// Apply BC to u at time t_n.
// Copy the boundary-populated solution into u0 and u1.

// Allocate k1 and k2 with the same ghost-cell layout as u.

/* Stage 1 */

// Compute k1 = L(u0).

// Update physical cells of u1:
// u1 = u0 + dt * k1

/* Stage 2 */

// Apply BC to u1 at time t_n + dt.

// Compute k2 = L(u1).

// Update physical cells of u:
// u = u0 + 0.5 * dt * (k1 + k2)
