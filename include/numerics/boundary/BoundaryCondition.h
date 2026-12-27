#pragma once

#include "core/Field1D.h"

class BoundaryCondition {
	public:
		virtual ~BoundaryCondition() = default;
		virtual void apply(Field1D& field, double time) const = 0;	/* The time parameter specifies the physical time at which the boundary condition must be evaluated. */
};

