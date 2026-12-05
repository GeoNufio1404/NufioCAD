# Pruebas del núcleo: no dependen de Qt ni abren ventanas.
add_executable(nuf_tests
    test_signal.cpp
    test_task_pool.cpp
    test_command_stack.cpp
    test_geometry.cpp
    test_exchange.cpp
    test_modeling.cpp
    test_edge_ops.cpp
    test_perf.cpp
    test_solver_groups.cpp
    test_document_model.cpp
    test_nuf_file.cpp
    test_document_file.cpp
    test_sketch.cpp
    test_sketch_pick.cpp
    test_sketch_plane.cpp
    test_sketch_profiles.cpp
    test_sketch_selection.cpp
    test_sketch_curves.cpp
    test_sketch_dxf.cpp
    test_sketch_edit.cpp
    test_sketch_tools.cpp
    test_sketch_tools_curves.cpp
    test_sketch_tools_2b.cpp
    test_sketch_inference.cpp
    test_sketch_open_figures.cpp
    test_sketch_point_tool.cpp
    test_sketch_edit_curves.cpp
    test_sketch_tangent.cpp
    bench_sketch.cpp
    test_annotations_overlap.cpp
    test_gear_tuning.cpp
    test_worm.cpp
    test_display_units.cpp
    test_sketch_text_info.cpp
    test_svg.cpp
    test_assembly.cpp
    test_motion_link_expression.cpp
    test_generators_audit.cpp
    test_section_file.cpp
    test_generator_placement.cpp
    test_acid.cpp
    test_accept_reuse.cpp
    test_profile_ref.cpp
    test_navigator_diff.cpp
    test_gizmo_math.cpp)

nuf_set_warnings(nuf_tests)
# NavigatorDiff.hpp (MD4) es una cabecera pura, sin Qt, que vive junto al navegador.
target_include_directories(nuf_tests PRIVATE ${CMAKE_SOURCE_DIR}/src/app/src ${CMAKE_SOURCE_DIR}/src/render/include)
target_compile_definitions(nuf_tests PRIVATE NUF_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
target_link_libraries(nuf_tests PRIVATE
    nuf::document
    nuf::commands
    nuf::geometry
    nuf::io
    nuf::sketch
    Catch2::Catch2WithMain)

include(Catch)
if(WIN32)
    # En Windows ctest pasa el nombre de cada prueba con la página de códigos
    # del sistema, no en UTF-8, y Catch2 no encuentra las que llevan tildes:
    # se ejecuta el binario entero como una sola prueba.
    add_test(NAME nuf_tests COMMAND nuf_tests)
else()
    # PRE_TEST: descubre las pruebas al correr ctest.
    catch_discover_tests(nuf_tests DISCOVERY_MODE PRE_TEST)
endif()
