#include "physics/initial_conditions/InitialConditions.h"
#include "core/Field1D.h"
#include "core/Grid1D.h"
#include <gtest/gtest.h>
#include <numbers>


TEST(InitialConditionsTest, GaussianInitialConditionPreservesGhostCells){
    Grid1D grid(0.0, 1.0, 5);
    /* Field with 1 variable and 2 ghost cells per side */
    Field1D field(grid, 1, 2);

    constexpr double sentinel = -999.0;
    field.fill(sentinel);

    constexpr double center = 0.5;
    constexpr double sigma = 0.1;

    InitialConditions::gaussian(field, center, sigma);

    /* Verify physical cells against analytical Gaussian */
    for (std::size_t i = 0; i < field.numPhysicalCells(); ++i){
        const std::size_t j = field.physicalIndex(i);
        const double x = grid.x(i);

        const double exponent = -((x - center) * (x - center)) / (2.0 * sigma * sigma);

        const double expected = std::exp(exponent);

        EXPECT_NEAR(field[j][0], expected, 1e-12);
    }

    /* Verify that all left and right ghost cells remain untouched */
    for (std::size_t i = 0; i < field.numGhostCells(); ++i) {
        EXPECT_DOUBLE_EQ(field[i][0], sentinel);
        const std::size_t rightGhostIndex = field.numGhostCells() + field.numPhysicalCells() + i;
        EXPECT_DOUBLE_EQ(field[rightGhostIndex][0], sentinel);
    }
}

TEST(InitialConditionsTest, SquarePulseInitialConditionPreservesGhostCells){
    Grid1D grid(0.0, 1.0, 5);
    /* Field with 1 variable and 2 ghost cells per side */
    Field1D field(grid, 1, 2);

    constexpr double sentinel = -999.0;
    field.fill(sentinel);

    constexpr double x_start = 0.2;
    constexpr double x_end   = 0.6;
    constexpr double value   = 5;

    InitialConditions::squarePulse(field, x_start, x_end, value);

    /* Verify physical cells */
    for (std::size_t i = 0; i < field.numPhysicalCells(); ++i){
        const std::size_t j = field.physicalIndex(i);
        const double x = grid.x(i);

        const double expected = (x >= x_start && x <= x_end) ? value : 0.0;

        EXPECT_DOUBLE_EQ(field[j][0], expected);
    }

    /* Verify that all left and right ghost cells remain untouched */
    for (std::size_t i = 0; i < field.numGhostCells(); ++i) {
        EXPECT_DOUBLE_EQ(field[i][0], sentinel);
        const std::size_t rightGhostIndex = field.numGhostCells() + field.numPhysicalCells() + i;
        EXPECT_DOUBLE_EQ(field[rightGhostIndex][0], sentinel);
    }
}

TEST(InitialConditionsTest, SineWaveInitialConditionPreservesGhostCells){
    Grid1D grid(0.0, 1.0, 5);
    /* Field with 1 variable and 2 ghost cells per side */
    Field1D field(grid, 1, 2);

    constexpr double sentinel = -999.0;
    field.fill(sentinel);    

    InitialConditions::sinewave(field);

    /* Verify physical cells */
    for (std::size_t i = 0; i < field.numPhysicalCells(); ++i){
        const std::size_t j = field.physicalIndex(i);
        const double x = grid.x(i);

        const double expected = std::sin(4.0 * std::numbers::pi * x);

        EXPECT_NEAR(field[j][0], expected, 1e-12);
    }

    /* Verify that all left and right ghost cells remain untouched */
    for (std::size_t i = 0; i < field.numGhostCells(); ++i) {
        EXPECT_DOUBLE_EQ(field[i][0], sentinel);
        const std::size_t rightGhostIndex = field.numGhostCells() + field.numPhysicalCells() + i;
        EXPECT_DOUBLE_EQ(field[rightGhostIndex][0], sentinel);
    }
}

TEST(InitialConditionsTest, SodShockTubeInitialConditionsPreservesGhostCells){
    Grid1D grid(0.0, 1.0, 5);

    /* Field with 3 conserved variables and 2 ghost cells per side */
    Field1D field(grid, 3, 2);

    constexpr double sentinel = -999.0;
    field.fill(sentinel);

    constexpr double x_discontinuity = 0.4;
    constexpr double gamma           = 1.4;

    InitialConditions::sodShockTube(field, x_discontinuity, gamma);

    /* Expected conserved states */
    const Vector leftState{1.0, 0.0, 1.0/(gamma - 1.0)};
    const Vector rightState{0.125, 0.0, 0.1/(gamma - 1.0)};

    /* Verify physical cells */
    for (std::size_t i = 0; i < field.numPhysicalCells(); ++i){
        const std::size_t j = field.physicalIndex(i);
        const double x = grid.x(i);

        const Vector& expected = (x < x_discontinuity) ? leftState : rightState;

        for (std::size_t k = 0; k < field.numVariables(); ++k){
            EXPECT_NEAR(field[j][k], expected[k], 1e-12);
        }
    }

    /* Verify that ghost cells remain untouched */
    for (std::size_t i = 0; i < field.numGhostCells(); ++i){
        const std::size_t rightGhostIndex = field.numGhostCells() + field.numPhysicalCells() + i;

        for (std::size_t k = 0; k < field.numVariables(); ++k){
            EXPECT_DOUBLE_EQ(field[i][k], sentinel);
            EXPECT_DOUBLE_EQ(field[rightGhostIndex][k], sentinel);
        }
    }
}