#include "numerics/time/ForwardEuler.h"
#include "numerics/boundary/BoundaryCondition.h"
#include "numerics/spatial/SpatialOperator.h"
#include "core/Grid1D.h"
#include "core/Field1D.h"
#include "core/Vector.h"
#include <gtest/gtest.h>

class ConstantRHSOperator : public SpatialOperator {
    public:
        explicit ConstantRHSOperator(const Vector &rhs) : rhs_(rhs) {}
        void computeRHS(const Field1D& u, Field1D& rhs) const override {
            ASSERT_EQ(rhs.numVariables(), rhs_.size());
            for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
                const std::size_t j = u.physicalIndex(i);
                rhs[j] = rhs_;
            }
        }
    private:
        Vector rhs_;
};

/* This class serves three purposes:
   1. Records the time supplied to apply()
   2. Records how many times the boundary condition is applied.
   3. Assigns recognizable values to ghost cells
*/
class TestBoundaryCondition : public BoundaryCondition {
    public:
        void apply(Field1D& field, double time) const override {
            appliedTime = time;
            ++applyCount;
            /* Set identifiable values in ghost cells */
            if (field.numGhostCells() > 0) {
                field[0].fill(10.0);
                field[field.size() - 1].fill(-10.0);
            }
        }

        mutable double appliedTime = 0.0;
        mutable std::size_t applyCount = 0;
};

TEST(ForwardEulerTest, UpdatesStateUsingRHS){
    Grid1D grid(0.0, 1.0, 3);
    Field1D u(grid, 1, 1);
    TestBoundaryCondition bc;

    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
        const std::size_t j = u.physicalIndex(i);
        u[j][0] = 1.0;
    }

    Vector rhs_value(1);
    rhs_value[0] = 2.0;

    ConstantRHSOperator op(rhs_value);
    ForwardEuler integrator;

    const double dt = 0.1;
    const double time = 0.5;

    integrator.advance(u, op, bc, time, dt);

    /* Forward Euler:
       U^(n+1) = U^n + dt * RHS
               = 1.0 + 0.1 * 2.0
               = 1.2
    */
    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
        const std::size_t j = u.physicalIndex(i);
        EXPECT_DOUBLE_EQ(u[j][0], 1.2);
    }
    
    EXPECT_DOUBLE_EQ(bc.appliedTime, time);
    EXPECT_EQ(bc.applyCount, 1);
}

TEST(ForwardEulerTest, DoesNotUpdateGhostCells){
    Grid1D grid(0.0, 1.0, 3);
    Field1D u(grid, 1, 1);
    TestBoundaryCondition bc;

    /* Initialize physical cells */
    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
        const std::size_t j = u.physicalIndex(i);
        u[j][0] = 1.0;
    }

    Vector rhs_value(1);
    rhs_value[0] = 2;

    ConstantRHSOperator op(rhs_value);
    ForwardEuler integrator;

    const double time = 0.5;
    const double dt = 0.1;

    integrator.advance(u, op, bc, time, dt);

    /* Ghost cells should retain the values assigned by TestBoundaryCondition */
    EXPECT_DOUBLE_EQ(u[0][0], 10.0);
    EXPECT_DOUBLE_EQ(u[u.size() - 1][0], -10.0);

    /* Physical cells should be updated by Forward Euler */
    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
        const std::size_t j = u.physicalIndex(i);
        EXPECT_DOUBLE_EQ(u[j][0], 1.2);
    }
}

TEST(ForwardEulerTest, ZeroRHSLeavesStateUnchanged){
    Grid1D grid(0.0, 1.0, 3);
    Field1D u(grid, 1, 1);
    TestBoundaryCondition bc;

    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
        const std::size_t j = u.physicalIndex(i);
        u[j][0] = static_cast<double>(i+1);
    }

    Field1D original = u;
    Vector rhs_value(1);
    rhs_value[0] = 0.0;

    ConstantRHSOperator op(rhs_value);
    ForwardEuler integrator;

    const double dt = 0.1;
    const double time = 0.5;
    integrator.advance(u, op, bc, time, dt);

    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
        const std::size_t j = u.physicalIndex(i);
        EXPECT_DOUBLE_EQ(u[j][0], original[j][0]);
    }
}

TEST(ForwardEulerTest, UpdatesAllValues){
    Grid1D grid(0.0, 1.0, 2);
    Field1D u(grid, 3, 1);
    TestBoundaryCondition bc;

    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
        const std::size_t j = u.physicalIndex(i);
        u[j][0] = 1.0;
        u[j][1] = 2.0;
        u[j][2] = 3.0;
    }

    Vector rhs_value(3);
    rhs_value[0] = 10.0;
    rhs_value[1] = -2.0;
    rhs_value[2] = 0.5;

    ConstantRHSOperator op(rhs_value);
    ForwardEuler integrator;

    const double time = 0.5;
    const double dt = 0.1;

    integrator.advance(u, op, bc, time, dt);

    /* Every conserved variable must be updated 
       U0 = 1 + 0.1*10 = 2.0
       U1 = 2 + 0.1*(-2) = 1.8
       U2 = 3 + 0.1*0.5 = 3.05 */
    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
        const std::size_t j = u.physicalIndex(i);
        EXPECT_DOUBLE_EQ(u[j][0], 2.0);
        EXPECT_DOUBLE_EQ(u[j][1], 1.8);
        EXPECT_DOUBLE_EQ(u[j][2], 3.05);
    }
}