add_executable(mt310s2-hotplug-device-detect
    main.cpp
    )

target_link_libraries(mt310s2-hotplug-device-detect
    PUBLIC
    mt310s2d-lib
    Zera::zenux-device-info
    )

install(TARGETS mt310s2-hotplug-device-detect
    EXPORT mt310s2dExport
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
