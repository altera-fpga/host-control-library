if (HCL_BUILD_UDP)
    add_executable(udp_client_example_c udp_client_example.c)
    target_link_libraries(udp_client_example_c PRIVATE hcl_core)
    install(TARGETS udp_client_example_c DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()

if (HCL_BUILD_CPP)
    if (HCL_BUILD_UDP)
        add_executable(udp_client_example udp_client_example.cpp)
        target_link_libraries(udp_client_example PRIVATE hcl_core)

        add_executable(udp_server_example udp_server_example.cpp)
        target_link_libraries(udp_server_example PRIVATE hcl_core)

        install(TARGETS
            udp_client_example
            udp_server_example
            DESTINATION ${CMAKE_INSTALL_BINDIR}
        )

        if (HCL_BUILD_DRIVERS AND HCL_I2C)
            add_executable(udp_i2c_example udp_i2c_example.cpp)
            target_link_libraries(udp_i2c_example PRIVATE hcl_core hcl_altera_i2c)
            install(TARGETS udp_i2c_example DESTINATION ${CMAKE_INSTALL_BINDIR})
        endif()
    endif()

    if (HCL_BUILD_UIO)
        add_executable(uio_client_example uio_client_example.cpp)
        target_link_libraries(uio_client_example PRIVATE hcl_core)
        install(TARGETS uio_client_example DESTINATION ${CMAKE_INSTALL_BINDIR})
    endif()

    if (HCL_BUILD_HOLOLINK)
        add_executable(hololink_example hololink_example.cpp)
        target_link_libraries(hololink_example PRIVATE hcl_core hololink::core)

        install(TARGETS
            hololink_example
            DESTINATION ${CMAKE_INSTALL_BINDIR}
        )

        if (HCL_BUILD_DRIVERS AND HCL_I2C)
            add_executable(hololink_i2c_example hololink_i2c_example.cpp)
            target_link_libraries(hololink_i2c_example PRIVATE hcl_core hcl_hololink_i2c hololink::core)
            install(TARGETS hololink_i2c_example DESTINATION ${CMAKE_INSTALL_BINDIR})
        endif()
    endif()
endif()

if (HCL_BUILD_PYTHON)
    if (HCL_BUILD_UDP)
        install(FILES
            python_udp_client_example.py
            DESTINATION ${CMAKE_INSTALL_DATADIR}/altera_host_control/examples
        )

        if (HCL_BUILD_DRIVERS AND HCL_I2C)
            install(FILES
                python_udp_i2c_example.py
                DESTINATION ${CMAKE_INSTALL_DATADIR}/altera_host_control/examples
            )
        endif()
    endif()
endif()