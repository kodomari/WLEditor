find_package(Qt6 REQUIRED COMPONENTS Test)

# 中核部分の単体テスト。wledit_core（Qt Core のみ）だけで動く
foreach(name tst_editor_core tst_keymap)
    add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE wledit_core Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
endforeach()

# ウィジェットのテスト
function(wledit_add_widget_test name)
    add_executable(${name} ${name}.cpp ${ARGN})
    target_link_libraries(${name} PRIVATE wledit_ui Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        TIMEOUT 120)
endfunction()

# 今後のステップでも、変更せずに通り続けるべきテスト
wledit_add_widget_test(tst_current_keys EditorTestBase.h)
# 2段階キー、キーマップとメニューの連携、ステップ1-3で直した動作
wledit_add_widget_test(tst_key_handling EditorTestBase.h)
# まだ仕様と違う挙動の記録
wledit_add_widget_test(tst_known_issues EditorTestBase.h)
# 中核部分の文字・単語の区切りが QTextCursor と同じになること
wledit_add_widget_test(tst_text_edit_view)
