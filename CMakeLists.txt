cmake_minimum_required(VERSION 3.15)
project(EthereumGraphAnalyzer VERSION 1.0 LANGUAGES CXX)

# 1. THIẾT LẬP CHUẨN C++
set(CMAKE_CXX_STANDARD 17) # Sử dụng C++17 (hỗ trợ tốt các thư viện chuẩn hiện đại)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 2. TÌM KIẾM THƯ VIỆN ĐA LUỒNG (OPENMP)
find_package(OpenMP REQUIRED)

# 3. CẤU HÌNH CỜ TỐI ƯU HÓA (HPC FLAGS)
# Đặt Release làm chế độ mặc định để luôn chạy ở tốc độ cao nhất
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Choose the type of build." FORCE)
endif()

# Thiết lập cờ riêng cho GCC hoặc Clang
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    # -O3: Bật toàn bộ các cơ chế tối ưu hóa tốc độ cao nhất của trình biên dịch
    # -march=native: Sinh mã máy tối ưu riêng cho kiến trúc CPU đang chạy (Mở khóa AVX/AVX2 cho <immintrin.h>)
    # -ffast-math: Tối ưu hóa phép tính số thực floating-point (phù hợp cho mảng weights)
    # -Wall -Wextra: Bật các cảnh báo để code chặt chẽ hơn
    set(CMAKE_CXX_FLAGS_RELEASE "-O3 -march=native -ffast-math -Wall -Wextra")
endif()

# 4. KHỞI TẠO FILE THỰC THI (EXECUTABLE)
# Lưu ý: Sửa 'Graph_Engine.cpp' thành tên file .cpp chứa phần triển khai (implementation) thực tế của bạn
add_executable(graph_benchmark 
    main.cpp 
    Graph_Engine.cpp 
)

# 5. LIÊN KẾT THƯ VIỆN (LINKING)
# Gắn OpenMP vào target để kích hoạt các chỉ thị #pragma omp
target_link_libraries(graph_benchmark PUBLIC OpenMP::OpenMP_CXX)