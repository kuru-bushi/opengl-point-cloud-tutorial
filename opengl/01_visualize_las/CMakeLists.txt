cmake_minimum_required(VERSION 3.10)
project(LasVisualizer)

# C++の標準をC++11以上に設定
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# GLFW3 (ウィンドウ/コンテキスト管理)
# 環境によってはfind_package(GLFW3)やそれに応じた設定が必要になる場合があります。
# ここでは、一般的なシステムのインストールパスを想定します。
find_package(GLFW3 REQUIRED)

# GLEW (OpenGL拡張機能管理)
# 環境によってはfind_package(GLEW)やそれに応じた設定が必要になる場合があります。
find_package(GLEW REQUIRED)

# 実行ファイルの設定
add_executable(LasVisualizer main.cpp)

# リンクするライブラリの設定
target_link_libraries(
    LasVisualizer
    PRIVATE
    # GLFWのライブラリ本体
    ${GLFW_LIBRARIES}
    # GLEWのライブラリ本体
    ${GLEW_LIBRARIES}
    # OpenGL本体
    OpenGL::GL
)

# インクルードディレクトリの設定 (GLEW/GLFWが見つからない場合に備えて)
target_include_directories(
    LasVisualizer
    PRIVATE
    ${GLFW_INCLUDE_DIRS}
    ${GLEW_INCLUDE_DIRS}
)