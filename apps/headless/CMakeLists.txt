# SPDX-License-Identifier: MIT
#
# app-headless (tranche T0.12) : la bibliothèque alife_headless (src/), où est tout le programme et
# que ses tests appellent directement ; l'exécutable biome-headless (main.cpp), qui l'appelle.
alife_add_brick(headless LAYER 4 DEPENDS core metrics world command scenario)

add_executable(biome-headless main.cpp)
target_link_libraries(biome-headless PRIVATE alife::headless)

if(BIOME_BUILD_TESTS)
  # Les tests C++ relisent verdict.toml avec toml++, comme le fera un script.
  if(TARGET alife_headless_tests)
    target_link_libraries(alife_headless_tests PRIVATE tomlplusplus::tomlplusplus)
  endif()

  # Tests qui lancent le vrai programme : un test ctest « headless:<nom> » par module Python
  # tests/test_<nom>.py (unittest, bibliothèque standard seulement). Étage « fumée » d'ADR-0026 :
  # étiquette smoke, lancés avec les autres, dans toutes les configurations. ctest ne sait pas
  # exiger un code de sortie précis ; ces modules, si.
  find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
  set(work_dir "${CMAKE_CURRENT_BINARY_DIR}/work")
  file(MAKE_DIRECTORY "${work_dir}")
  file(GLOB modules CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_*.py")
  foreach(module IN LISTS modules)
    get_filename_component(name "${module}" NAME_WE)
    string(REGEX REPLACE "^test_" "" name "${name}")
    add_test(NAME "headless:${name}"
      COMMAND "${Python3_EXECUTABLE}" -B "${module}"
      WORKING_DIRECTORY "${work_dir}")
    # BIOME_HEADLESS : le programme ; BIOME_TEST_ROOT : les sources, donc scenarios/ ;
    # BIOME_TEST_WORK_DIR : un dossier où écrire, propre à cette construction.
    set_tests_properties("headless:${name}" PROPERTIES
      ENVIRONMENT "BIOME_HEADLESS=$<TARGET_FILE:biome-headless>;BIOME_TEST_ROOT=${PROJECT_SOURCE_DIR};BIOME_TEST_WORK_DIR=${work_dir}"
      TIMEOUT 120
      PROCESSORS 2
      LABELS "smoke")
  endforeach()

  # Scénarios courts des paliers (ADR-0058, tranche T1.3) : un test ctest
  # « headless:scenario_p<n>_<fichier> » par fichier scenarios/p<n>/<fichier>.toml, en Release
  # seulement. Celui du palier 0 garde le sien, headless:acceptation, dans toutes les configurations.
  # ctest ignore ces tests sans un mot si on ne lui dit pas la configuration : les presets la disent,
  # et le garde-fou outils:scenarios_courts le vérifie.
  file(GLOB short_scenarios CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/scenarios/p*/*.toml")
  list(REMOVE_ITEM short_scenarios "${PROJECT_SOURCE_DIR}/scenarios/p0/particles.toml")
  foreach(scenario IN LISTS short_scenarios)
    get_filename_component(directory "${scenario}" DIRECTORY)
    get_filename_component(tier "${directory}" NAME)
    get_filename_component(stem "${scenario}" NAME_WE)
    set(test_name "headless:scenario_${tier}_${stem}")
    add_test(NAME "${test_name}"
      COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/short_scenario.py" "${scenario}"
      CONFIGURATIONS Release
      WORKING_DIRECTORY "${work_dir}")
    set_tests_properties("${test_name}" PROPERTIES
      ENVIRONMENT "BIOME_HEADLESS=$<TARGET_FILE:biome-headless>;BIOME_TEST_ROOT=${PROJECT_SOURCE_DIR};BIOME_TEST_WORK_DIR=${work_dir}"
      TIMEOUT 120
      PROCESSORS 2
      LABELS "smoke")
  endforeach()
endif()
