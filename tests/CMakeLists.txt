# 現行のキー動作を記録するテスト（ウィジェットのテスト）
find_package(Qt6 REQUIRED COMPONENTS Test)

function(wledit_add_widget_test name)
    add_executable(${name}
        ${name}.cpp
        EditorTestBase.h
        ${PROJECT_SOURCE_DIR}/src/MainWindow.cpp
        ${PROJECT_SOURCE_DIR}/src/MainWindow.h
    )
    target_include_directories(${name} PRIVATE ${PROJECT_SOURCE_DIR}/src)
    target_link_libraries(${name} PRIVATE Qt6::Core Qt6::Widgets Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        TIMEOUT 120)
endfunction()

# 今後のステップでも、変更せずに通り続けるべきテスト
wledit_add_widget_test(tst_current_keys)
# 後のステップで直すと決まっている（または確認中の）挙動の記録
wledit_add_widget_test(tst_known_issues)
