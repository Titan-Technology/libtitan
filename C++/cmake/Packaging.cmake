include(CMakePackageConfigHelpers)

set(titan_config_dir "${CMAKE_INSTALL_LIBDIR}/cmake/Titan")
install(TARGETS titan EXPORT TitanTargets)
install(EXPORT TitanTargets FILE TitanTargets.cmake NAMESPACE Titan::
        DESTINATION "${titan_config_dir}")
install(DIRECTORY include/Titan DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
        PATTERN "Speech.hpp" EXCLUDE PATTERN "Security" EXCLUDE)
if(TITAN_ENABLE_AI)
    install(FILES include/Titan/AI/Speech.hpp DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/Titan/AI")
endif()
if(TITAN_ENABLE_SECURITY)
    install(DIRECTORY include/Titan/Security DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/Titan")
endif()
install(FILES "${PROJECT_SOURCE_DIR}/../Titan"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/Titan" RENAME LICENSE)

configure_package_config_file(
    "${CMAKE_CURRENT_LIST_DIR}/TitanConfig.cmake.in"
    "${PROJECT_BINARY_DIR}/TitanConfig.cmake"
    INSTALL_DESTINATION "${titan_config_dir}")
write_basic_package_version_file("${PROJECT_BINARY_DIR}/TitanConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}" COMPATIBILITY SameMinorVersion)
install(FILES "${PROJECT_BINARY_DIR}/TitanConfig.cmake"
              "${PROJECT_BINARY_DIR}/TitanConfigVersion.cmake"
        DESTINATION "${titan_config_dir}")

set(CPACK_PACKAGE_NAME "libtitan")
set(CPACK_PACKAGE_VENDOR "Titan Technology")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_CHECKSUM SHA256)
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
set(CPACK_VERBATIM_VARIABLES YES)
set(titan_arch "${CMAKE_SYSTEM_PROCESSOR}")
if(CMAKE_GENERATOR_PLATFORM)
    set(titan_arch "${CMAKE_GENERATOR_PLATFORM}")
endif()
if(titan_arch MATCHES "^(AMD64|amd64|x86_64|X86_64|x64)$" AND CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(titan_arch x64)
endif()
string(REGEX MATCH "^[0-9]+" compiler_major "${CMAKE_CXX_COMPILER_VERSION}")
set(titan_toolchain "${CMAKE_CXX_COMPILER_ID}${compiler_major}")
if(MINGW)
    set(titan_toolchain "MinGW-${titan_toolchain}")
endif()
if(WIN32)
    set(CPACK_GENERATOR ZIP)
else()
    set(CPACK_GENERATOR TGZ)
endif()
set(CPACK_PACKAGE_FILE_NAME "libtitan-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${titan_arch}-${titan_toolchain}")
if(TITAN_ENABLE_AI)
    string(APPEND CPACK_PACKAGE_FILE_NAME "-speech")
endif()
if(TITAN_ENABLE_SECURITY)
    string(APPEND CPACK_PACKAGE_FILE_NAME "-security")
endif()
include(CPack)
