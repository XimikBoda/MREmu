set(TARGET_NAME "MREngine")

#set(CMAKE_FOLDER "MREmu")

FILE(GLOB_RECURSE headers CONFIGURE_DEPENDS "*.h")
FILE(GLOB_RECURSE sources CONFIGURE_DEPENDS "*.cpp")

add_library (${TARGET_NAME} ${sources} ${headers})

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR}  FILES ${sources} ${headers})

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET ${TARGET_NAME} PROPERTY CXX_STANDARD 20)
endif()

target_link_libraries(${TARGET_NAME} sfml-graphics)
target_link_libraries(${TARGET_NAME} sfml-audio)
target_link_libraries(${TARGET_NAME} unicorn)
target_link_libraries(${TARGET_NAME} ADLMIDI_static)
target_link_libraries(${TARGET_NAME} libiconv)
target_link_libraries(${TARGET_NAME} spdlog)
target_link_libraries(${TARGET_NAME} asio::asio)
target_link_libraries(${TARGET_NAME} miniz)
target_link_libraries(${TARGET_NAME} mresdk)
target_link_libraries(${TARGET_NAME} AndroidJni)

if(BUILTIN_GDB)
    target_link_libraries(${TARGET_NAME} sfml-network)
    target_compile_definitions(${TARGET_NAME} PRIVATE BUILTIN_GDB)
endif()

if(DEBUG_WINDOW)
    target_link_libraries(${TARGET_NAME} imgui)
    target_compile_definitions(${TARGET_NAME} PRIVATE DEBUG_WINDOW)
endif()

if(CAPSTONE)
    target_link_libraries(${TARGET_NAME} capstone)
    target_compile_definitions(${TARGET_NAME} PRIVATE CAPSTONE)
endif()

target_include_directories(${TARGET_NAME} PUBLIC ".")

#unset(CMAKE_FOLDER)