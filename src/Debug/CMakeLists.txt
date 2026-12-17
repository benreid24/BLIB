target_sources(BLIB PRIVATE
    BuiltinPlugins.cpp
    Context.cpp
    Debug.cpp
    Menu.cpp
    Plugin.cpp
)

add_subdirectory(Plugins)
