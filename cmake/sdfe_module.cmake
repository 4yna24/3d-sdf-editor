# Helpers that every module's CMakeLists.txt uses.
#
#   sdfe_add_module(<name>
#     SOURCES     <files>
#     USES        <modules this one may include>   (also read by tools/check_layers.py)
#     LIBS        <outside libraries, private>
#     PUBLIC_LIBS <outside libraries, also seen by users of this module>
#   )
#
# The library target is called sdfe_<name>. Headers are included as "<module>/<file>.hh".

function(sdfe_add_module name)
  cmake_parse_arguments(ARG "" "" "SOURCES;USES;LIBS;PUBLIC_LIBS" ${ARGN})
  set(target sdfe_${name})

  add_library(${target} STATIC ${ARG_SOURCES})
  target_include_directories(${target} PUBLIC ${PROJECT_SOURCE_DIR}/src)
  target_compile_features(${target} PUBLIC cxx_std_20)

  foreach(dep IN LISTS ARG_USES)
    target_link_libraries(${target} PUBLIC sdfe_${dep})
  endforeach()
  target_link_libraries(${target} PRIVATE ${ARG_LIBS})
  target_link_libraries(${target} PUBLIC ${ARG_PUBLIC_LIBS})

  sdfe_set_warnings(${target})
endfunction()

#   sdfe_add_tests(<module> SOURCES <test files>)
# Builds <module>_tests and registers it with CTest.
function(sdfe_add_tests name)
  if(NOT SDFE_BUILD_TESTS)
    return()
  endif()
  cmake_parse_arguments(ARG "" "" "SOURCES" ${ARGN})
  add_executable(${name}_tests ${ARG_SOURCES})
  target_link_libraries(${name}_tests PRIVATE sdfe_${name} sdfe_test_main)
  sdfe_set_warnings(${name}_tests)
  add_test(NAME ${name} COMMAND ${name}_tests)
endfunction()

function(sdfe_set_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra)
  endif()
endfunction()

#   sdfe_embed_text(<target> <name> <files...>)
# Puts the files, one after the other, into the program as `extern const char <name>[]`.
# Used for shaders: GLSL has no #include, and the program does not have to find files at runtime.
# Editing one of the files makes the next build update the text.
function(sdfe_embed_text target name)
  set(text "")
  foreach(file IN LISTS ARGN)
    get_filename_component(file ${file} ABSOLUTE)
    file(READ ${file} part)
    string(APPEND text "${part}\n")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${file})
  endforeach()
  set(out ${CMAKE_CURRENT_BINARY_DIR}/${name}.cc)
  file(CONFIGURE OUTPUT ${out}
       CONTENT "/* Made by sdfe_embed_text() in cmake/sdfe_module.cmake. Do not edit. */\nextern const char ${name}[];\nconst char ${name}[] = R\"SDFE(@text@)SDFE\";\n"
       @ONLY)
  target_sources(${target} PRIVATE ${out})
endfunction()
