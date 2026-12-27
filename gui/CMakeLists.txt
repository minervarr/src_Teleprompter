# The views of the prompter. The program (entry point, window system) belongs to each platform repository.
add_library(teleprompter_gui STATIC
    src/app.cc
    src/text.cc
    src/layout.cc
    src/fonts.cc)
target_include_directories(teleprompter_gui PUBLIC src)
target_link_libraries(teleprompter_gui PUBLIC
    teleprompter_core
    app_shell
    vk_canvas_engine
    vk_canvas_text
    vk_canvas_ui)
if(MSVC)
    target_compile_options(teleprompter_gui PRIVATE /W3 /utf-8)
else()
    target_compile_options(teleprompter_gui PRIVATE -Wall -Wextra)
endif()
add_dependencies(teleprompter_gui compile_font_shaders compile_font_compute_shaders compile_canvas_shaders)
