set(SOURCES 
						"MREmu.cpp" "MREmu.h" "Icon.h"
						"Android.cpp" "Android.h"
						"Bluetooth/BluetoothWindows.cpp" "Bluetooth/BluetoothWindows.h"
						"Bluetooth/BluetoothSppSock.cpp" "Bluetooth/BluetoothSppSock.h"
)

if (ANDROID)
	add_library(MREmu SHARED ${SOURCES})
else()
	add_executable(MREmu ${SOURCES})
endif()

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET MREmu PROPERTY CXX_STANDARD 20)
endif()

target_link_libraries(MREmu sfml-graphics)
target_link_libraries(MREmu sfml-audio)
target_link_libraries(MREmu MREngine)
target_link_libraries(MREmu Device)
target_link_libraries(MREmu AndroidJni)

target_include_directories(MREmu PRIVATE "${GENERATED_DIR}")

if(DEBUG_WINDOW)
    target_link_libraries(MREmu imgui)
    target_compile_definitions(MREmu PRIVATE DEBUG_WINDOW)
endif()

if(ANDROID)
	target_link_libraries(MREmu android -Wl,--whole-archive sfml-main -Wl,--no-whole-archive)

	add_library(AL SHARED IMPORTED) 
	set_target_properties(AL PROPERTIES IMPORTED_LOCATION "${PROJECT_SOURCE_DIR}/deps/SFML/extlibs/libs-android/${CMAKE_ANDROID_ARCH_ABI}/libopenal.so")
	target_link_libraries(MREmu AL)
endif()

if(WIN32)
    set(APP_ICON_PATH "${CMAKE_SOURCE_DIR}/MREmu/MREmu.ico")

    configure_file(
        "${CMAKE_SOURCE_DIR}/cmake/app.rc.in"
        "${GENERATED_DIR}/app.rc"
        @ONLY
    )
    configure_file(
        "${CMAKE_SOURCE_DIR}/cmake/app.manifest.in"
        "${GENERATED_DIR}/app.manifest"
        @ONLY
    )

    target_sources(MREmu PRIVATE "${GENERATED_DIR}/app.rc")

    if(MSVC)
        target_sources(MREmu PRIVATE "${GENERATED_DIR}/app.manifest")
    endif()
endif()

if(HOST_BT)
    if(WIN32)
        target_link_libraries(MREmu windowsapp Bthprops)
    endif()

    target_compile_definitions(MREmu PRIVATE HOST_BT)
endif()

add_subdirectory (Device)
add_subdirectory (AndroidJni)