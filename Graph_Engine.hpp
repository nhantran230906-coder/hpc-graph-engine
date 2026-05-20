#pragma once

#include <iostream>
#include <immintrin.h>
#include <vector>
#include <cstdint>
#include <functional>
#include <immintrin.h>
#include <algorithm>
#include <cmath>
#include <queue>
#include <limits>
#include <omp.h>    // song song hóa

#pragma pack(push, 1)
struct RawEdge {
    uint32_t u;       // Đỉnh nguồn
    uint32_t v;       // Đỉnh đích
    float weight;     // Trọng số (nếu có)
};
#pragma pack (pop)

class GraphEngine{
private:
    // CSR structures
    std::vector<uint32_t> edges;
    std::vector<uint32_t> nodes;
    std::vector<float> weights;

    // Bloom filter 
    std::vector<uint64_t> bloom_filter;
    uint32_t num_nodes;

    // Hash fuction cho bloom filter
    void set_bloom_bit(uint64_t edge_key);
    bool check_bloom_bit(uint64_t edge_key);

    // A* trả về struct có cả dist[] và parent[]
    struct AStarResult{
      std::vector<float> dist;
      std::vector<uint32_t> parent;

        std::vector<uint32_t> get_path(uint32_t target) const{
            std::vector<uint32_t> path;
            for (uint32_t v = target; v != UINT32_MAX; v = parent[v]){
                path.push_back(v);
                if (parent[v] == v) break;
            }
            std::reverse(path.begin(), path.end());
            return path;
        }
    };
public:

    GraphEngine(uint32_t num_nodes);
    
    void build(const std::vector<RawEdge>& raw_data);
    
    bool has_edge(uint32_t u, uint32_t v);

    std::vector<uint32_t> bfs(uint32_t start_node);

    using HeuristicFunc = std::function<float(uint32_t, uint32_t)>;

    AStarResult a_star(uint32_t start_node, uint32_t target_node, HeuristicFunc h);
};



