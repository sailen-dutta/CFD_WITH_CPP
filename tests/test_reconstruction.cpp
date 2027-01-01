#include "numerics/reconstruction/PiecewiseConstantReconstruction.h"
#include "numerics/reconstruction/MUSCLReconstruction.h"
#include "numerics/limiter/UnlimitedLimiter.h"
#include "numerics/limiter/MinmodLimiter.h"
#include "numerics/reconstruction/ReconstructionFactory.h"
#include "numerics/boundary/PeriodicBC.h"
#include "core/Field1D.h"
#include "core/Grid1D.h"

#include <gtest/gtest.h>

TEST(PiecewiseConstantReconstructionTest, ConstantField){
    Grid1D grid(0.0, 1.0, 5);
    Field1D U(grid, 1);
    
    U.fill(3.0);

    PiecewiseConstantReconstruction reconstruction;

    Vector UL(1);
    Vector UR(1);

    reconstruction.reconstruct(U, 2, UL, UR);

    EXPECT_DOUBLE_EQ(UL[0], 3.0);
    EXPECT_DOUBLE_EQ(UR[0], 3.0);
}

TEST(PiecwiseConstantReconstructionTest, UsesAdjacentCellValues){
    Grid1D grid(0.0, 1.0, 5);
    Field1D U(grid, 1);

    U[0][0] = 1.0;
    U[1][0] = 2.0;
    U[2][0] = 4.0;
    U[3][0] = 8.0;
    U[4][0] = 16.0;

    Vector UL(1);
    Vector UR(1);

    PiecewiseConstantReconstruction reconstruction;

    /* Interface 2 is between cell 2 and cell 3 */
    reconstruction.reconstruct(U, 2, UL, UR);

    EXPECT_DOUBLE_EQ(UL[0], 4.0);
    EXPECT_DOUBLE_EQ(UR[0], 8.0);
}

TEST(PiecewiseConstantReconstructionTest, ReconstructionAtLeftBoundary) {
	Grid1D grid(0.0, 1.0, 5);
	Field1D U(grid, 1, 1);

	/* G | C0 | C1 | C2 | C3 | C4 | G */
	U[0][0] = 50.0;	/* Left ghost */
	U[1][0] = 10.0;

	Vector UL(1), UR(1);

	PiecewiseConstantReconstruction reconstruction;

	/* Interface 0 is between left ghost and C0 */
	reconstruction.reconstruct(U, 0, UL, UR);

	EXPECT_DOUBLE_EQ(UL[0], 50.0);
	EXPECT_DOUBLE_EQ(UR[0], 10.0);
}

TEST(PiecewiseConstantReconstructionTest, ReconstructionAtRighttBoundary) {
	Grid1D grid(0.0, 1.0, 5);
	Field1D U(grid, 1, 1);

	/* G | C0 | C1 | C2 | C3 | C4 | G */
	U[6][0] = 50.0;	/* right ghost */
	U[5][0] = 10.0;

	Vector UL(1), UR(1);

	PiecewiseConstantReconstruction reconstruction;

	/* Interface 5 is between right ghost and C4 */
	reconstruction.reconstruct(U, 5, UL, UR);

	EXPECT_DOUBLE_EQ(UL[0], 10.0);
	EXPECT_DOUBLE_EQ(UR[0], 50.0);
}

TEST(PiecewiseConstantReconstructionTest, RequiresOneGhostCell) {
    PiecewiseConstantReconstruction reconstruction;
    std::size_t numGhostCells = reconstruction.requiredGhostCells();
    EXPECT_EQ(numGhostCells, 1);
}


TEST(MUSCLReconstructionTest, ConstantField){
    Grid1D grid(0.0, 1.0, 5);
    Field1D U(grid, 1);

    U.fill(3.0);

    UnlimitedLimiter limiter;
    MUSCLReconstruction reconstruction(limiter);

    Vector UL(1);
    Vector UR(1);

    reconstruction.reconstruct(U,2,UL,UR);

    EXPECT_DOUBLE_EQ(UL[0], 3.0);
    EXPECT_DOUBLE_EQ(UR[0], 3.0);
}

TEST(MUSLReconstructionTest, LinearField){
    Grid1D grid(0.0, 1.0, 5);
    Field1D U(grid, 1);

    U[0][0] = 1.0;
    U[1][0] = 2.0;
    U[2][0] = 3.0;
    U[3][0] = 4.0;
    U[4][0] = 5.0;

    UnlimitedLimiter limiter;
    MUSCLReconstruction reconstruction(limiter);

    Vector UL(1);
    Vector UR(1);

    /* Interface 2 is between cell 2 and cell 3 */
    reconstruction.reconstruct(U, 2, UL, UR);

    EXPECT_DOUBLE_EQ(UL[0], 3.5);
    EXPECT_DOUBLE_EQ(UR[0], 3.5);
}

TEST(MUSCLReconstructionTest, MultipleVariables){
    Grid1D grid(0.0, 1.0, 5);
    Field1D U(grid, 2);

    /* Variable 0: [1,2,3,4,5]
       Variable 1: [10, 20, 30, 40, 50] */

    for (std::size_t i = 0; i < U.size(); i++){
        U[i][0] = static_cast<double>(i+1);
        U[i][1] = 10.0 * static_cast<double>(i+1);
    }

    UnlimitedLimiter limiter;
    MUSCLReconstruction reconstruction(limiter);

    Vector UL(2);
    Vector UR(2);

    reconstruction.reconstruct(U, 2, UL, UR);

    EXPECT_DOUBLE_EQ(UL[0], 3.5);
    EXPECT_DOUBLE_EQ(UR[0], 3.5);

    EXPECT_DOUBLE_EQ(UL[1], 35.0);
    EXPECT_DOUBLE_EQ(UR[1], 35.0);
}

