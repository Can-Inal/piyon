# Generate compile_commands.json for clangd.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Paths to the generated database and root symlink.
set(PIYON_COMPILE_COMMANDS
    "${CMAKE_SOURCE_DIR}/compile_commands.json"
)

set(PIYON_COMPILE_COMMANDS_TARGET
    "${CMAKE_BINARY_DIR}/compile_commands.json"
)

# Remove the existing symlink if one exists.
if(IS_SYMLINK "${PIYON_COMPILE_COMMANDS}")
    file(REMOVE "${PIYON_COMPILE_COMMANDS}")
endif()

# Create a symbolic link to the build directory.
if(NOT EXISTS "${PIYON_COMPILE_COMMANDS}")
    file(
        CREATE_LINK
        "${PIYON_COMPILE_COMMANDS_TARGET}"
        "${PIYON_COMPILE_COMMANDS}"
        SYMBOLIC
    )
endif()
