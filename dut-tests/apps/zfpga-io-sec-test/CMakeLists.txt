add_executable(zfpga-io-sec-test
    main.cpp
    sectestrunner.h sectestrunner.cpp
    )

target_link_libraries(zfpga-io-sec-test
    PRIVATE
    sec1000d-lib
    service-interfaces
    service-interface-tasks
)

install(TARGETS zfpga-io-sec-test
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
