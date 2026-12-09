#include <iostream>
#include <fstream>
#include <vector>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <cmath>

// LASファイルヘッダー構造体 (最小限のフィールドのみ定義)
#pragma pack(push, 1)
struct LasHeader {
    uint16_t file_signature;  // 必須: "LAS"
    uint16_t file_source_id;
    uint16_t global_encoding;
    uint32_t project_id_guid_data_0;
    // ... 他のGUIDフィールド
    uint8_t version_major;    // 1
    uint8_t version_minor;    // 2 (一般的に1.2, 1.4など)
    char system_identifier[32];
    char generating_software[32];
    uint16_t file_creation_day;
    uint16_t file_creation_year;
    uint16_t header_size;
    uint32_t offset_to_point_data;
    uint32_t number_of_variable_length_records;
    uint8_t point_data_record_format; // 0-10
    uint16_t point_data_record_length;
    uint32_t legacy_number_of_point_records; // LAS 1.2以前
    uint32_t legacy_number_of_points_by_return[5];
    double x_scale_factor;
    double y_scale_factor;
    double z_scale_factor;
    double x_offset;
    double y_offset;
    double z_offset;
    double max_x;
    double min_x;
    double max_y;
    double min_y;
    double max_z;
    double min_z;
    // ... LAS 1.4ではさらに多くのフィールドが続く
};

// LASポイントデータ構造体 (Format 1を想定: XYZ/Intensity/ReturnNumber/etc)
struct LasPoint {
    int32_t x_raw;
    int32_t y_raw;
    int32_t z_raw;
    uint16_t intensity;
    uint8_t return_info; // Return Number/Number of Returns
    uint8_t classification;
    int8_t scan_angle_rank;
    uint8_t user_data;
    uint16_t point_source_id;
};
#pragma pack(pop)

// 点群データ格納用
std::vector<GLfloat> g_point_cloud_data;
LasHeader g_header;

// LASファイルの読み込み関数
bool loadLasFile(const char* filepath) {
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open LAS file: " << filepath << std::endl;
        return false;
    }

    // 1. ヘッダーの読み込み
    if (file.read(reinterpret_cast<char*>(&g_header), sizeof(LasHeader))) {
        // バージョンの確認 (ここでは1.2を想定)
        if (g_header.version_major != 1 || g_header.version_minor > 4) {
            std::cerr << "Warning: Unsupported LAS version " 
                      << (int)g_header.version_major << "." 
                      << (int)g_header.version_minor << std::endl;
        }

        std::cout << "LAS File Header Read successfully." << std::endl;
        std::cout << "Offset to Point Data: " << g_header.offset_to_point_data << std::endl;
        std::cout << "Point Data Record Format: " << (int)g_header.point_data_record_format << std::endl;
        std::cout << "Number of Point Records: " << g_header.legacy_number_of_point_records << std::endl;
        std::cout << "X Scale: " << g_header.x_scale_factor << ", Offset: " << g_header.x_offset << std::endl;

    } else {
        std::cerr << "Error: Could not read LAS header." << std::endl;
        return false;
    }

    // 2. ポイントデータへの移動
    file.seekg(g_header.offset_to_point_data, std::ios::beg);
    
    // 3. ポイントデータの読み込み
    uint32_t num_points = g_header.legacy_number_of_point_records;
    g_point_cloud_data.reserve(num_points * 3); // XYZの3成分

    LasPoint point;
    for (uint32_t i = 0; i < num_points; ++i) {
        if (file.read(reinterpret_cast<char*>(&point), g_header.point_data_record_length)) {
            // Rawデータを実座標に変換
            GLfloat x = (GLfloat)(point.x_raw * g_header.x_scale_factor + g_header.x_offset);
            GLfloat y = (GLfloat)(point.y_raw * g_header.y_scale_factor + g_header.y_offset);
            GLfloat z = (GLfloat)(point.z_raw * g_header.z_scale_factor + g_header.z_offset);

            // 描画のためにデータを格納
            g_point_cloud_data.push_back(x);
            g_point_cloud_data.push_back(y);
            g_point_cloud_data.push_back(z);
        } else {
            std::cerr << "Warning: Read only " << i << " points out of " << num_points << std::endl;
            break;
        }
    }

    std::cout << "Loaded " << g_point_cloud_data.size() / 3 << " points." << std::endl;
    return true;
}

// キーボードコールバック
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GL_TRUE);
}

// メイン描画ループ
void render(GLFWwindow* window) {
    // 最小/最大座標を使って描画範囲を正規化 (ここでは最小限の処理)
    // 実際には、モデルビュー行列/プロジェクション行列を使ってカメラを設定します。
    
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    // 簡易的なカメラ設定: 0,0,0の点群をZ軸から少し引いた位置から見る
    glTranslatef(0.0f, 0.0f, -((GLfloat)(g_header.max_x - g_header.min_x) * 2.0f)); 
    glRotatef(-30.0f, 1.0f, 0.0f, 0.0f); // X軸周りに-30度回転して上から見下ろす
    
    // 点群を原点に移動 (中心化)
    GLfloat center_x = (GLfloat)(g_header.min_x + g_header.max_x) / 2.0f;
    GLfloat center_y = (GLfloat)(g_header.min_y + g_header.max_y) / 2.0f;
    GLfloat center_z = (GLfloat)(g_header.min_z + g_header.max_z) / 2.0f;
    glTranslatef(-center_x, -center_y, -center_z);

    // 点群の描画
    if (!g_point_cloud_data.empty()) {
        glPointSize(1.0f); // 点のサイズ
        glColor3f(1.0f, 1.0f, 1.0f); // 白色で描画
        glEnableClientState(GL_VERTEX_ARRAY);
        glVertexPointer(3, GL_FLOAT, 0, g_point_cloud_data.data());
        glDrawArrays(GL_POINTS, 0, g_point_cloud_data.size() / 3);
        glDisableClientState(GL_VERTEX_ARRAY);
    }
}

// ウィンドウサイズ変更コールバック
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    // 視錐台の設定 (Perspective)
    // 描画範囲は点群のサイズに応じて調整する必要がありますが、ここでは簡易的に90度に設定
    GLfloat aspect_ratio = (GLfloat)width / (GLfloat)height;
    glFrustum(-aspect_ratio, aspect_ratio, -1.0, 1.0, 1.0, 10000.0);
    glMatrixMode(GL_MODELVIEW);
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <path_to_las_file>" << std::endl;
        return -1;
    }

    // LASファイルの読み込み
    if (!loadLasFile(argv[1])) {
        return -1;
    }

    // GLFWの初期化
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }

    // ウィンドウの設定
    GLFWwindow* window = glfwCreateWindow(800, 600, "LAS Point Cloud Visualizer", NULL, NULL);
    if (!window) {
        std::cerr << "Failed to open GLFW window." << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetKeyCallback(window, key_callback);
    
    // GLEWの初期化
    glewExperimental = GL_TRUE; // コアプロファイルでも最新機能を使う
    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW" << std::endl;
        glfwTerminate();
        return -1;
    }

    // OpenGLの基本設定
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f); // 背景を黒に近いグレーに

    // 最初のビューポート設定
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    framebuffer_size_callback(window, width, height);

    // メインループ
    while (!glfwWindowShouldClose(window)) {
        render(window);
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // 終了処理
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}