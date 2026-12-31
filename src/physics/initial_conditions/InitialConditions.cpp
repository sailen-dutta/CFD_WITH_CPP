#include "physics/initial_conditions/InitialConditions.h"

/* Burgers' equation has a single conserved variable.
   Store the initial condition in the first (and only) component
   of the conserved variable vector. */
void InitialConditions::squarePulse(Field1D& field, double x_start, double x_end, double value){
    for (size_t i = 0; i < field.numPhysicalCells(); ++i){
		const std::size_t j = field.physicalIndex(i);
        const double x = field.grid().x(i);
        if (x >= x_start && x <= x_end){
            field[j][0] = value;
        }
		else{
			field[j][0] = 0.0;
		}
    }
}

void InitialConditions::gaussian(Field1D& field, double center, double sigma){
    for (size_t i = 0; i < field.numPhysicalCells(); ++i){
		const std::size_t j = field.physicalIndex(i);
        const double x = field.grid().x(i);
        const double exponent = -((x - center) * (x - center))/(2.0 * sigma * sigma);
        field[j][0] = std::exp(exponent);
    }
}

void InitialConditions::sinewave(Field1D& field){
    constexpr double pi = std::numbers::pi;
    for (size_t i = 0; i < field.numPhysicalCells(); ++i){
		const std::size_t j = field.physicalIndex(i);
        double x = field.grid().x(i);
        field[j][0] = std::sin(4 * pi * x);
    }
}

void InitialConditions::sodShockTube(Field1D& field, double x_discontinuity, double gamma) {

	const double rho_left = 1.0;
	const double u_left   = 0.0;
	const double p_left   = 1.0;

	const double rho_right = 0.125;
	const double u_right   = 0.0;
	const double p_right   = 0.1;

	const double E_left  = p_left / (gamma - 1.0) + 0.5 * rho_left * u_left * u_left;
	const double E_right = p_right / (gamma - 1.0) + 0.5 * rho_right * u_right * u_right;

	for (std::size_t i = 0; i < field.numPhysicalCells(); ++i) {
		const std::size_t j = field.physicalIndex(i);
		const double x = field.grid().x(i);

		if (x < x_discontinuity) {
			field[j][0] = rho_left;
			field[j][1] = rho_left * u_left;
			field[j][2] = E_left;
		}
		else {
			field[j][0] = rho_right;
			field[j][1] = rho_right * u_right;
			field[j][2] = E_right;
		}
	}
}

