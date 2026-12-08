add_library(hcl_pca954x_i2c_mux
    src/pca954x_i2c_mux.c
)

if(HCL_BUILD_CPP)
    target_sources(hcl_pca954x_i2c_mux PRIVATE src/pca954x_i2c_mux.cpp)
endif()

if(HCL_BUILD_PYTHON)
    hcl_add_python_extension(
        TARGET _pca954x_i2c_mux
        SOURCES src/pca954x_i2c_mux_pybind.cpp
        OUTPUT_NAME "pca954x_i2c_mux"
        PACKAGE_DIR "${CMAKE_BINARY_DIR}/python/altera_host_control"
        LINK_LIBRARIES hcl_core hcl_pca954x_i2c_mux
        INCLUDE_DIRS
            ${CMAKE_SOURCE_DIR}/include
            ${CMAKE_SOURCE_DIR}/interfaces/include
            ${CMAKE_CURRENT_SOURCE_DIR}/include
    )
endif()

add_library(hcl::drivers::pca954x_i2c_mux ALIAS hcl_pca954x_i2c_mux)

target_include_directories(hcl_pca954x_i2c_mux
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/interfaces/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(hcl_pca954x_i2c_mux
    PUBLIC hcl_core
)

target_compile_features(hcl_pca954x_i2c_mux PUBLIC cxx_std_20)

target_compile_options(hcl_pca954x_i2c_mux
    PRIVATE
        $<$<CXX_COMPILER_ID:MSVC>:/W4 /permissive->
        $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic>
)

install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/include/hcl/drivers/
    DESTINATION include/hcl/drivers
)

install(TARGETS hcl_pca954x_i2c_mux
    EXPORT hclTargets
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
