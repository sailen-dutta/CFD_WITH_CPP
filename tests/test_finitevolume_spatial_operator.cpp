#include "numerics/spatial/FiniteVolumeSpatialOperator.h"
#include "numerics/flux/RusanovFlux.h"
#include "numerics/reconstruction/PiecewiseConstantReconstruction.h"
#include "physics/equations/BurgersEquation.h"
#include "numerics/boundary/PeriodicBC.h"
#include "numerics/reconstruction/MUSCLReconstruction.h"
#include "numerics/limiter/MinmodLimiter.h"
#include "physics/equations/EulerEquation.h"
#include "core/Field1D.h"
#include "core/Grid1D.h"
#include <gtest/gtest.h>
#include <random>

TEST(FiniteVolumeSpatialOperatorTest, ConstantFieldHasZeroRHS){
    /* A constant solution should remain constant 
       Since every cell contains the same value, flux entering a cell = flux leaving it
       Hence, RHS = -(F_right - F_left)/dx = 0 */
    Grid1D grid(0.0, 1.0, 11);
    BurgersEquation equation;
    RusanovFlux flux;
    PiecewiseConstantReconstruction reconstruction;
    Field1D U(grid, equation.numVariables(), 1);
    Field1D rhs(grid, equation.numVariables(), 1);

    U.fill(2.0);
    rhs.fill(0.0);


    FiniteVolumeSpatialOperator spatialOperator(equation, flux, reconstruction);

    spatialOperator.computeRHS(U, rhs);

    for (std::size_t i = 0; i < U.numPhysicalCells(); ++i){
		const std::size_t j = U.physicalIndex(i);
        EXPECT_DOUBLE_EQ(rhs[j][0], 0.0);
    }
}

TEST(FiniteVolumeSpatialOperatorTest, NonConstantBurgersField){
    /*
        Test the finite-volume spatial discretization for
        a non-constant Burgers solution.

        Burgers equation:

            U_t + F(U)_x = 0

        with

            F(U) = U^2 / 2.

        The spatial operator computes

            RHS_i = -(Fhat_{i+1/2} - Fhat_{i-1/2}) / dx.

        We use:
            - piecewise-constant reconstruction
            - Rusanov numerical flux
            - periodic boundaries
    */
   Grid1D grid(0.0, 1.0, 5);

   BurgersEquation equation;
   RusanovFlux flux;
   PiecewiseConstantReconstruction reconstruction;

   Field1D u(grid, equation.numVariables(), 1);
   Field1D rhs(grid, equation.numVariables(), 1);

   /* Non-constant periodic field: U = [1, 2, 3, 4, 5] */
   u[1][0] = 1.0;
   u[2][0] = 2.0;
   u[3][0] = 3.0;
   u[4][0] = 4.0;
   u[5][0] = 5.0;

   PeriodicBC boundary;
   boundary.apply(u, 0.0);

   rhs.fill(0.0);


   FiniteVolumeSpatialOperator spatial_operator(equation, flux, reconstruction);

   spatial_operator.computeRHS(u, rhs);

   /* For dx = 0.25, the expected RHS is: [ 65, -6, -10, -14, -35 ]

    The first cell includes the periodic interface between U[4] = 5 and U[0] = 1. */
    const double expected[] = {65.0, -6.0, -10.0, -14.0, -35.0};

    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
	const std::size_t si = u.physicalIndex(i);
        EXPECT_NEAR(rhs[si][0], expected[i], 1e-12);
    }
}

TEST(FiniteVolumeSpatialOperatorTest, ConstantFieldWithPeriodicBCProducesZeroRHS) {
	Grid1D grid(0.0, 1.0, 5);

	BurgersEquation equation;
	RusanovFlux flux;
	PiecewiseConstantReconstruction reconstruction;

	FiniteVolumeSpatialOperator op(equation, flux, reconstruction);

	Field1D U(grid, equation.numVariables(), 1);
	Field1D rhs(grid, equation.numVariables(), 1);

	/* G | C0 | C1 | C2 | C3 | C4 | G */
	U[1][0] = 3.0;
	U[2][0] = 3.0;
	U[3][0] = 3.0;
	U[4][0] = 3.0;
	U[5][0] = 3.0;

	PeriodicBC boundary;
	boundary.apply(U, 0.0);

	rhs.fill(123.0);

	op.computeRHS(U, rhs);

	/* All physical cells RHS values should be zero */
	for (std::size_t i = 0; i < U.numPhysicalCells(); ++i) {
		const std::size_t si = U.physicalIndex(i);

		EXPECT_DOUBLE_EQ(rhs[si][0], 0.0);
	}

	/* Ghost cell values should not be modified */
	EXPECT_DOUBLE_EQ(rhs[0][0], 123.0);
	EXPECT_DOUBLE_EQ(rhs[6][0], 123.0);
}

