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
    test_generators_audit.cpp
    test_acid.cpp
    test_profile_ref.cpp
    test_tutorial.cpp)

nuf_set_warnings(nuf_tests)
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
    # por eso no se registra cada caso, sino el binario repartido en partes
    # (--shard-index) que ctest corre a la vez. Juntas son la suite completa.
    # Cada parte tiene su carpeta temporal para que no se pisen archivos.
    set(NUF_TEST_SHARDS 24)
    math(EXPR last_shard "${NUF_TEST_SHARDS} - 1")
    foreach(shard RANGE ${last_shard})
        set(shard_tmp "${CMAKE_CURRENT_BINARY_DIR}/tmp/${shard}")
        file(MAKE_DIRECTORY "${shard_tmp}")
        add_test(NAME nuf_tests_${shard}
                 COMMAND nuf_tests --shard-count ${NUF_TEST_SHARDS} --shard-index ${shard})
        set_tests_properties(nuf_tests_${shard} PROPERTIES ENVIRONMENT "TMP=${shard_tmp};TEMP=${shard_tmp}")
    endforeach()
else()
    # PRE_TEST: descubre las pruebas al correr ctest.
    catch_discover_tests(nuf_tests DISCOVERY_MODE PRE_TEST)
endif()
