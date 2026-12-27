#pragma once

#include "core/Field1D.h"
#include "numerics/spatial/SpatialOperator.h"
#include "numerics/boundary/BoundaryCondition.h"

class TimeIntegrator {
    public:
        virtual ~TimeIntegrator() = default;
        virtual void advance(Field1D& u, const SpatialOperator& op, const BoundaryCondition& bc, double time, double dt) const = 0;
};