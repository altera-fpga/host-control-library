include("${HCL_CMAKE_MODULE_DIR}/hclPython.cmake")

add_subdirectory(altera_i2c)
add_subdirectory(pca954x_i2c_mux)

if(HCL_BUILD_HOLOLINK)
    add_subdirectory(hololink_i2c)
endif()
