file(GLOB HEADER
    *.h
    dsp-server/*.h
    pcb-server/*.h
    pcb-server/channels/*.h
    pcb-server/emob/*.h
    pcb-server/generator/*.h
    pcb-server/ranges/*.h
    pcb-server/sec/*.h
    )
file(GLOB SOURCES
    *.cpp
    dsp-server/*.cpp
    pcb-server/*.cpp
    pcb-server/channels/*.cpp
    pcb-server/emob/*.cpp
    pcb-server/generator/*.cpp
    pcb-server/ranges/*.cpp
    pcb-server/sec/*.cpp
    )

add_library(service-interface-tasks SHARED
    ${HEADER}
    ${SOURCES}
    )

target_link_libraries(service-interface-tasks
    PUBLIC
    Zera::zera-tasks-base
    PRIVATE
    service-interfaces
    )

target_include_directories(service-interface-tasks
    PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/dsp-server>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/pcb-server>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/pcb-server/channels>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/pcb-server/emob>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/pcb-server/generator>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/pcb-server/ranges>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/pcb-server/sec>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/zenux-service-interface-tasks/service-interface-tasks>
    )

set_target_properties(service-interface-tasks PROPERTIES VERSION ${PROJECT_VERSION})
set_target_properties(service-interface-tasks PROPERTIES SOVERSION ${PROJECT_VERSION_MAJOR})

generate_export_header(service-interface-tasks)
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/service-interface-tasks_export.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/zenux-service-interface-tasks/service-interface-tasks
    )

export(TARGETS service-interface-tasks NAMESPACE Zera:: FILE ZenuxServicesTargets.cmake)
install(TARGETS service-interface-tasks
    EXPORT ZenuxServicesExport
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    )

install(
    FILES ${HEADER}
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/zenux-service-interface-tasks/service-interface-tasks
    )
