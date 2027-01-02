#include "numerics/boundary/TransmissiveBC.h"
#include "core/Field1D.h"
#include "core/Grid1D.h"
#include <gtest/gtest.h>

TEST(TransmissiveBCTest, CopiesFirstPhysicalCellToLeftGhostCell){
    Grid1D grid(0.0, 1.0, 5);
    Field1D u(grid, 1, 1);

    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
        const std::size_t j = u.physicalIndex(i);
        u[j][0] = static_cast<double>(i+1);
    }

    TransmissiveBC bc;
    bc.apply(u, 0.0);

    /* Verify physical cells remain unchanged */
    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
        const std::size_t j = u.physicalIndex(i);
        EXPECT_DOUBLE_EQ(u[j][0], static_cast<double>(i+1));
    }

    /* Check that BC is applied */
    EXPECT_DOUBLE_EQ(u[0][0], 1.0);
}

TEST(TransmissiveBCTest, CopiesFirstPhysicalCellToLeftGhostCells){
    Grid1D grid(0.0, 1.0, 5);
    Field1D u(grid, 1, 2);

    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
        const std::size_t j = u.physicalIndex(i);
        u[j][0] = static_cast<double>(i+1.5);
    }

    TransmissiveBC bc;
    bc.apply(u, 0.0);

    /* Verify physical cells remain unchanged */
    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
        const std::size_t j = u.physicalIndex(i);
        EXPECT_DOUBLE_EQ(u[j][0], static_cast<double>(i+1.5));
    }

    /* Check that BC is applied */
    for (std::size_t i = 0; i < 2; ++i) {
        EXPECT_DOUBLE_EQ(u[i][0], 1.5);
    }    
}

TEST(TransmissiveBCTest, CopiesLastPhysicalCellToRightGhostCell){
    Grid1D grid(0.0, 1.0, 5);
    Field1D u(grid, 1, 1);

    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
        const std::size_t j = u.physicalIndex(i);
        u[j][0] = static_cast<double>(i+1);
    }

    TransmissiveBC bc;
    bc.apply(u, 0.0);

    /* Verify physical cells remain unchanged */
    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
        const std::size_t j = u.physicalIndex(i);
        EXPECT_DOUBLE_EQ(u[j][0], static_cast<double>(i+1));
    }

    /* Check that BC is applied */
    EXPECT_DOUBLE_EQ(u[u.numGhostCells() + u.numPhysicalCells() - 1][0], 5.0);
}

TEST(TransmissiveBCTest, CopiesLastPhysicalCellToRightGhostCells){
    Grid1D grid(0.0, 1.0, 5);
    Field1D u(grid, 1, 2);

    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
        const std::size_t j = u.physicalIndex(i);
        u[j][0] = static_cast<double>(i+1.5);
    }

    TransmissiveBC bc;
    bc.apply(u, 0.0);

    /* Verify physical cells remain unchanged */
    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
        const std::size_t j = u.physicalIndex(i);
        EXPECT_DOUBLE_EQ(u[j][0], static_cast<double>(i+1.5));
    }

    /* Check that BC is applied */
    for (std::size_t i = 0; i < 2; ++i) {
        EXPECT_DOUBLE_EQ(u[i + u.numPhysicalCells() + u.numGhostCells() - 1][0], 5.5);
    }    
}

TEST(TransmissiveBCTest, NoGhostCells) {
    Grid1D grid(0.0, 1.0, 5);
    Field1D u(grid, 1, 0);

    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
        const std::size_t j = u.physicalIndex(i);
        u[j][0] = static_cast<double>(i+1.5);
    }

    TransmissiveBC bc;
    bc.apply(u, 0.0);

    /* Verify physical cells remain unchanged */
    for (std::size_t i = 0; i < u.numPhysicalCells(); ++i){
        const std::size_t j = u.physicalIndex(i);
        EXPECT_DOUBLE_EQ(u[j][0], static_cast<double>(i+1.5));
    }
}

TEST(TransmissiveBCTest, CopiesAllConservativeVariables) {
    Grid1D grid(0.0, 1.0, 11);
    Field1D field(grid, 3, 1);

    Vector U = {1.5, 2.33, 5.2};

    for (std::size_t i = 0; i < field.numPhysicalCells(); ++i){
        const std::size_t j = field.physicalIndex(i);
        field[j] = U;
    }

    TransmissiveBC bc;
    bc.apply(field, 0.0);

    /* Verify physical cells remain unchanged */
    for (std::size_t i = 0; i < field.numPhysicalCells(); ++i){
        const std::size_t j = field.physicalIndex(i);
        for (std::size_t k = 0; k < field.numVariables(); ++k){
            EXPECT_DOUBLE_EQ(field[j][k], U[k]);
        }        
    }

    /* Verify BC is applied */
    for (std::size_t k = 0; k < field.numVariables(); ++k){
        EXPECT_DOUBLE_EQ(field[0][k], U[k]);
        EXPECT_DOUBLE_EQ(field[field.numGhostCells() + field.numPhysicalCells()][k], U[k]);
    }    
}
