add_executable(zfpga-io-dsp-test
    main.cpp
    dsptestrunner.h dsptestrunner.cpp
    )

target_link_libraries(zfpga-io-dsp-test
    PRIVATE
    service-interfaces
    service-interface-tasks
    )

install(TARGETS zfpga-io-dsp-test
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )