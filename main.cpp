#include "Graph_Engine.hpp"
#include <iostream>
#include <fstream>
#include <chrono>
#include <vector>
#include <stdexcept>


std::vector<RawEdge> load_ethereum_binary(const std::string& filepath) {
    std::ifstream file(filepath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        throw std::runtime_error("Không thể mở file: " + filepath);
    }

    std::streamsize file_size = file.tellg();
    std::streamsize edge_count = file_size / sizeof(RawEdge);
    file.seekg(0, std::ios::beg);

    std::cout << "=> Kích thước file: " << file_size / (1024.0 * 1024.0) << " MB\n";
    std::cout << "=> Số lượng cạnh: " << edge_count << " giao dịch. Đang nạp...\n";

    std::vector<RawEdge> edges(edge_count);
    if (!file.read(reinterpret_cast<char*>(edges.data()), file_size)) {
        throw std::runtime_error("Lỗi I/O trong quá trình đọc file nhị phân.");
    }
    return edges;
}

int main() {
    std::cout << "==========================================\n";
    std::cout << " ETHEREUM TRANSACTION GRAPH ANALYZER \n";
    std::cout << "==========================================\n";

    // 1. ĐỌC DỮ LIỆU I/O (ZERO-PARSING)
    std::cout << "1. Đang nạp dữ liệu từ file nhị phân...\n";
    std::vector<RawEdge> raw_data;
    
    auto start_read = std::chrono::high_resolution_clock::now();
    try {
        raw_data = load_ethereum_binary("ethereum_edges.bin"); 
    } catch (const std::exception& e) {
        std::cerr << "LỖI FATAL: " << e.what() << std::endl;
        return 1;
    }
    auto end_read = std::chrono::high_resolution_clock::now();
    std::cout << "=> Đọc xong mảng " << raw_data.size() << " phần tử trong " 
              << std::chrono::duration<double, std::milli>(end_read - start_read).count() << " ms.\n\n";

    // 2. TÌM NUM_NODES CỰC NHANH VỚI OPENMP REDUCTION
    std::cout << "2. Phân tích cấu trúc Topology...\n";
    uint32_t max_node_id = 0;
    auto start_scan = std::chrono::high_resolution_clock::now();
    
    // Dùng đa luồng phần cứng để tìm Node ID lớn nhất
    #pragma omp parallel for reduction(max:max_node_id)
    for (size_t i = 0; i < raw_data.size(); ++i) {
        if (raw_data[i].u > max_node_id) max_node_id = raw_data[i].u;
        if (raw_data[i].v > max_node_id) max_node_id = raw_data[i].v;
    }
    
    auto end_scan = std::chrono::high_resolution_clock::now();
    uint32_t NUM_NODES = max_node_id + 1;
    std::cout << "=> Tìm thấy " << NUM_NODES << " đỉnh trong " 
              << std::chrono::duration<double, std::milli>(end_scan - start_scan).count() << " ms.\n\n";


    // 3. KHỞI TẠO GRAPH ENGINE (CSR)
    std::cout << "3. Bắt đầu Build cấu trúc CSR Graph...\n";
    GraphEngine engine(NUM_NODES);

    auto start_build = std::chrono::high_resolution_clock::now();
    engine.build(raw_data);
    auto end_build = std::chrono::high_resolution_clock::now();
    std::cout << "=> Thời gian ép Graph thành CSR: " 
              << std::chrono::duration<double, std::milli>(end_build - start_build).count() << " ms.\n\n";


    // 4. CHẠY THUẬT TOÁN BFS
    std::cout << "4. Chạy thuật toán BFS truy vết từ đỉnh 0...\n";
    auto start_bfs = std::chrono::high_resolution_clock::now();
    std::vector<uint32_t> dist = engine.bfs(0);
    auto end_bfs = std::chrono::high_resolution_clock::now();
    
    std::cout << "=> Thời gian BFS Multi-threaded: " 
              << std::chrono::duration<double, std::milli>(end_bfs - start_bfs).count() << " ms.\n";

    // Đếm số lượng ví bị nhiễm
    uint32_t infected_wallets = 0;
    #pragma omp parallel for reduction(+:infected_wallets)
    for (size_t i = 0; i < dist.size(); ++i) {
        if (dist[i] != (uint32_t)-1) infected_wallets++;
    }
    std::cout << "=> Phát hiện " << infected_wallets << " ví có liên kết trực tiếp/gián tiếp với ví 0.\n";

    return 0;
}