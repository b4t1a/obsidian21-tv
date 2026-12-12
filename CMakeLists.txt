cmake_minimum_required(VERSION 3.16)

project(SuperTVFinal VERSION 1.0 LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Ищем модули Qt
find_package(Qt6 COMPONENTS Gui Qml Quick Core REQUIRED)

# Собираем исполняемый файл
add_executable(IptvPlayer
    main.cpp
    qml.qrc
)

# Линкуем библиотеки Qt
target_link_libraries(IptvPlayer PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
)
