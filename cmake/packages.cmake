# The .deb and the .rpm: the game with its assets in /usr/lib/elephantus (it looks for assets/ next to
# itself), the command `elephantus`, the elephant in the application menu.
set(ce_home lib/elephantus)
install(TARGETS circus_elephant RUNTIME DESTINATION ${ce_home} COMPONENT game)
install(DIRECTORY assets DESTINATION ${ce_home} COMPONENT game)
install(DIRECTORY DESTINATION bin COMPONENT game)
install(CODE "
    file(CREATE_LINK ../${ce_home}/circus_elephant
        \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/bin/elephantus\" SYMBOLIC)"
    COMPONENT game)
install(FILES packaging/linux/elephantus.desktop DESTINATION share/applications COMPONENT game)
foreach(size 16 24 32 48 64 128 256)
    install(FILES assets/icon/${size}.png DESTINATION share/icons/hicolor/${size}x${size}/apps
        RENAME elephantus.png COMPONENT game)
endforeach()
install(FILES LICENSE THIRD_PARTY_NOTICES.md CHANGELOG.md DESTINATION share/doc/elephantus COMPONENT game)
install(FILES LICENSE DESTINATION share/doc/elephantus RENAME copyright COMPONENT game)

set(CPACK_PACKAGE_NAME elephantus)
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_VENDOR "Polina and Aleskin")
set(CPACK_PACKAGE_CONTACT "Aleskin <aleskin@users.noreply.github.com>")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/aleskin/elephantus")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Short funny mini-games with a circus elephant")
set(CPACK_PACKAGE_DESCRIPTION "Elephantus is a collection of short, funny mini-games for 1-4 players,
designed and drawn by a child.")
set(CPACK_PACKAGE_FILE_NAME "elephantus-${PROJECT_VERSION}-linux-x86_64")
set(CPACK_PACKAGE_DIRECTORY "${CMAKE_SOURCE_DIR}/dist")
set(CPACK_PACKAGING_INSTALL_PREFIX /usr)
set(CPACK_INSTALL_DEFAULT_DIRECTORY_PERMISSIONS
    OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)
set(CPACK_STRIP_FILES ON)
# Only our files: raylib brings install rules of its own.
set(CPACK_INSTALL_CMAKE_PROJECTS "${CMAKE_BINARY_DIR};${PROJECT_NAME};game;/")

# GLFW opens these libraries by itself (dlopen), so the tools do not find them; the linked ones they do.
set(CPACK_DEBIAN_PACKAGE_SECTION games)
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_PACKAGE_DEPENDS "libgl1, libxrandr2, libxinerama1, libxcursor1, libxi6")
set(CPACK_RPM_PACKAGE_DESCRIPTION "${CPACK_PACKAGE_DESCRIPTION}")
set(CPACK_RPM_PACKAGE_LICENSE "MIT and CC-BY-4.0 and OFL-1.1")
set(CPACK_RPM_PACKAGE_GROUP "Amusements/Games")
set(ce_rpm_libs)
foreach(lib libGL.so.1 libXrandr.so.2 libXinerama.so.1 libXcursor.so.1 libXi.so.6)
    list(APPEND ce_rpm_libs "${lib}()(64bit)")
endforeach()
list(JOIN ce_rpm_libs ", " CPACK_RPM_PACKAGE_REQUIRES)
# Folders of the system, not of the package.
set(CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION /usr/lib /usr/share/icons /usr/share/icons/hicolor
    /usr/share/applications)
foreach(size 16 24 32 48 64 128 256)
    list(APPEND CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION /usr/share/icons/hicolor/${size}x${size}
        /usr/share/icons/hicolor/${size}x${size}/apps)
endforeach()
include(CPack)
