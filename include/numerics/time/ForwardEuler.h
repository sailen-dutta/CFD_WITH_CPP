#pragma once
#include "numerics/time/TimeIntegrator.h"

class ForwardEuler : public TimeIntegrator {
    public:
        void advance(Field1D& u, const SpatialOperator& op, const BoundaryCondition& bc, double time, double dt) const override;
};