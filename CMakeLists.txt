cmake_minimum_required(VERSION 3.16)

project(WLEditor VERSION 1.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Qt6を検索 (Android以外)
if(NOT ANDROID)
    find_package(Qt6 REQUIRED COMPONENTS Core Widgets)
endif()

# Qt MOCを有効化
set(CMAKE_AUTOMOC ON)

# ソースファイル
if(ANDROID)
    set(SOURCES
        src/android_main.cpp
    )
    set(HEADERS)
else()
    set(SOURCES
        src/main.cpp
    )
    set(HEADERS)
endif()

# プラットフォーム固有の設定
if(ANDROID)
    # Android固有の設定
    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
    
    # Android用の共有ライブラリを作成（Qt不使用）
    add_library(wledit SHARED ${SOURCES} ${HEADERS})
    
    # Android用ライブラリをリンク
    find_library(log-lib log)
    find_library(android-lib android)
    target_link_libraries(wledit ${log-lib} ${android-lib})
    target_compile_definitions(wledit PRIVATE ANDROID_BUILD)
    
    # Android用リソースは不要（Gradleが処理）
    
else()
    # 中核部分。Qt Core だけをリンクし、ウィジェットに依存できないようにする
    add_library(wledit_core STATIC
        src/core/CommandRegistry.cpp
        src/core/CommandRegistry.h
        src/core/DefaultKeymap.cpp
        src/core/DefaultKeymap.h
        src/core/EditorCore.cpp
        src/core/EditorCore.h
        src/core/EditorView.h
        src/core/Keymap.cpp
        src/core/Keymap.h
        src/core/TextNavigation.cpp
        src/core/TextNavigation.h
    )
    target_include_directories(wledit_core PUBLIC src)
    target_link_libraries(wledit_core PUBLIC Qt6::Core)

    # 画面（本体とテストの両方から使う）
    add_library(wledit_ui STATIC
        src/MainWindow.cpp
        src/MainWindow.h
        src/TextEditView.cpp
        src/TextEditView.h
    )
    target_link_libraries(wledit_ui PUBLIC wledit_core Qt6::Widgets)

    # Ubuntu/Linux用の実行可能ファイルを作成
    add_executable(wledit ${SOURCES} ${HEADERS})
    
    # Qtライブラリをリンク
    target_link_libraries(wledit wledit_ui)
    
    # インストール設定
    install(TARGETS wledit DESTINATION bin)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/desktop/wledit.desktop")
        install(FILES desktop/wledit.desktop DESTINATION share/applications)
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/icons/ubuntu/128x128.png")
        install(FILES icons/ubuntu/128x128.png DESTINATION share/icons/hicolor/128x128/apps RENAME wledit.png)
        install(FILES icons/ubuntu/64x64.png DESTINATION share/icons/hicolor/64x64/apps RENAME wledit.png)
        install(FILES icons/ubuntu/48x48.png DESTINATION share/icons/hicolor/48x48/apps RENAME wledit.png)
        install(FILES icons/ubuntu/32x32.png DESTINATION share/icons/hicolor/32x32/apps RENAME wledit.png)
        install(FILES icons/ubuntu/16x16.png DESTINATION share/icons/hicolor/16x16/apps RENAME wledit.png)
    endif()

    # テスト（ctest で実行する。-DBUILD_TESTING=OFF で外せる）
    include(CTest)
    if(BUILD_TESTING)
        add_subdirectory(tests)
    endif()
endif()
