function(SETUP_TESTS_MODULE_TASKS)
    SETUP_TESTS(${ARGN})
    foreach(_testname ${ARGN})
        target_link_libraries(${_testname}
            PUBLIC
            service-interface-tasks
            zenuxservicecommon-testlib
            service-interfaces-testlib
            Zera::tasks-base-testlib
            Zera::scpi-testlib
            Zera::vf-tcp-mock-networklib
            )
    endforeach()
endfunction()

add_subdirectory(dsp-server)
add_subdirectory(pcb-server)
add_subdirectory(sec-server)