TEST(FiniteVolumeSpatialOperatorTest, SingleNonZeroValueProducesExpectedRHS) {
	Grid1D grid(0.0, 1.0, 5);

	BurgersEquation equation;
	RusanovFlux flux;
	PiecewiseConstantReconstruction reconstruction;

	FiniteVolumeSpatialOperator op(equation, flux, reconstruction);

	Field1D U(grid, equation.numVariables(), 1);
	Field1D rhs(grid, equation.numVariables(), 1);

	/* G | C0 | C1 | C2 | C3 | C4 | G */
	/* U in C1 = 1, rest all are zero */
	U[1][0] = U[3][0] = U[4][0] = U[5][0] = 0.0;
	U[2][0] = 1.0;

	PeriodicBC boundary;
	boundary.apply(U, 0.0);

	rhs.fill(0.0);

	op.computeRHS(U, rhs);

	std::vector<double> expectedRHS = {1, -4, 3, 0, 0};

	for (std::size_t i = 0; i < U.numPhysicalCells(); ++i){
		const std::size_t si = U.physicalIndex(i);
		EXPECT_DOUBLE_EQ(rhs[si][0], expectedRHS[i]);
	}
}

TEST(FiniteVolumeSpatialOperatorTest, ConservativePropertyWithRandomFieldValues) {
	/* For a conservative FV operator with periodic boundaries, the interface fluxes cancel when summed over all physical cells */
	Grid1D grid(0.0, 1.0, 5);

	BurgersEquation equation;
	RusanovFlux flux;
	PiecewiseConstantReconstruction reconstruction;

	FiniteVolumeSpatialOperator op(equation, flux, reconstruction);

	Field1D U(grid, equation.numVariables(), 1);
	Field1D rhs(grid, equation.numVariables(), 1);
	
	unsigned int seed = 56;
	std::mt19937 gen(seed);

	std::uniform_real_distribution<double> distrib(1.0, 5.0);

	for (std::size_t i = 0; i < U.numPhysicalCells(); ++i) {
		const std::size_t si = U.physicalIndex(i);
		U[si][0] = distrib(gen);
	}

	PeriodicBC boundary;
	boundary.apply(U, 0.0);

	rhs.fill(0.0);

	op.computeRHS(U, rhs);

	double totalRHS = 0.0;

	for (std::size_t i = 0; i < U.numPhysicalCells(); ++i) {
		const std::size_t si = U.physicalIndex(i);
		totalRHS += rhs[si][0];
	}

	EXPECT_NEAR(totalRHS, 0.0, 1e-12);
}

TEST(FiniteVolumeSpatialOperatorTest, MUSCLConstantFieldWithPeriodicBCProducesZeroRHS){
	Grid1D grid(0.0, 1.0, 5);

	BurgersEquation equation;
	RusanovFlux flux;
	MinmodLimiter limiter;
	MUSCLReconstruction reconstruction(limiter);

	Field1D U(grid, equation.numVariables(), 2);
	Field1D rhs(grid, equation.numVariables(), 2);

	for (std::size_t i = 0; i < U.numPhysicalCells(); ++i){
		const std::size_t j = U.physicalIndex(i);
		U[j][0] = 2.0;
	}

	PeriodicBC bc;
	bc.apply(U, 0.0);

	/* Initialize rhs with a sentinel value */
	rhs.fill(123.0);

	FiniteVolumeSpatialOperator op(equation, flux, reconstruction);

	op.computeRHS(U, rhs);

	/* Physical cells RHS should be zero */
	for (std::size_t i = 0; i < U.numPhysicalCells(); ++i){
		const std::size_t j = U.physicalIndex(i);
		EXPECT_NEAR(rhs[j][0], 0.0, 1e-12);
	}

	/* Ghost cell values of rhs should remain unchanged */
	for (std::size_t i = 0; i < U.numGhostCells(); ++i){
		EXPECT_DOUBLE_EQ(rhs[i][0], 123.0);
		EXPECT_DOUBLE_EQ(rhs[U.size() - i - 1][0], 123.0);
	}
}

