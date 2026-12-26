cmake_minimum_required(VERSION 3.10)

project(RobotHriQt VERSION 0.1.0 LANGUAGES CXX)

# Supports Qt 6 on Windows and the Qt 5.9 baseline supplied by JetPack 4 on TX2.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

option(ROBOT_HRI_WITH_REMOTE_SPEECH "Record WAV and transcribe on a laptop" OFF)
option(ROBOT_HRI_WITH_MQTT "Build MQTT robot communication when QtMqtt is installed" ON)
option(ROBOT_HRI_WITH_VOSK "Build offline Vosk speech recognition when its ARM library is supplied" OFF)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Network)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Network)

set(ROBOT_HRI_QT_SOURCES
    src/LaptopSpeechRecognizer.cpp
    src/LaptopSpeechRecognizer.h
    src/main.cpp
    src/RobotService.cpp
    src/RobotService.h
    src/SpeechReviewController.cpp
    src/SpeechReviewController.h
    src/ViewModels.cpp
    src/ViewModels.h
    src/GeminiQnaService.cpp
    src/GeminiQnaService.h
    src/CameraFeed.cpp
    src/CameraFeed.h
    src/PointEditor.cpp
    src/PointEditor.h
    src/RobotControl.cpp
    src/RobotControl.h
    src/TripLog.cpp
    src/TripLog.h
    src/RobotMap.cpp
    src/RobotMap.h
    src/RobotMapImageProvider.cpp
    src/RobotMapImageProvider.h
    src/RoutePlanner.cpp
    src/RoutePlanner.h
    src/VoskSpeechRecognizer.cpp
    src/VoskSpeechRecognizer.h
    src/Environment.h
    resources.qrc
)

add_executable(RobotHriQt ${ROBOT_HRI_QT_SOURCES})

target_link_libraries(RobotHriQt PRIVATE
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Gui
    Qt${QT_VERSION_MAJOR}::Qml
    Qt${QT_VERSION_MAJOR}::Quick
    Qt${QT_VERSION_MAJOR}::QuickControls2
    Qt${QT_VERSION_MAJOR}::Network
)

if(ROBOT_HRI_WITH_MQTT)
    find_package(Qt${QT_VERSION_MAJOR} QUIET COMPONENTS Mqtt)
    if(TARGET Qt${QT_VERSION_MAJOR}::Mqtt)
        target_link_libraries(RobotHriQt PRIVATE Qt${QT_VERSION_MAJOR}::Mqtt)
        target_compile_definitions(RobotHriQt PRIVATE ROBOT_HRI_HAS_QT_MQTT=1)
    else()
        message(WARNING "QtMqtt is not installed. The UI will run, but it cannot reach the robot.")
    endif()
endif()

if(ROBOT_HRI_WITH_REMOTE_SPEECH)
    if(NOT QT_VERSION_MAJOR EQUAL 5)
        message(FATAL_ERROR "Laptop microphone capture currently targets Qt 5 on TX2.")
    endif()
    find_package(Qt5 REQUIRED COMPONENTS Multimedia)
    target_link_libraries(RobotHriQt PRIVATE Qt5::Multimedia)
    target_compile_definitions(RobotHriQt PRIVATE ROBOT_HRI_HAS_REMOTE_SPEECH=1)
endif()

if(ROBOT_HRI_WITH_VOSK)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Multimedia)
    find_path(VOSK_INCLUDE_DIR vosk_api.h)
    find_library(VOSK_LIBRARY NAMES vosk)
    if(NOT VOSK_INCLUDE_DIR OR NOT VOSK_LIBRARY)
        message(FATAL_ERROR "ROBOT_HRI_WITH_VOSK=ON requires vosk_api.h and libvosk.so. Set VOSK_INCLUDE_DIR and VOSK_LIBRARY.")
    endif()
    target_include_directories(RobotHriQt PRIVATE ${VOSK_INCLUDE_DIR})
    target_link_libraries(RobotHriQt PRIVATE Qt${QT_VERSION_MAJOR}::Multimedia ${VOSK_LIBRARY})
    target_compile_definitions(RobotHriQt PRIVATE ROBOT_HRI_HAS_VOSK=1)
endif()

find_package(Qt${QT_VERSION_MAJOR} QUIET COMPONENTS TextToSpeech)
if(TARGET Qt${QT_VERSION_MAJOR}::TextToSpeech)
    target_link_libraries(RobotHriQt PRIVATE Qt${QT_VERSION_MAJOR}::TextToSpeech)
    target_compile_definitions(RobotHriQt PRIVATE ROBOT_HRI_HAS_TTS=1)
else()
    message(WARNING "Qt TextToSpeech is not installed. Q&A still works, but answers will not be spoken.")
endif()

include(GNUInstallDirs)

install(TARGETS RobotHriQt
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# The desktop entry is intentionally installed only for the Qt project.
# The MAUI project remains Windows/Android-only.
if(UNIX AND NOT APPLE)
    install(FILES packaging/robot-hri-qt.desktop
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/applications
    )
endif()
