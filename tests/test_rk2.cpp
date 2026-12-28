#include "numerics/time/RK2.h"
#include "numerics/boundary/BoundaryCondition.h"
#include "numerics/spatial/SpatialOperator.h"
#include "core/Field1D.h"
#include "core/Grid1D.h"
#include "core/Vector.h"
#include <gtest/gtest.h>

/*
 * Test implementation of SpatialOperator that returns a constant RHS.
 *
 * For every physical cell, the RHS is set to the same supplied Vector,
 * independent of the current solution.
 *
 * This operator is used to verify the basic time-integration update
 * without introducing any spatial dependence.
 */
class ConstantRHSOperator : public SpatialOperator {
    public:
        explicit ConstantRHSOperator(const Vector& rhs) : rhs_(rhs) {}
        void computeRHS(const Field1D& u, Field1D& rhs) const override{
            ASSERT_EQ(rhs.numVariables(), rhs_.size());
            for (std::size_t i = 0; i < u.numPhysicalCells(); ++i) {
                const std::size_t j = u.physicalIndex(i);
                rhs[j] = rhs_;
            }
        }
    private:
        Vector rhs_;
};

/*
 * Test implementation of SpatialOperator representing:
 *
 *                  dU/dt = U
 *
 * The RHS at each physical cell is equal to the current solution
 * at that cell.
 *
 * This operator is useful for testing the intermediate-stage
 * calculation in RK2 because the RHS changes when the solution
 * changes between stages.
 */
class IdentityOperator : public SpatialOperator {
    public:
        void computeRHS(const Field1D& u, Field1D& rhs) const override {
            for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
                const std::size_t j = u.physicalIndex(i);
                rhs[j] = u[j];
            }
        }
};

/*
 * Test implementation of BoundaryCondition used to verify
 * boundary-condition handling in time integrators.
 *
 * Responsibilities:
 * 1. Records the physical time at which apply() is invoked.
 * 2. Allows tests to verify the number and timing of BC applications.
 * 3. Assigns recognizable values to the left and right ghost cells
 *    so that tests can verify ghost-cell handling.
 *
 * This class is intended only for unit testing and does not represent
 * a physical boundary condition.
 */
class TestBoundaryCondition : public BoundaryCondition {
    public:
        void apply(Field1D& field, double time) const override {
            appliedTimes.push_back(time);

            if (field.numGhostCells() > 0) {
                field[0].fill(10.0);
                field[field.size() - 1].fill(-10.0);
            }
        }
    
        mutable std::vector<double> appliedTimes;
};

TEST(RK2Test, UpdatesUsingConstantRHS){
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
    RK2 integrator;

    const double time = 0.5;
    const double dt = 0.1;

    integrator.advance(u, op, bc, time, dt);

    /* Constant RHS:    
     u_new = u_old + dt * RHS
           = 1.0 + 0.1 * 2.0 = 1.2 */
    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
        const std::size_t j = u.physicalIndex(i);
        EXPECT_DOUBLE_EQ(u[j][0], 1.2);
    }

    ASSERT_EQ(bc.appliedTimes.size(), 2);
    EXPECT_DOUBLE_EQ(bc.appliedTimes[0], time);
    EXPECT_DOUBLE_EQ(bc.appliedTimes[1], time + dt);
}

TEST(RK2Test, ZeroRHSLeavesStateUnchanged){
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
    RK2 integrator;
    const double time = 0.5;
    const double dt = 0.1;

    integrator.advance(u, op, bc, time, dt);

    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
        const std::size_t j = u.physicalIndex(i);
        EXPECT_DOUBLE_EQ(u[j][0], original[j][0]);
    }

    ASSERT_EQ(bc.appliedTimes.size(), 2);
    EXPECT_DOUBLE_EQ(bc.appliedTimes[0], time);
    EXPECT_DOUBLE_EQ(bc.appliedTimes[1], time + dt);
}

/*
 * Verifies that RK2 correctly updates every component of a
 * multi-variable solution vector for a constant RHS.
 */
TEST(RK2Test, UpdatesAllVariables){
    Grid1D grid(0.0, 1.0, 3);
    Field1D u(grid, 3, 1);
    TestBoundaryCondition bc;

    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
        const std::size_t j = u.physicalIndex(i);
        u[j][0] = 1.0;
        u[j][1] = 2.0;
        u[j][2] = 3.0;
    }

    Vector rhs_value = {10.0, -2.0, 0.5};

    ConstantRHSOperator op(rhs_value);
    RK2 integrator;

    const double time = 0.5;
    const double dt = 0.1;

    integrator.advance(u, op, bc, time, dt);

    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
        const std::size_t j = u.physicalIndex(i);
        EXPECT_DOUBLE_EQ(u[j][0], 2.0);
        EXPECT_DOUBLE_EQ(u[j][1], 1.8);
        EXPECT_DOUBLE_EQ(u[j][2], 3.05);
    }

    ASSERT_EQ(bc.appliedTimes.size(), 2);
    EXPECT_DOUBLE_EQ(bc.appliedTimes[0], time);
    EXPECT_DOUBLE_EQ(bc.appliedTimes[1], time + dt);
}

TEST(RK2Test, PerformsSecondStageOperation){
    Grid1D grid(0.0, 1.0, 2);
    Field1D u(grid, 1, 1);
    TestBoundaryCondition bc;

    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
        const std::size_t j = u.physicalIndex(i);
        u[j][0] = 1.0;
    }

    IdentityOperator op;
    RK2 integrator;

    const double time = 0.5;
    const double dt = 0.1;

    integrator.advance(u, op, bc, time, dt);

    /* du/dt = u    
     k1 = 1.0
     u1 = 1.0 + 0.1 * 1.0 = 1.1
     k2 = 1.1
    
     u_new = 1.0 + 0.5 * 0.1 * (1.0 + 1.1)
           = 1.105
    */
    EXPECT_DOUBLE_EQ(u[1][0], 1.105);
    EXPECT_DOUBLE_EQ(u[2][0], 1.105);

    ASSERT_EQ(bc.appliedTimes.size(), 2);
    EXPECT_DOUBLE_EQ(bc.appliedTimes[0], time);
    EXPECT_DOUBLE_EQ(bc.appliedTimes[1], time + dt);
}

TEST(RK2Test, DoesNotUpdateGhostCells){
    Grid1D grid(0.0, 1.0, 3);
    Field1D u(grid, 1, 1);
    TestBoundaryCondition bc;

    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
        const std::size_t j = u.physicalIndex(i);
        u[j][0] = 1.0;
    }

    Vector rhs_value(1);
    rhs_value[0] = 2;

    ConstantRHSOperator op(rhs_value);
    RK2 integrator;

    const double time = 0.5;
    const double dt = 0.1;

    integrator.advance(u, op, bc, time, dt);

    // Verify that ghost cells retain the values assigned by the BC.
    EXPECT_DOUBLE_EQ(u[0][0], 10.0);
    EXPECT_DOUBLE_EQ(u[u.size() - 1][0], -10.0);

    // Verify that physical cells are updated correctly.
    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i) {
        const std::size_t j = u.physicalIndex(i);
        EXPECT_DOUBLE_EQ(u[j][0], 1.2);
    }

    // Verify both boundary-condition applications.
    ASSERT_EQ(bc.appliedTimes.size(), 2);
    EXPECT_DOUBLE_EQ(bc.appliedTimes[0], time);
    EXPECT_DOUBLE_EQ(bc.appliedTimes[1], time + dt);
}