cmake_minimum_required(VERSION 3.20)
project(PKKM VERSION 0.1.13 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_library(pkkm_core src/kingdom.cpp src/building_catalog.cpp src/city_stock_report.cpp src/greenbelt.cpp src/commission_catalog.cpp src/commission_armor_reference.cpp src/magic_armor_reference.cpp src/spell_item_profiles.cpp src/scroll_reference.cpp src/wand_reference.cpp src/potion_reference.cpp src/specific_potions_reference.cpp src/rod_reference.cpp src/ring_reference.cpp src/staff_reference.cpp src/magic_item_tables.cpp src/pending_spell_preview.cpp src/pending_armor_preview.cpp src/pending_weapon_preview.cpp src/weapon_ability_preview.cpp src/armor_v1/reference.cpp src/armor_v1/resolver.cpp)
target_include_directories(pkkm_core PUBLIC include third_party)
if(MSVC)
 target_compile_options(pkkm_core PRIVATE /W4 /permissive-)
else()
 target_compile_options(pkkm_core PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_executable(pkkm src/main.cpp)
target_link_libraries(pkkm PRIVATE pkkm_core)
target_compile_definitions(pkkm PRIVATE PKKM_VERSION="${PROJECT_VERSION}")
add_custom_command(TARGET pkkm POST_BUILD
 COMMAND ${CMAKE_COMMAND} -E copy_if_different
 "${CMAKE_CURRENT_SOURCE_DIR}/assets/building_catalog.json"
 "$<TARGET_FILE_DIR:pkkm>/building_catalog.json")
add_custom_command(TARGET pkkm POST_BUILD
 COMMAND ${CMAKE_COMMAND} -E copy_if_different
 "${CMAKE_CURRENT_SOURCE_DIR}/assets/magic-item-tables.json"
 "$<TARGET_FILE_DIR:pkkm>/magic-item-tables.json")
add_custom_command(TARGET pkkm POST_BUILD
 COMMAND ${CMAKE_COMMAND} -E copy_if_different
 "${CMAKE_CURRENT_SOURCE_DIR}/assets/specific-potions-reference.json"
 "$<TARGET_FILE_DIR:pkkm>/specific-potions-reference.json")
 add_custom_command(TARGET pkkm POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
  "${CMAKE_CURRENT_SOURCE_DIR}/assets/Kingmaker-Greenbelt-Map.jpg"
  "$<TARGET_FILE_DIR:pkkm>/Kingmaker-Greenbelt-Map.jpg")
  add_custom_command(TARGET pkkm POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
  "${CMAKE_CURRENT_SOURCE_DIR}/assets/random_magic_item_catalog.json"
  "$<TARGET_FILE_DIR:pkkm>/random_magic_item_catalog.json")
if(WIN32)
 add_executable(pkkm_desktop WIN32 src/windows_app.cpp src/map_editor.cpp src/city_layout_editor.cpp)
 target_link_libraries(pkkm_desktop PRIVATE pkkm_core comctl32 gdiplus)
 add_custom_command(TARGET pkkm_desktop POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
  "${CMAKE_CURRENT_SOURCE_DIR}/assets/building_catalog.json"
  "$<TARGET_FILE_DIR:pkkm_desktop>/building_catalog.json")
 add_custom_command(TARGET pkkm_desktop POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
  "${CMAKE_CURRENT_SOURCE_DIR}/assets/magic-item-tables.json"
  "$<TARGET_FILE_DIR:pkkm_desktop>/magic-item-tables.json")
 add_custom_command(TARGET pkkm_desktop POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
  "${CMAKE_CURRENT_SOURCE_DIR}/assets/specific-potions-reference.json"
  "$<TARGET_FILE_DIR:pkkm_desktop>/specific-potions-reference.json")
 add_custom_command(TARGET pkkm_desktop POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
  "${CMAKE_CURRENT_SOURCE_DIR}/assets/Kingmaker-Greenbelt-Map.jpg"
  "$<TARGET_FILE_DIR:pkkm_desktop>/Kingmaker-Greenbelt-Map.jpg")
  add_custom_command(TARGET pkkm_desktop POST_BUILD
   COMMAND ${CMAKE_COMMAND} -E copy_if_different
   "${CMAKE_CURRENT_SOURCE_DIR}/assets/random_magic_item_catalog.json"
   "$<TARGET_FILE_DIR:pkkm_desktop>/random_magic_item_catalog.json")
endif()
enable_testing()
# Native test excluded - out of sync with current codebase (manual_stock_window, city_stock_overview_window, etc.)
# add_executable(pending_stock_routing_tests tests/test_pending_stock_routing_native.cpp src/map_editor.cpp src/city_layout_editor.cpp)
# target_link_libraries(pending_stock_routing_tests PRIVATE pkkm_core comctl32 gdiplus)
# add_test(NAME pending_stock_routing_native COMMAND pending_stock_routing_tests)
add_executable(ui_transaction_owner_tests tests/test_ui_transaction_owner.cpp)
target_link_libraries(ui_transaction_owner_tests PRIVATE pkkm_core)
target_compile_definitions(ui_transaction_owner_tests PRIVATE PKKM_OWNER_KINGDOM_TEST)
add_test(NAME ui_transaction_owner COMMAND ui_transaction_owner_tests)
add_executable(commission_draft_guard_tests tests/test_commission_draft_guard.cpp)
target_include_directories(commission_draft_guard_tests PRIVATE include)
add_test(NAME commission_draft_guard COMMAND commission_draft_guard_tests)
add_executable(city_stock_report_tests tests/test_city_stock_report.cpp)
target_link_libraries(city_stock_report_tests PRIVATE pkkm_core)
add_test(NAME city_stock_report_domain COMMAND city_stock_report_tests)
add_executable(magic_upkeep_completion_tests tests/test_magic_upkeep_completion.cpp)
target_link_libraries(magic_upkeep_completion_tests PRIVATE pkkm_core)
add_custom_command(TARGET magic_upkeep_completion_tests POST_BUILD
 COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/assets/magic-item-tables.json"
 "$<TARGET_FILE_DIR:magic_upkeep_completion_tests>/magic-item-tables.json")
add_test(NAME magic_upkeep_completion_domain COMMAND magic_upkeep_completion_tests "${CMAKE_CURRENT_SOURCE_DIR}/assets/building_catalog.json")
if(WIN32)
 add_executable(turn_actions_dropdown_native_tests tests/test_turn_actions_dropdown_native.cpp src/map_editor.cpp src/city_layout_editor.cpp)
 target_link_libraries(turn_actions_dropdown_native_tests PRIVATE pkkm_core comctl32 gdiplus)
 add_test(NAME turn_actions_dropdown_native COMMAND turn_actions_dropdown_native_tests)
 set_tests_properties(turn_actions_dropdown_native PROPERTIES TIMEOUT 30)
 add_executable(magic_upkeep_checklist_native_tests tests/test_magic_upkeep_checklist_native.cpp src/map_editor.cpp src/city_layout_editor.cpp)
 target_link_libraries(magic_upkeep_checklist_native_tests PRIVATE pkkm_core comctl32 gdiplus)
 add_custom_command(TARGET magic_upkeep_checklist_native_tests POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
  "${CMAKE_CURRENT_SOURCE_DIR}/assets/random_magic_item_catalog.json"
  "$<TARGET_FILE_DIR:magic_upkeep_checklist_native_tests>/random_magic_item_catalog.json"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/assets/magic-item-tables.json"
  "$<TARGET_FILE_DIR:magic_upkeep_checklist_native_tests>/magic-item-tables.json")
 add_test(NAME magic_upkeep_checklist_native COMMAND magic_upkeep_checklist_native_tests "${CMAKE_CURRENT_SOURCE_DIR}/assets/building_catalog.json")
 set_tests_properties(magic_upkeep_checklist_native PROPERTIES TIMEOUT 30)
 add_executable(manual_city_stock_action_native_tests tests/test_manual_city_stock_action_native.cpp src/map_editor.cpp src/city_layout_editor.cpp)
 target_link_libraries(manual_city_stock_action_native_tests PRIVATE pkkm_core comctl32 gdiplus)
 add_custom_command(TARGET manual_city_stock_action_native_tests POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
  "${CMAKE_CURRENT_SOURCE_DIR}/assets/random_magic_item_catalog.json"
  "$<TARGET_FILE_DIR:manual_city_stock_action_native_tests>/random_magic_item_catalog.json"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/assets/magic-item-tables.json"
  "$<TARGET_FILE_DIR:manual_city_stock_action_native_tests>/magic-item-tables.json")
 add_test(NAME manual_city_stock_action_native COMMAND manual_city_stock_action_native_tests "${CMAKE_CURRENT_SOURCE_DIR}/assets/building_catalog.json")
 set_tests_properties(manual_city_stock_action_native PROPERTIES TIMEOUT 30)
 add_executable(settlement_district_display_native_tests tests/test_settlement_district_display_native.cpp src/map_editor.cpp src/city_layout_editor.cpp)
 target_link_libraries(settlement_district_display_native_tests PRIVATE pkkm_core comctl32 gdiplus)
 add_test(NAME settlement_district_display_native COMMAND settlement_district_display_native_tests)
 set_tests_properties(settlement_district_display_native PROPERTIES TIMEOUT 30)
 add_executable(manual_stock_stage_native_tests tests/test_manual_stock_stage_native.cpp src/map_editor.cpp src/city_layout_editor.cpp)
 target_link_libraries(manual_stock_stage_native_tests PRIVATE pkkm_core comctl32 gdiplus)
 add_custom_command(TARGET manual_stock_stage_native_tests POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
  "${CMAKE_CURRENT_SOURCE_DIR}/assets/magic-item-tables.json"
  "$<TARGET_FILE_DIR:manual_stock_stage_native_tests>/magic-item-tables.json")
 add_test(NAME manual_stock_stage_native COMMAND manual_stock_stage_native_tests "${CMAKE_CURRENT_SOURCE_DIR}/assets/random_magic_item_catalog.json")
 set_tests_properties(manual_stock_stage_native PROPERTIES TIMEOUT 30)
 add_executable(document_workflow_guard_native_tests tests/test_document_workflow_guard_native.cpp src/map_editor.cpp src/city_layout_editor.cpp)
 target_link_libraries(document_workflow_guard_native_tests PRIVATE pkkm_core comctl32 gdiplus)
 add_test(NAME document_workflow_guard_native COMMAND document_workflow_guard_native_tests)
 set_tests_properties(document_workflow_guard_native PROPERTIES TIMEOUT 30)
 add_executable(commission_ui_native_tests tests/test_commission_ui_native.cpp src/map_editor.cpp src/city_layout_editor.cpp)
 target_link_libraries(commission_ui_native_tests PRIVATE pkkm_core comctl32 gdiplus)
 add_test(NAME commission_ui_native COMMAND commission_ui_native_tests)
 set_tests_properties(commission_ui_native PROPERTIES TIMEOUT 30)
endif()
add_executable(pkkm_tests tests/kingdom_tests.cpp)
target_link_libraries(pkkm_tests PRIVATE pkkm_core)
target_include_directories(pkkm_tests PRIVATE third_party)
add_test(NAME kingdom_domain COMMAND pkkm_tests "${CMAKE_CURRENT_SOURCE_DIR}/assets/building_catalog.json")

add_executable(settlement_id_allocator_tests tests/test_settlement_id_allocator.cpp)
target_link_libraries(settlement_id_allocator_tests PRIVATE pkkm_core)
add_test(NAME settlement_id_allocator_domain COMMAND settlement_id_allocator_tests)
add_executable(legacy_upkeep_acknowledgement_tests tests/test_legacy_upkeep_acknowledgement.cpp)
target_link_libraries(legacy_upkeep_acknowledgement_tests PRIVATE pkkm_core)
add_test(NAME legacy_upkeep_acknowledgement_domain COMMAND legacy_upkeep_acknowledgement_tests)
add_executable(ack_session_controller_tests tests/test_ack_session_controller.cpp)
target_link_libraries(ack_session_controller_tests PRIVATE pkkm_core)
add_test(NAME ack_session_controller_domain COMMAND ack_session_controller_tests)
add_executable(magic_armor_reference_tests tests/test_magic_armor_reference.cpp)
target_link_libraries(magic_armor_reference_tests PRIVATE pkkm_core)
add_test(NAME magic_armor_reference_domain COMMAND magic_armor_reference_tests)
add_executable(commission_reference_tests tests/test_commission_reference_domain.cpp)
target_link_libraries(commission_reference_tests PRIVATE pkkm_core)
add_test(NAME commission_reference_domain COMMAND commission_reference_tests)
add_executable(commission_armor_reference_tests tests/test_commission_armor_reference.cpp)
target_link_libraries(commission_armor_reference_tests PRIVATE pkkm_core)
add_test(NAME commission_armor_reference_domain COMMAND commission_armor_reference_tests "${CMAKE_CURRENT_SOURCE_DIR}/references/magic-item-link-inventory.json")
add_executable(potion_reference_tests tests/test_potion_reference.cpp)
target_link_libraries(potion_reference_tests PRIVATE pkkm_core)
add_test(NAME potion_reference_domain COMMAND potion_reference_tests "${CMAKE_CURRENT_SOURCE_DIR}/references/magic-item-link-inventory.json")
add_executable(specific_potions_reference_tests tests/test_specific_potions_reference.cpp)
target_link_libraries(specific_potions_reference_tests PRIVATE pkkm_core)
add_test(NAME specific_potions_reference_domain COMMAND specific_potions_reference_tests "${CMAKE_CURRENT_SOURCE_DIR}/assets/specific-potions-reference.json")
add_executable(wand_reference_tests tests/test_wand_reference.cpp)
target_link_libraries(wand_reference_tests PRIVATE pkkm_core)
add_test(NAME wand_reference_domain COMMAND wand_reference_tests "${CMAKE_CURRENT_SOURCE_DIR}/references/magic-item-link-inventory.json")
add_executable(scroll_reference_tests tests/test_scroll_reference.cpp)
target_link_libraries(scroll_reference_tests PRIVATE pkkm_core)
add_test(NAME scroll_reference_domain COMMAND scroll_reference_tests "${CMAKE_CURRENT_SOURCE_DIR}/references/magic-item-link-inventory.json")
add_executable(pending_spell_preview_tests tests/test_pending_spell_preview.cpp)
target_link_libraries(pending_spell_preview_tests PRIVATE pkkm_core)
add_test(NAME pending_spell_preview_domain COMMAND pending_spell_preview_tests)
add_executable(pending_armor_preview_tests tests/test_pending_armor_preview.cpp)
target_link_libraries(pending_armor_preview_tests PRIVATE pkkm_core)
add_test(NAME pending_armor_preview_domain COMMAND pending_armor_preview_tests)
add_executable(pending_weapon_preview_tests tests/test_pending_weapon_preview.cpp)
target_link_libraries(pending_weapon_preview_tests PRIVATE pkkm_core)
add_test(NAME pending_weapon_preview_domain COMMAND pending_weapon_preview_tests)
add_executable(weapon_ability_preview_tests tests/test_weapon_ability_preview.cpp)
target_link_libraries(weapon_ability_preview_tests PRIVATE pkkm_core)
add_test(NAME weapon_ability_preview_domain COMMAND weapon_ability_preview_tests)
add_executable(wondrous_quality_reference_tests tests/test_wondrous_quality_reference.cpp)
target_include_directories(wondrous_quality_reference_tests PRIVATE include)
if(MSVC)
    target_compile_options(wondrous_quality_reference_tests PRIVATE /UNDEBUG)
else()
    target_compile_options(wondrous_quality_reference_tests PRIVATE -UNDEBUG)
endif()
add_test(NAME wondrous_quality_reference_domain COMMAND wondrous_quality_reference_tests)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
if(WIN32)
 add_test(NAME missing_capture_native COMMAND "${Python3_EXECUTABLE}"
  "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_missing_capture_native.py" "${CMAKE_CURRENT_BINARY_DIR}"
  "${CMAKE_CURRENT_SOURCE_DIR}/assets/building_catalog.json"
  $<TARGET_FILE:magic_upkeep_checklist_native_tests> $<TARGET_FILE:manual_city_stock_action_native_tests>)
 set_tests_properties(missing_capture_native PROPERTIES TIMEOUT 75)
endif()
add_executable(wondrous_type_domain tests/test_wondrous_type_domain.cpp)
target_include_directories(wondrous_type_domain PRIVATE include)
target_compile_features(wondrous_type_domain PRIVATE cxx_std_17)
add_test(NAME wondrous_type_source_oracle COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_wondrous_type_domain_oracle.py" $<TARGET_FILE:wondrous_type_domain>)
add_executable(wondrous_belt_domain tests/test_wondrous_belt_domain.cpp)
target_include_directories(wondrous_belt_domain PRIVATE include third_party)
target_compile_features(wondrous_belt_domain PRIVATE cxx_std_17)
add_test(NAME wondrous_belt_source_oracle COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_wondrous_belt_domain_oracle.py" $<TARGET_FILE:wondrous_belt_domain>)
add_executable(wondrous_slotless_domain tests/test_wondrous_slotless_domain.cpp)
target_include_directories(wondrous_slotless_domain PRIVATE include third_party)
target_compile_features(wondrous_slotless_domain PRIVATE cxx_std_17)
add_test(NAME wondrous_slotless_source_oracle COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_wondrous_slotless_domain_oracle.py" $<TARGET_FILE:wondrous_slotless_domain>)

add_executable(wondrous_body_domain tests/test_wondrous_body_domain.cpp)
target_include_directories(wondrous_body_domain PRIVATE include third_party)
target_compile_features(wondrous_body_domain PRIVATE cxx_std_17)
add_test(NAME wondrous_body_source_oracle COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_wondrous_body_domain_oracle.py" $<TARGET_FILE:wondrous_body_domain>)
add_executable(wondrous_chest_domain tests/test_wondrous_chest_domain.cpp)
target_include_directories(wondrous_chest_domain PRIVATE include third_party)
target_compile_features(wondrous_chest_domain PRIVATE cxx_std_17)
add_test(NAME wondrous_chest_source_oracle COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_wondrous_chest_domain_oracle.py" $<TARGET_FILE:wondrous_chest_domain>)
add_executable(wondrous_eyes_domain tests/test_wondrous_eyes_domain.cpp)
target_include_directories(wondrous_eyes_domain PRIVATE include third_party)
target_compile_features(wondrous_eyes_domain PRIVATE cxx_std_17)
add_test(NAME wondrous_eyes_source_oracle COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_wondrous_eyes_domain_oracle.py" $<TARGET_FILE:wondrous_eyes_domain>)
add_executable(wondrous_feet_domain tests/test_wondrous_feet_domain.cpp)
target_include_directories(wondrous_feet_domain PRIVATE include third_party)
target_compile_features(wondrous_feet_domain PRIVATE cxx_std_17)
add_test(NAME wondrous_feet_source_oracle COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_wondrous_feet_domain_oracle.py" $<TARGET_FILE:wondrous_feet_domain>)
add_executable(wondrous_head_domain tests/test_wondrous_head_domain.cpp)
target_include_directories(wondrous_head_domain PRIVATE include third_party)
target_compile_features(wondrous_head_domain PRIVATE cxx_std_17)
add_test(NAME wondrous_head_source_oracle COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_wondrous_head_domain_oracle.py" $<TARGET_FILE:wondrous_head_domain>)
add_test(NAME wondrous_head_reference COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_wondrous_head_reference.py")
add_test(NAME wondrous_head_bindings COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_wondrous_head_bindings.py")
foreach(slot neck shoulders hand wrists)
  add_executable(wondrous_${slot}_domain tests/test_wondrous_${slot}_domain.cpp)
  target_include_directories(wondrous_${slot}_domain PRIVATE include third_party)
  target_compile_features(wondrous_${slot}_domain PRIVATE cxx_std_17)
  add_test(NAME wondrous_${slot}_source_oracle COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_wondrous_${slot}_domain_oracle.py" $<TARGET_FILE:wondrous_${slot}_domain>)
  if(slot STREQUAL "neck" OR slot STREQUAL "shoulders")
    add_test(NAME wondrous_${slot}_reference COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_wondrous_${slot}_reference.py")
  endif()
endforeach()
add_test(NAME wondrous_hand_wrists_reference COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_wondrous_hand_wrists_reference.py")
add_test(NAME wondrous_hand_wrists_bindings COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_wondrous_hand_wrists_bindings.py")
add_test(NAME wondrous_neck_shoulders_bindings COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_wondrous_neck_bindings.py")
add_executable(spell_item_profile_tests tests/test_spell_item_profiles.cpp)
target_link_libraries(spell_item_profile_tests PRIVATE pkkm_core)
add_test(NAME spell_item_profile_domain COMMAND spell_item_profile_tests)
add_executable(magic_item_tables_tests tests/test_magic_item_tables.cpp)
target_link_libraries(magic_item_tables_tests PRIVATE pkkm_core)
add_custom_command(TARGET magic_item_tables_tests POST_BUILD
 COMMAND ${CMAKE_COMMAND} -E copy_if_different
 "${CMAKE_CURRENT_SOURCE_DIR}/assets/magic-item-tables.json"
 "$<TARGET_FILE_DIR:magic_item_tables_tests>/magic-item-tables.json")
add_test(NAME magic_item_tables_domain COMMAND magic_item_tables_tests)
add_test(NAME magic_item_tables_portable_runtime
 COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_magic_item_portable_runtime.py"
 "$<TARGET_FILE:magic_item_tables_tests>")
find_program(PKKM_UV_EXECUTABLE uv)
find_program(PKKM_PYTHON_EXECUTABLE NAMES python python3)
if(PKKM_UV_EXECUTABLE)
    add_test(NAME python_suite
        COMMAND "${PKKM_UV_EXECUTABLE}" run --with openpyxl --python 3.11 python -m unittest discover -s tests -p "test_*.py"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
elseif(PKKM_PYTHON_EXECUTABLE)
    add_test(NAME python_suite
        COMMAND "${PKKM_PYTHON_EXECUTABLE}" -m unittest discover -s tests -p "test_*.py"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
endif()
if(TEST python_suite)
    set_tests_properties(python_suite PROPERTIES
        ENVIRONMENT "PKKM_TEST_EXECUTABLE=$<TARGET_FILE:pkkm>")
endif()

# Install/CPack payload for a reproducible end-user distribution. Tests and
# source-only importer utilities intentionally remain outside the package.
include(GNUInstallDirs)
install(TARGETS pkkm
    RUNTIME DESTINATION .
)
if(WIN32)
    install(TARGETS pkkm_desktop
        RUNTIME DESTINATION .
    )
endif()
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/assets/building_catalog.json"
    DESTINATION .
)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/assets/Kingmaker-Greenbelt-Map.jpg"
    DESTINATION .
)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/assets/random_magic_item_catalog.json"
    DESTINATION .
)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/assets/magic-item-tables.json"
    DESTINATION .
)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/assets/specific-potions-reference.json"
    DESTINATION .
)

set(CPACK_PACKAGE_NAME "PKKM")
set(CPACK_PACKAGE_VENDOR "PKKM")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Pathfinder Kingdom Manager")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_FILE_NAME "PKKM-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}")
set(CPACK_GENERATOR "ZIP")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY OFF)
include(CPack)
