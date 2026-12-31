idf_component_register(
    SRCS "src/canvas.cpp" "src/font_data.cpp" "src/screen.cpp" "src/text.cpp"
    INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "src"
    PRIV_REQUIRES kinship
)
