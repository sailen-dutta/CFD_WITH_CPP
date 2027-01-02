#include "io/config/ConfigReader.h"
#include <gtest/gtest.h>

TEST(ConfigReaderTest, ReadsSodShockTubeConfiguration) {
    const SimulationConfig cfg = ConfigReader::read(std::string(TEST_DATA_DIR) + "/sod_shock_tube.json");

    /* Mesh */
    EXPECT_DOUBLE_EQ(cfg.x0, 0.0);
    EXPECT_DOUBLE_EQ(cfg.x1, 1.0);
    EXPECT_EQ(cfg.nx, 201);

    /* Simulation configuration */
    EXPECT_DOUBLE_EQ(cfg.t_final, 0.2);
    EXPECT_DOUBLE_EQ(cfg.cfl, 0.5);

    /* Physical configuration */
    EXPECT_EQ(cfg.equation, "euler");
    EXPECT_EQ(cfg.physics.gamma, 1.4);

    /* Initial Condition */
    EXPECT_EQ(cfg.initial_condition, "sod_shock_tube");
    EXPECT_DOUBLE_EQ(cfg.sod_shock_tube.x_discontinuity, 0.5);

    /* Numerical methods */
    EXPECT_EQ(cfg.flux, "rusanov");
    EXPECT_EQ(cfg.reconstruction, "piecewise_constant");
    EXPECT_EQ(cfg.limiter, "unlimited");
    EXPECT_EQ(cfg.spatial_operator, "finite_volume");
    EXPECT_EQ(cfg.time_integrator, "ssprk3");  

    /* BC */
    EXPECT_EQ(cfg.boundary_condition, "transmissive");

    /* Output config */
    EXPECT_EQ(cfg.output_format, "tecplot");
    EXPECT_EQ(cfg.output_frequency, 10);
    EXPECT_EQ(cfg.output_directory, "results/sod_shock_tube");
}

TEST(ConfigReaderTest, ReadsDefaultGammaWhenNotSpecified){
    SimulationConfig cfg = ConfigReader::read(std::string(TEST_DATA_DIR)+ "/burgers.json");

    /* Mesh */
    EXPECT_DOUBLE_EQ(cfg.x0, 0.0);
    EXPECT_DOUBLE_EQ(cfg.x1, 1.0);
    EXPECT_EQ(cfg.nx, 501);

    /* Simulation configuration */
    EXPECT_DOUBLE_EQ(cfg.t_final, 0.2);
    EXPECT_DOUBLE_EQ(cfg.cfl, 0.5);

    /* Physical configuration */
    EXPECT_EQ(cfg.equation, "burgers");
    EXPECT_EQ(cfg.physics.gamma, 1.4);

    /* Initial Condition */
    EXPECT_EQ(cfg.initial_condition, "sinewave");
    EXPECT_DOUBLE_EQ(cfg.gaussian.center, 0.5);
    EXPECT_DOUBLE_EQ(cfg.gaussian.sigma, 0.08);
    EXPECT_DOUBLE_EQ(cfg.square_pulse.x_start, 0.25);
    EXPECT_DOUBLE_EQ(cfg.square_pulse.x_end, 0.5);
    EXPECT_DOUBLE_EQ(cfg.square_pulse.value, 1.0);

    /* Numerical methods */
    EXPECT_EQ(cfg.flux, "rusanov");
    EXPECT_EQ(cfg.reconstruction, "muscl");
    EXPECT_EQ(cfg.limiter, "vanleer");
    EXPECT_EQ(cfg.spatial_operator, "finite_volume");
    EXPECT_EQ(cfg.time_integrator, "ssprk3");  

    /* BC */

    /* Output config */
    EXPECT_EQ(cfg.output_format, "tecplot");
    EXPECT_EQ(cfg.output_frequency, 5);
    EXPECT_EQ(cfg.output_directory, "output");
}

TEST(ConfigReaderTest, ThrowsWhenConfigFileDoesNotExist){
    EXPECT_THROW(ConfigReader::read("nonexistent_file.json"), std::runtime_error);
}