include(GoogleTest)

function(add_gtest TARGET SRC)
    add_executable(${TARGET} ${SRC})
    target_include_directories(${TARGET} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/client)
    target_link_libraries(${TARGET} PRIVATE
        project_options
        common_lib
        $<$<BOOL:${RUZ_TRACKER_BUILD_SERVER}>:server_lib>
        $<$<BOOL:${RUZ_TRACKER_BUILD_CLIENT}>:client_lib>
        GTest::gtest_main
    )
    gtest_discover_tests(${TARGET})
endfunction()

set(COMMON_TEST_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/common/test_auth_dto.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/common/test_directory_dto.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/common/test_favorites_dto.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/common/test_schedule_dto.cpp
)

if(RUZ_TRACKER_BUILD_CLIENT)
    set(CLIENT_TEST_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/client/test_config.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/client/test_file_token_storage.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/client/test_http_api_client.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/client/test_async_api_client.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/client/test_controller.cpp
    )
endif()

if(RUZ_TRACKER_BUILD_SERVER)
    set(SERVER_TEST_SOURCES
        # ...
    )
endif()

foreach(TEST_FILE ${COMMON_TEST_SOURCES} ${CLIENT_TEST_SOURCES} ${SERVER_TEST_SOURCES})
    get_filename_component(TEST_NAME ${TEST_FILE} NAME_WE)
    add_gtest(${TEST_NAME} ${TEST_FILE})
endforeach()
