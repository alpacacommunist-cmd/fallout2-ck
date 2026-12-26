add_subdirectory(luajit)
add_subdirectory(sqlite3)

if(CK_ENABLE_EDITOR)
    add_subdirectory(imgui)
endif()
