#pragma once
#include "numerics/time/TimeIntegrator.h"

class SSPRK3 : public TimeIntegrator {
    public:
        void advance(Field1D& u, const SpatialOperator& op, const BoundaryCondition& bc, double time, double dt) const override;
};