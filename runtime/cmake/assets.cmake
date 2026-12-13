set(COPY_SOURCE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/copy/all")
if(PLATFORM_WEB)
    if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/copy/web")
        list(APPEND COPY_SOURCE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/copy/web")
    endif()
elseif(PLATFORM_SWITCH)
    if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/copy/switch")
        list(APPEND COPY_SOURCE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/copy/switch")
    endif()
elseif(PLATFORM_WINDOWS OR PLATFORM_MACOS OR PLATFORM_LINUX)
    if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/copy/desktop")
        list(APPEND COPY_SOURCE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/copy/desktop")
    endif()
elseif(PLATFORM_IOS)
    if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/copy/mobile")
        list(APPEND COPY_SOURCE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/copy/mobile")
    endif()
endif()

if (PLATFORM_MACOS)
    if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/copy/mac")
        list(APPEND COPY_SOURCE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/copy/mac")
    endif()
endif()

if(PLATFORM_MACOS)
    set(COPY_DEST_DIR "$<TARGET_BUNDLE_DIR:${PROJECT_NAME}>/Contents/Resources")
elseif(PLATFORM_IOS)
    set(COPY_DEST_DIR "$<TARGET_BUNDLE_DIR:${PROJECT_NAME}>/www")
elseif(PLATFORM_SWITCH)
    set(COPY_DEST_DIR "${CMAKE_BINARY_DIR}/romfs")
else()
    set(COPY_DEST_DIR "$<TARGET_FILE_DIR:${PROJECT_NAME}>")
endif()

set(copy_dirs_commands "")
foreach(source_dir IN LISTS COPY_SOURCE_DIRS)
    if(NOT PLATFORM_WEB AND NOT PLATFORM_IOS)
        list(APPEND copy_dirs_commands
            COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different "${source_dir}" "${COPY_DEST_DIR}")
    endif()
endforeach()

if(NOT PLATFORM_WEB AND NOT PLATFORM_IOS)
    add_custom_target(${PROJECT_NAME}_copy_files ALL
        ${copy_dirs_commands}
        COMMENT "Copying files from copy directory to build output"
        VERBATIM
    )
    add_dependencies(${PROJECT_NAME}_copy_files ${PROJECT_NAME})
elseif(PLATFORM_WEB)
    foreach(source_dir IN LISTS COPY_SOURCE_DIRS)
        target_link_options(${PROJECT_NAME} PRIVATE "SHELL:--embed-file \"${source_dir}@/\"")

        file(GLOB_RECURSE EMBEDDED_FILES CONFIGURE_DEPENDS "${source_dir}/*")
        set_property(TARGET ${PROJECT_NAME} APPEND PROPERTY LINK_DEPENDS ${EMBEDDED_FILES})
    endforeach()
elseif(PLATFORM_IOS)
    set(IOS_RESOURCES "")

    foreach(source_dir IN LISTS COPY_SOURCE_DIRS)
        file(GLOB_RECURSE DIR_FILES
            "${source_dir}/*"
        )
        list(APPEND IOS_RESOURCES ${DIR_FILES})
    endforeach()

    set_source_files_properties(${IOS_RESOURCES} PROPERTIES
        MACOSX_PACKAGE_LOCATION "Resources"
    )

    target_sources(${PROJECT_NAME} PRIVATE ${IOS_RESOURCES})
endif()