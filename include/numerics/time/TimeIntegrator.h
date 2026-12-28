#pragma once

#include "core/Field1D.h"
#include "numerics/spatial/SpatialOperator.h"
#include "numerics/boundary/BoundaryCondition.h"

class TimeIntegrator {
    public:
        virtual ~TimeIntegrator() = default;
        /*
        * Advances the solution from time t to t + dt.
        *
        * Boundary conditions are applied before every RHS evaluation,
        * including intermediate Runge-Kutta stages.
        *
        * Only physical cells are updated by the time integrator.
        * Ghost cells are populated by the boundary condition.
        *
        * After advance() returns, ghost cells may contain boundary
        * values evaluated at an intermediate stage time or at time t.
        * They should not be assumed valid at t + dt.
        * The boundary condition is reapplied before the next RHS evaluation.
        */
        virtual void advance(Field1D& u, const SpatialOperator& op, const BoundaryCondition& bc, double time, double dt) const = 0;
};