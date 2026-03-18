project(topbar-settings)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++14")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fPIC")

find_package(Qt5 COMPONENTS Core Gui Widgets REQUIRED)
find_package(DtkWidget REQUIRED)

set(TOPBARSETTINGS_SOURCES
main.cpp
settings.qrc
)

add_executable(deepin-topbar-settings ${TOPBARSETTINGS_SOURCES})

target_include_directories(deepin-topbar-settings PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../frame
)

target_link_libraries(deepin-topbar-settings
    Qt5::Core
    Qt5::Gui
    Qt5::Widgets
    Dtk::Widget
    Dtk::Core
)

install(TARGETS deepin-topbar-settings DESTINATION /usr/bin)