TEST(FiniteVolumeSpatialOperatorTest, MUSCLConservativePropertyWithPeriodicBC) {
	Grid1D grid(0.0, 1.0, 5);

	BurgersEquation equation;
	RusanovFlux flux;
	MinmodLimiter limiter;
	MUSCLReconstruction reconstruction(limiter);

	Field1D U(grid, equation.numVariables(), 2);
	Field1D rhs(grid, equation.numVariables(), 2);

	U[2][0] = 1.0;
	U[3][0] = 2.0;
	U[4][0] = 3.0;
	U[5][0] = 2.0;
	U[6][0] = 1.5;

	rhs.fill(0.0);

	PeriodicBC bc;
	bc.apply(U, 0);

	FiniteVolumeSpatialOperator op(equation, flux, reconstruction);

	op.computeRHS(U, rhs);

	double totalRHS = 0;
	
	for (std::size_t i = 0; i < U.numPhysicalCells(); ++i){
		const std::size_t j = U.physicalIndex(i);		
		totalRHS += rhs[j][0] * grid.dx();
	}

	EXPECT_NEAR(totalRHS, 0.0, 1e-12);
}

TEST(FiniteVolumeSpatialOperatorTest, NonUniformEulerField) {
	Grid1D grid(0.0, 1.0, 5);

	EulerEquation equation;
	RusanovFlux flux;
	PiecewiseConstantReconstruction reconstruction;

	Field1D U(grid, equation.numVariables(), 1);
	Field1D rhs(grid, equation.numVariables(), 1);

	/*
        Conservative states:

        Cell 0: [1.0, 0.0, 2.5]
        Cell 1: [0.8, 0.0, 2.0]
        Cell 2: [0.6, 0.0, 1.5]
        Cell 3: [0.8, 0.0, 2.0]
        Cell 4: [1.0, 0.0, 2.5]
    */

	const Vector states[] = {
		{1.0, 0.0, 2.5},
		{0.8, 0.0, 2.0},
		{0.6, 0.0, 1.5},
		{0.7, 0.0, 1.8},
		{0.9, 0.0, 2.2}
	};

	for (std::size_t i = 0; i < U.numPhysicalCells(); ++i){
		U[U.physicalIndex(i)] = states[i];
	}

	PeriodicBC bc;
	bc.apply(U, 0.0);

	rhs.fill(123.0);

	FiniteVolumeSpatialOperator op(equation, flux, reconstruction);
	op.computeRHS(U, rhs);
	EXPECT_DOUBLE_EQ(rhs[0][0], 123.0);
	EXPECT_DOUBLE_EQ(rhs[U.size() - 1][0], 123.0);
	
	std::vector<Vector> interfaceFlux(U.numPhysicalCells());
	for (std::size_t i = 0; i < U.numPhysicalCells(); ++i) {
		const std::size_t left = U.physicalIndex(i);
		const std::size_t right = U.physicalIndex((i + 1) % U.numPhysicalCells());

		interfaceFlux[i] = flux.compute(U[left], U[right], equation);
	}

	for (std::size_t i = 0; i < U.numPhysicalCells(); ++i) {
    	const std::size_t j = U.physicalIndex(i);
    	const std::size_t leftInterface = (i + U.numPhysicalCells() - 1) % U.numPhysicalCells();

    	const Vector expectedRHS = -(interfaceFlux[i] - interfaceFlux[leftInterface]) / grid.dx();

    	for (std::size_t k = 0; k < U.numVariables(); ++k) {
        	EXPECT_NEAR(rhs[j][k], expectedRHS[k], 1e-12);
    	}
	}
}


