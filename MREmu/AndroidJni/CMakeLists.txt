set(TARGET_NAME "AndroidJni")

add_library (${TARGET_NAME} 
						"AndroidIme.cpp" "AndroidIme.h"
						"ScreenCorner.cpp" "ScreenCorner.h"
						"Vibration.cpp" "Vibration.h"
)

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET ${TARGET_NAME} PROPERTY CXX_STANDARD 20)
endif()

target_link_libraries(${TARGET_NAME} sfml-graphics)
target_link_libraries(${TARGET_NAME} MREngine)

target_include_directories(${TARGET_NAME} PUBLIC ".")