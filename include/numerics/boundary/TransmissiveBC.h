#pragma once
#include "numerics/boundary/BoundaryCondition.h"
class TransmissiveBC : public BoundaryCondition {
	public:
		void apply(Field1D& field, double /* time */) const override;
};
