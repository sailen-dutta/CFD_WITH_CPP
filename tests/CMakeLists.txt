add_executable(test_error_analysis
    test_error_analysis.cpp
)

target_link_libraries(test_error_analysis
    PRIVATE
        core
        analysis
        GTest::gtest_main
)

gtest_discover_tests(test_error_analysis)

add_executable(test_field1d
    test_field1d.cpp
)

target_link_libraries(test_field1d
    PRIVATE
        core
        GTest::gtest_main
)

gtest_discover_tests(test_field1d)

add_executable(test_grid1d
    test_grid1d.cpp
)

target_link_libraries(test_grid1d
    PRIVATE
        core
        GTest::gtest_main
)

gtest_discover_tests(test_grid1d)

add_executable(test_initial_conditions
            test_initial_conditions.cpp
)

target_link_libraries(test_initial_conditions
    PRIVATE
        core
        initial_conditions
        GTest::gtest_main
)

gtest_discover_tests(test_initial_conditions)

add_executable(test_upwind_scheme
    test_upwind_scheme.cpp
)

target_link_libraries(test_upwind_scheme
    PRIVATE
        core
        advection
        GTest::gtest_main
)

gtest_discover_tests(test_upwind_scheme)

add_executable(test_vector
    test_vector.cpp
)

target_link_libraries(test_vector
    PRIVATE
        core
        GTest::gtest_main
)

gtest_discover_tests(test_vector)

add_executable(test_burgers_equation
    test_burgers_equation.cpp)

target_link_libraries(test_burgers_equation
    PRIVATE
        equations
        GTest::gtest_main
)

gtest_discover_tests(test_burgers_equation)

add_executable(test_rusanov_flux
    test_rusanov_flux.cpp)

target_link_libraries(test_rusanov_flux
    PRIVATE
        flux
        GTest::gtest_main
)

gtest_discover_tests(test_rusanov_flux)

add_executable(test_reconstruction
    test_reconstruction.cpp)

target_link_libraries(test_reconstruction
    PRIVATE
    	boundaryconditions
        reconstruction
        GTest::gtest_main
)

add_executable(test_flux_factory
    test_flux_factory.cpp)

target_link_libraries(test_flux_factory
    PRIVATE
        flux
        GTest::gtest_main
)

gtest_discover_tests(test_flux_factory)

gtest_discover_tests(test_reconstruction)

add_executable(test_limiters
    test_limiters.cpp)

target_link_libraries(test_limiters
    PRIVATE
        limiter
        GTest::gtest_main
)

gtest_discover_tests(test_limiters)

add_executable(test_finitevolume_spatial_operator
    test_finitevolume_spatial_operator.cpp)

target_link_libraries(test_finitevolume_spatial_operator
    PRIVATE
        spatial
        flux
        reconstruction
        limiter
	boundaryconditions
        GTest::gtest_main
)

gtest_discover_tests(test_finitevolume_spatial_operator)

add_executable(test_forward_euler
    test_forward_euler.cpp)

target_link_libraries(test_forward_euler
    PRIVATE
        spatial
        time
        GTest::gtest_main
)

gtest_discover_tests(test_forward_euler)

add_executable(test_rk2
    test_rk2.cpp)

target_link_libraries(test_rk2
    PRIVATE
        spatial
        time
        GTest::gtest_main
)

gtest_discover_tests(test_rk2)

add_executable(test_ssprk3
    test_ssprk3.cpp)

target_link_libraries(test_ssprk3
    PRIVATE
        spatial
        time
        GTest::gtest_main
)

gtest_discover_tests(test_ssprk3)

add_executable(test_time_integrator_factory
    test_time_integrator_factory.cpp)

target_link_libraries(test_time_integrator_factory
    PRIVATE
        spatial
        time
        GTest::gtest_main
)

gtest_discover_tests(test_time_integrator_factory)


add_executable(test_euler
    test_euler.cpp)

target_link_libraries(test_euler
	PRIVATE
		spatial
		time
		equations
        flux
        boundaryconditions
        reconstruction
		initial_conditions
		GTest::gtest_main
)

gtest_discover_tests(test_euler)


add_executable(test_periodic_bc
    test_periodic_bc.cpp)

target_link_libraries(test_periodic_bc
	PRIVATE
		boundaryconditions
		GTest::gtest_main
)

gtest_discover_tests(test_periodic_bc)

add_executable(test_transmissive_bc
    test_transmissive_bc.cpp)

target_link_libraries(test_transmissive_bc
	PRIVATE
		boundaryconditions
		GTest::gtest_main
)

gtest_discover_tests(test_transmissive_bc)

add_executable(test_config_reader
    test_config_reader.cpp
)

target_link_libraries(test_config_reader
    PRIVATE
        config
        GTest::gtest_main
)

target_compile_definitions(test_config_reader
    PRIVATE
        TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/test_data"
)

gtest_discover_tests(test_config_reader)