# SPDX-License-Identifier: MIT
#
# biome-viewer (tranche T1.2, ADR-0057) : la fenêtre, le clavier et le dessin ; la logique est dans
# la brique viewer. Construit seulement avec -DBIOME_BUILD_VIEWER=ON.
file(GLOB_RECURSE sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
add_executable(biome-viewer main.cpp ${sources})
target_include_directories(biome-viewer PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(biome-viewer PRIVATE
  alife::viewer SDL3::SDL3 imgui::imgui implot::implot)

if(BIOME_BUILD_TESTS)
  # Tests qui lancent le vrai programme, comme ceux de biome-headless : un test ctest
  # « biome-viewer:<nom> » par module Python tests/test_<nom>.py.
  find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
  set(work_dir "${CMAKE_CURRENT_BINARY_DIR}/work")
  file(MAKE_DIRECTORY "${work_dir}")
  file(GLOB modules CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_*.py")
  foreach(module IN LISTS modules)
    get_filename_component(name "${module}" NAME_WE)
    string(REGEX REPLACE "^test_" "" name "${name}")
    add_test(NAME "biome-viewer:${name}"
      COMMAND "${Python3_EXECUTABLE}" -B "${module}"
      WORKING_DIRECTORY "${work_dir}")
    # BIOME_VIEWER : le programme ; BIOME_TEST_WORK_DIR : un dossier où écrire. Code 77 : aucune
    # carte, même logicielle ; ctest affiche alors « Skipped », ni réussi ni échoué.
    set_tests_properties("biome-viewer:${name}" PROPERTIES
      ENVIRONMENT "BIOME_VIEWER=$<TARGET_FILE:biome-viewer>;BIOME_TEST_WORK_DIR=${work_dir}"
      SKIP_RETURN_CODE 77
      TIMEOUT 120
      LABELS "smoke")
  endforeach()
endif()
