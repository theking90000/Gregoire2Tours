g2t_add_module(core)
# The log goes to logcat on Android (C35).
if(ANDROID)
    target_link_libraries(g2t_core PRIVATE log)
endif()