TEST(MUSCLReconstructionTest, PeriodicBoundaryWithTwoGhostCells){
    Grid1D grid(0.0, 1.0, 5);
    Field1D U(grid, 1, 2);

    /* 0  1  2   3   4   5   6   7   8
     * G  G  C0  C1  C2  C3  C4  G   G
     * C0 = 1, C1 = 2, C2 = 3, C3 = 4, C4 = 5
    */ 
    U[2][0] = 1.0;
    U[3][0] = 2.0;
    U[4][0] = 3.0;
    U[5][0] = 4.0;
    U[6][0] = 5.0;

    PeriodicBC boundary;
    boundary.apply(U, 0.0);

    /* After applying periodic BC:
     * 0   1   2   3   4   5   6   7   8
     * G   G   0   1   2   3   4   G   G
     * 4   5   1   2   3   4   5   1   2
    */

    UnlimitedLimiter limiter;
    MUSCLReconstruction reconstruction(limiter);

    Vector UL(1);
    Vector UR(1);
    
    /*Interface 6 is between C4 and the right ghost cell*/
    reconstruction.reconstruct(U, 6, UL, UR);

    /* For C4:
        left difference = 5 - 4 = 1
        
        right difference = 1 - 5 = -4
                         
        slope_C4 = 0.5*(1 + (-4))
                = -1.5
        
        Therefore, UL = 5 + 0.5(-1.5) = 4.25
        
       For right ghost cell:
        left difference = 1 - 5 = -4
        
        right difference = 2 - 1 = 1
        
        slope_G = 0.5*(-4 + 1) = -1.5
        
        Therefore UR = 1 - 0.5(-1.5) = 1.75 */
    EXPECT_DOUBLE_EQ(UL[0], 4.25);
    EXPECT_DOUBLE_EQ(UR[0], 1.75);
}

TEST(MUSCLReconstructionTest, MinModLimiterAtLocalMaximum) {
	Grid1D grid(0.0, 1.0, 5);
	Field1D U(grid, 1);
        
	/* We want to reconstruct at interface between C2 and C3
	 * interface index = 2, since interface i lies between cells i and i+1 */	
	U[0][0] = 1.0;
	U[1][0] = 2.0;
	U[2][0] = 3.0;
	U[3][0] = 2.0;
	U[4][0] = 1.0;

	MinmodLimiter limiter;
	MUSCLReconstruction reconstruction(limiter);

	Vector UL(1), UR(1);

	reconstruction.reconstruct(U, 2, UL, UR);

	/* For cell C2 = 3
	 * left difference = U[2] - U[1] = 3 - 2 = 1
	 * right difference = U[3] - U[2] = 2 - 3 = -1
	 * So minmod receives (1, -1)
	 * Since signs are different, slope_C2 = 0
	 * UL = U[2] + 0.5 * slope_C2
	 * Similarly for UR-
	 * left difference = U[3] - U[2] = -1
	 * right difference = U[4] - U[3] = -1
	 * Both have same sign. So minmod gives slope_C3 = -1
	 * UR = U[3] - 0.5 * slope_C3 = 2 + 0.5 = 2.5 */

	EXPECT_DOUBLE_EQ(UL[0], 3.0);
	EXPECT_DOUBLE_EQ(UR[0], 2.5);
}

TEST(MUSCLReconstructionTest, RequiresTwoGhostCells){
    UnlimitedLimiter limiter;
    MUSCLReconstruction reconstruction(limiter);
    std::size_t numGhostCells = reconstruction.requiredGhostCells();
    EXPECT_EQ(numGhostCells, 2);
}

/* Reconstruction Factory tests. ReconstructionFactory requires SlopeLimiter&. We will use Unlimited limiter to satisfy the dependecy */
TEST(ReconstructionFactoryTest, CreatesPiecewiseConstant){
    UnlimitedLimiter limiter;

    /* Factory should create PiecewiseConstantReconstruction when given the string piecewise_constant */
    auto reconstruction = ReconstructionFactory::create("piecewise_constant", limiter);

    /* The factory returns a unique_ptr<Reconstruction>, so verify that an object was actually created */
    ASSERT_NE(reconstruction, nullptr);

    /* Check that the oject is specifically PiecewiseConstantReconstruction */
    EXPECT_NE(dynamic_cast<PiecewiseConstantReconstruction*>(reconstruction.get()), nullptr);
}

TEST(ReconstructionFactoryTest, CreatesMUSCL){
    UnlimitedLimiter limiter;
    auto reconstruction = ReconstructionFactory::create("muscl", limiter);
    ASSERT_NE(reconstruction, nullptr);
    EXPECT_NE(dynamic_cast<MUSCLReconstruction*>(reconstruction.get()), nullptr);
}

TEST(ReconstructionFactoryTest, UnknownReconstructionThrows){
    UnlimitedLimiter limiter;
    EXPECT_THROW(ReconstructionFactory::create("unknown", limiter), std::runtime_error);
}
