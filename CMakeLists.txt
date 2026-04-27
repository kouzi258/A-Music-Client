cmake_minimum_required(VERSION 3.16)

project(QQMusicClient LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC OFF)

# This client currently depends on Qt5 APIs such as QMediaPlaylist.
# Force Qt5 to avoid accidentally configuring against Qt6.
find_package(Qt5 REQUIRED COMPONENTS Core Gui Widgets Multimedia Sql WebSockets)

set(QQMUSIC_SOURCES
    btform.cpp
    commonpage.cpp
    listitembox.cpp
    lrcpage.cpp
    main.cpp
    music.cpp
    musiclist.cpp
    musicslider.cpp
    qqmusic.cpp
    recbox.cpp
    recboxitem.cpp
    wsclient.cpp
    volumetool.cpp
)

set(QQMUSIC_HEADERS
    btform.h
    commonpage.h
    listitembox.h
    lrcpage.h
    music.h
    musiclist.h
    musicslider.h
    qqmusic.h
    recbox.h
    recboxitem.h
    wsclient.h
    volumetool.h
)

set(QQMUSIC_UIS
    btform.ui
    commonpage.ui
    listitembox.ui
    lrcpage.ui
    musicslider.ui
    qqmusic.ui
    recbox.ui
    recboxitem.ui
    volumetool.ui
)

set(QQMUSIC_RESOURCES
    images.qrc
)

qt5_add_resources(QQMUSIC_RCC_SOURCES
    ${QQMUSIC_RESOURCES}
)

add_executable(qqmusic_client WIN32
    ${QQMUSIC_SOURCES}
    ${QQMUSIC_HEADERS}
    ${QQMUSIC_UIS}
    ${QQMUSIC_RCC_SOURCES}
)

target_include_directories(qqmusic_client
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(qqmusic_client
    PRIVATE
    Qt5::Core
    Qt5::Gui
    Qt5::Widgets
    Qt5::Multimedia
    Qt5::Sql
    Qt5::WebSockets
)

if(TARGET mylog::mylog)
    target_link_libraries(qqmusic_client PRIVATE mylog::mylog)
endif()

if(TARGET project_thread_allocator)
    target_link_libraries(qqmusic_client PRIVATE project_thread_allocator)
endif()

if(MSVC)
    target_compile_options(qqmusic_client PRIVATE /utf-8)
endif()

set_target_properties(qqmusic_client PROPERTIES
    OUTPUT_NAME "QQMusic"
)
