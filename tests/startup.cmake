file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/plugin-test")
set(ENV{XDG_CONFIG_HOME} "${CMAKE_CURRENT_BINARY_DIR}/plugin-test")
set(ENV{XDG_DATA_HOME} "${CMAKE_CURRENT_BINARY_DIR}/plugin-test")
execute_process(COMMAND "${APP}" --verify-plugins "${SOURCE}/plugins/compact/manifest.json" "${NATIVE}"
    RESULT_VARIABLE status TIMEOUT 45 OUTPUT_VARIABLE output ERROR_VARIABLE errors)
if(NOT status EQUAL 0 OR NOT output MATCHES "Plugin activation verified")
    message(FATAL_ERROR "Plugin startup failed (${status}): ${output}${errors}")
endif()
