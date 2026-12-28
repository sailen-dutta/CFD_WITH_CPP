#include "numerics/time/SSPRK3.h"

void SSPRK3::advance(Field1D& u, const SpatialOperator& op, const BoundaryCondition& bc, double time, double dt) const {
    bc.apply(u, time);
    Field1D u0(u);
    Field1D u1(u);
    Field1D u2(u);

    Field1D rhs(u.grid(), u.numVariables(), u.numGhostCells());
    const std::size_t N = u.numPhysicalCells();

    /* Stage 1 */
    op.computeRHS(u0, rhs);

    for (std::size_t i = 0; i < N; ++i){
        const std::size_t j = u.physicalIndex(i);
        u1[j] = u0[j] + dt * rhs[j];
    }

    /* Stage 2 */
    bc.apply(u1, time + dt);
    op.computeRHS(u1, rhs);

    for (std::size_t i = 0; i < N; ++i){
        const std::size_t j = u.physicalIndex(i);
        u2[j] = 0.75 * u0[j] + 0.25 * (u1[j] + dt * rhs[j]);
    }

    /* Stage 3 */
    bc.apply(u2, time + 0.5 * dt);
    op.computeRHS(u2, rhs);

    for (std::size_t i = 0; i < N; ++i){
        const std::size_t j = u.physicalIndex(i);
        u[j] = (1.0 / 3.0) * u0[j] + (2.0 / 3.0) * (u2[j] + dt * rhs[j]);
    }
}

/* Stage 1:

Apply BC at t_n

Calculate L(U^n)

Construct U^(1)

Stage 2:

Apply BC at t_n + Delta t

Calculate L(U^(1))

Construct U^(2)

Stage 3:

Apply BC at t_n+Delta t/2

Calculate L(U^(2))

Construct U^{n+1}

*/