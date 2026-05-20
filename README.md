# Ethereum Transaction Graph Engine: High-Performance CSR Framework

Một công cụ xử lý đồ thị hiệu năng cao (HPC Graph Engine) viết bằng C++, được thiết kế chuyên biệt để nạp, lưu trữ và duyệt mạng lưới giao dịch quy mô lớn (Large-Scale Networks). Dự án được thử nghiệm trên tập dữ liệu phishing của Ethereum gồm **2.9 triệu thực thể (Nodes)** và **13.5 triệu liên kết giao dịch (Edges)**.

## Kiến trúc tối ưu hóa phần cứng (Hardware-Aware Architecture)

Hệ thống áp dụng triệt để các kỹ thuật tối ưu tính toán hệ thống sau nhằm vắt kiệt hiệu năng phần cứng:

* **Lưu trữ dạng CSR (Compressed Sparse Row):** Toàn bộ đồ thị được ép phẳng thành 3 mảng một chiều dẹt liên tục trong bộ nhớ (`nodes`, `edges`, `weights`). Đạt mật độ lưu trữ dữ liệu tối đa (Maximal Cache Locality), cho phép CPU nạp trước dữ liệu tuần tự (Hardware Prefetching).
* **Kỹ thuật Dựng đồ thị Hai bước (Two-Pass Parsing):** Quét qua dữ liệu thô một lần để đếm bậc ra (Out-degree) và tính toán chính xác kích thước vùng nhớ cần cấp phát trước khi điền dữ liệu. Loại bỏ hoàn toàn chi phí tái cấp phát động (Zero Reallocation Overhead).
* **Bộ lọc Bloom tăng tốc truy vấn (Bloom Filter Accelerated):** Tích hợp bộ lọc Bloom tùy chỉnh sử dụng các toán tử thao tác bit mức thấp (`1ULL << bit_pos`) để kiểm tra nhanh sự tồn tại của cạnh, loại bỏ chi phí thực hiện tìm kiếm nhị phân `std::lower_bound` không cần thiết.
* **Thuật toán Duyệt song song & Lock-Free (OpenMP & CAS):** Song song hóa việc dựng đồ thị và duyệt BFS. Để giải quyết tranh chấp trạng thái đã ghé thăm giữa các luồng mà không phải dùng cơ chế khóa (Mutex Lock) gây thắt nút cổ chai, hệ thống sử dụng hàm nguyên tử mức phần cứng `__sync_bool_compare_and_swap`.

## Kết quả Benchmark (Thực nghiệm Hệ thống)

**Đặc tả Dữ liệu & Môi trường:**
* **Định dạng nạp:** Binary Block-read (Không qua ép kiểu/parsing)
* **Kích thước Dataset:** 155.08 MB
* **Quy mô Đồ thị:** 2,973,489 đỉnh (Nodes) và 13,551,303 cạnh (Edges).

| Giai đoạn Xử lý (Pipeline Stage) | Thời gian thực thi (Execution Time) | Phân tích Kỹ thuật (Technical Note) |
| :--- | :--- | :--- |
| **1. I/O Binary Loading** | `302.45 ms` | Zero-parsing I/O. Nạp toàn bộ khối dữ liệu 155MB vào bộ nhớ chỉ với một thao tác hệ thống (System call). |
| **2. Topology Scan** | `5.74 ms` | Sử dụng chỉ thị `OpenMP Reduction` quét song song 13.5 triệu cạnh tận dụng toàn bộ nhân CPU. |
| **3. CSR Graph Construction** | `427.97 ms` | Xây dựng đồ thị tĩnh dạng mảng 1D (Flattened arrays) bằng kỹ thuật Two-pass parsing, loại bỏ hoàn toàn chi phí tái cấp phát động (Dynamic reallocation). |
| **4. Multi-threaded BFS Tracing** | `139.00 ms` | Duyệt theo chiều rộng (BFS) khởi nguồn từ một Node gốc, truy vết thành công mạng lưới **1,068,854** ví liên đới bằng cơ chế Lock-free nguyên tử (Atomic CAS). |

## Hướng dẫn biên dịch (Build Instructions)

Dự án yêu cầu trình biên dịch hỗ trợ OpenMP (GCC hoặc Clang):

```bash
# Cấu hình biên dịch Release với cờ tối ưu hóa cao nhất
cmake -B build -DCMAKE_BUILD_TYPE=Release

# Biên dịch ứng dụng
cmake --build build -j

# Khởi chạy bộ đo đạc hiệu năng đồ thị
./build/graph_benchmark
