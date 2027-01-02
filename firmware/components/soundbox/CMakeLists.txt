# The portable sources stay in the repository root, shared with the host build.
set(root ../../..)
idf_component_register(
  SRCS ${root}/dsp/sb_engine.c ${root}/app/sb_app.c ${root}/app/sb_battery.c ${root}/app/sb_controls.c ${root}/app/sb_ui.c
  INCLUDE_DIRS ${root}/dsp/include ${root}/app/include)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wdouble-promotion)
target_link_libraries(${COMPONENT_LIB} PUBLIC m)
