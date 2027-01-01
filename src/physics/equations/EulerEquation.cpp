#include "physics/equations/EulerEquation.h"
#include <cmath>
#include <stdexcept>

EulerEquation::EulerEquation(double gamma) : gamma_(gamma) {
	if (!std::isfinite(gamma_) || gamma_ <= 1){
		throw std::invalid_argument("gamma must be finite and greater than 1.");
	}
}

Vector EulerEquation::flux(const Vector& U) const {
	validateState(U);
	Vector F(numVariables());
	const double rho = U[0];
	const double momentum = U[1];
	const double E = U[2];

	const double u = momentum / rho;

	const double p = (gamma_ - 1.0) * (E - 0.5 * rho * u * u);

	F[0] = momentum;
	F[1] = momentum * u + p;
	F[2] = u * (E + p);

	return F;
}

double EulerEquation::maxWaveSpeed(const Vector& U) const {
	validateState(U);
	const double rho = U[0];
	const double momentum = U[1];
	const double E = U[2];

	const double u = momentum / rho;

	const double p = (gamma_ - 1.0) * (E - 0.5 * rho * u * u);

	const double a = std::sqrt(gamma_ * p / rho);

	return (std::abs(u) + a);
}

double EulerEquation::gamma() const {
	return gamma_;
}

std::size_t EulerEquation::numVariables() const {
	return 3;
}

void EulerEquation::validateState(const Vector& U) const {
	if (U.size() != numVariables()){
		throw std::invalid_argument("Euler state must contain exactly 3 components.");
	}
}
