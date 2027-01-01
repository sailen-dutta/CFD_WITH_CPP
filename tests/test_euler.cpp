#include "physics/equations/EulerEquation.h"
#include "physics/initial_conditions/InitialConditions.h"
#include "numerics/flux/RusanovFlux.h"
#include "numerics/reconstruction/PiecewiseConstantReconstruction.h"
#include "numerics/boundary/PeriodicBC.h"
#include "numerics/spatial/FiniteVolumeSpatialOperator.h"
#include "core/Grid1D.h"
#include "core/Field1D.h"
#include "core/Vector.h"
#include <cmath>
#include <limits>
#include <gtest/gtest.h>

TEST(EulerEquationTest, DefaultGamma) {
	EulerEquation equation;
	EXPECT_DOUBLE_EQ(equation.gamma(), 1.4);
}

TEST(EulerEquationTest, CustomGamma) {
	EulerEquation equation(1.67);
	EXPECT_DOUBLE_EQ(equation.gamma(), 1.67);
}

TEST(EulerEquationTest, RejectGammaEqualToOne){
	EXPECT_THROW(EulerEquation equation(1.0), std::invalid_argument);	
}

TEST(EulerEquationTest, RejectGammaBelowOne){
	EXPECT_THROW(EulerEquation equation(-1.4), std::invalid_argument);	
}

TEST(EulerEquationTest, RejectGammaNaN){
	EXPECT_THROW(EulerEquation equation(std::numeric_limits<double>::quiet_NaN()), std::invalid_argument);	
}

TEST(EulerEquationTest, RejectGammaInfinity){
	EXPECT_THROW(EulerEquation equation(std::numeric_limits<double>::infinity()), std::invalid_argument);
}

TEST(EulerEquationTest, RejectStateWithIncorrectSize){
	EulerEquation equation;
	Vector U1 = {-2.0, -7.35};
	Vector U2 = {1.2, 3.4, 5.6, 7.8};
	EXPECT_THROW(equation.flux(U1), std::invalid_argument);
	EXPECT_THROW(equation.maxWaveSpeed(U1), std::invalid_argument);
	EXPECT_THROW(equation.flux(U2), std::invalid_argument);	
	EXPECT_THROW(equation.maxWaveSpeed(U2), std::invalid_argument);
}


TEST(EulerEquationTest, LeftSodStateFlux) {
	EulerEquation equation;
	/* Use left sod state (rho, u, p) = (1, 0, 1)
	   Convert to conserved variables: E = p/(gamma - 1) + 1/2 * (rho * u * u) = 1/0.4 = 2.5
	   Physical flux = [0, 1, 0]
	*/
	Vector U = {1.0, 0.0, 2.5};
	
	Vector F = equation.flux(U);

	EXPECT_DOUBLE_EQ(F[0], 0.0);
	EXPECT_DOUBLE_EQ(F[1], 1.0);
	EXPECT_DOUBLE_EQ(F[2], 0.0);
}

TEST(EulerEquationTest, LeftSodStateWaveSpeed) {
	EulerEquation equation;

	Vector U = {1.0, 0.0, 2.5};
	
	const double a = std::sqrt(equation.gamma() * 1.0/ U[0]);	/* a = sqrt(gamma*p/rho) */	
	EXPECT_DOUBLE_EQ(equation.maxWaveSpeed(U), a);
}

TEST(EulerEquationTest, HasThreeVariables) {
	EulerEquation equation;

	EXPECT_EQ(equation.numVariables(), 3);
}

TEST(EulerEquationTest, RightSodStateFlux) {
	EulerEquation equation;

	/* Use right sod state (rho, u, p) = (0.125, 0, 0.1)
	   E = p/(gamma - 1) + 1/2 * (rho * u * u) = 0.1/0.4 = 0.25
	   Physical flux = [0, 0.1, 0]
	*/
	Vector U = {0.125, 0, 0.25};

	Vector F = equation.flux(U);

	EXPECT_DOUBLE_EQ(F[0], 0.0);
	EXPECT_DOUBLE_EQ(F[1], 0.1);
	EXPECT_DOUBLE_EQ(F[2], 0.0);
}

TEST(EulerEquationTest, RightSodStateWaveSpeed) {
	EulerEquation equation;

	Vector U = {0.125, 0, 0.25};

	const double a = std::sqrt(equation.gamma() * 0.1 / 0.125);

	EXPECT_DOUBLE_EQ(equation.maxWaveSpeed(U), a);
}

TEST(EulerEquationTest, InitialConditionSodShockTube) {
	Grid1D grid(0.0, 1.0, 11);
	Field1D field(grid, 3);

	InitialConditions::sodShockTube(field);

	// Left State
	EXPECT_DOUBLE_EQ(field[2][0], 1.0);
	EXPECT_DOUBLE_EQ(field[2][1], 0.0);
	EXPECT_DOUBLE_EQ(field[2][2], 2.5);

	// Right State
	EXPECT_DOUBLE_EQ(field[8][0], 0.125);
	EXPECT_DOUBLE_EQ(field[8][1], 0.0);
	EXPECT_DOUBLE_EQ(field[8][2], 0.25);
}

TEST(EulerEquationTest, NonZeroVelocity) {
	EulerEquation equation;

	Vector U1 = {1.0, 2.0, 4.5};
	Vector U2 = {1.0, -2.0, 4.5};

	const double u1 = U1[1] / U1[0];
	const double a1 = std::abs(u1) + std::sqrt(equation.gamma() * 1.0 / U1[0]);

	const double u2 = U2[1] / U2[0];
	const double a2 = std::abs(u2) + std::sqrt(equation.gamma() * 1.0 / U2[0]);
	EXPECT_DOUBLE_EQ(equation.maxWaveSpeed(U1), a1);
	EXPECT_DOUBLE_EQ(equation.maxWaveSpeed(U2), a2);
}

TEST(EulerEquationTest, RusanovFluxIsCalculatedCorrectly) {
	EulerEquation equation;

	Vector UL{1.0, 0, 2.5}, UR{0.125, 0.0, 0.25};

	RusanovFlux numericalFlux;

	Vector rusanovFlux = numericalFlux.compute(UL, UR, equation);

	const double a = std::sqrt(equation.gamma());
	Vector expected{0.4375 * a, 0.55, 1.125 * a};

	for (std::size_t i = 0; i < equation.numVariables(); ++i) {
		EXPECT_NEAR(rusanovFlux[i], expected[i], 1e-12);
	}	
}

TEST(EulerEquationTest, UniformEulerStateProducesZeroRHS) {
	Grid1D grid(0.0, 1.0, 11);

	EulerEquation equation;
	RusanovFlux flux;
	PiecewiseConstantReconstruction reconstruction;

	Field1D U(grid, equation.numVariables(), 1);
	Field1D rhs(grid, equation.numVariables(), 1);

	// Uniform conservative state: rho = 1, rho*u = 2, E = 4.5
    const Vector state = {1.0, 2.0, 4.5};

	// Initialise all physical cells with the same state.
    for (std::size_t i = 0; i < U.numPhysicalCells(); ++i) {
        const std::size_t j = U.physicalIndex(i);

        for (std::size_t k = 0; k < U.numVariables(); ++k) {
            U[j][k] = state[k];
        }
    }

	PeriodicBC bc;
	bc.apply(U,0);

	rhs.fill(0.0);

	FiniteVolumeSpatialOperator op(equation, flux, reconstruction);

	op.computeRHS(U, rhs);

	// A uniform state must produce zero RHS for every physical cell.
    for (std::size_t i = 0; i < U.numPhysicalCells(); ++i) {
        const std::size_t j = U.physicalIndex(i);

        for (std::size_t k = 0; k < U.numVariables(); ++k) {
            EXPECT_NEAR(rhs[j][k], 0.0, 1e-12);
        }
    }	
}