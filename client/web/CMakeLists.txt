add_executable(AyaWeb src/WebRuntime.cpp)

target_include_directories(AyaWeb PRIVATE
  ${ENGINE_DIR}/app/src
  ${ENGINE_DIR}/core/src
  ${ENGINE_DIR}/3d/src
  ${ENGINE_DIR}/gfx/src
  ${ENGINE_DIR}/network/src
  ${THIRD_PARTY_DIR}/BulletPhysics/src
  ${THIRD_PARTY_DIR}/RakNet/src
)

target_link_libraries(AyaWeb PRIVATE
  AppPlayer
  NetworkPlayer
  Graphics
  3D
  Core
)

set_target_properties(AyaWeb PROPERTIES
  OUTPUT_NAME "aya"
  SUFFIX ".js"
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/web/wasm"
)

target_link_options(AyaWeb PRIVATE
  "-sUSE_WEBGL2=1"
  "-sMIN_WEBGL_VERSION=2"
  "-sMAX_WEBGL_VERSION=2"
  "-sALLOW_MEMORY_GROWTH=1"
  "-sNO_EXIT_RUNTIME=1"
  "-sENVIRONMENT=web,worker"
  "-sEXPORTED_FUNCTIONS=['_main','_malloc','_free']"
  "-sEXPORTED_RUNTIME_METHODS=['ccall']"
)
