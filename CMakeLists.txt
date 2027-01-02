cmake_minimum_required(VERSION 3.16)

project(Wrower VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick)
find_package(Qt6 REQUIRED COMPONENTS Location)
find_package(Qt6 REQUIRED COMPONENTS Positioning)
find_package(Qt6 REQUIRED COMPONENTS Sql)

qt_standard_project_setup(REQUIRES 6.10)

qt_add_executable(appWrower
    main.cpp
)

qt_add_qml_module(appWrower
    URI Wrower
    QML_FILES
    Main.qml
    SOURCES MapController.h
    BikeInfoDb.h BikeInfoDb.cpp
    RoutesModel.h
    MarkerClusterModel.h MarkerClusterModel.cpp
)

target_link_libraries(appWrower
    PRIVATE Qt6::Quick
    PRIVATE Qt6::Location
    PRIVATE Qt6::Positioning
    PRIVATE Qt6::Sql
)

install(TARGETS appWrower
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
