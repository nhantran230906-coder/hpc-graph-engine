#include "Graph_Engine.hpp"

GraphEngine::GraphEngine(uint32_t n) : num_nodes(n){
    nodes.resize(num_nodes + 1, 0);
}

// Kỹ thuật 2 - pass parsing  
void GraphEngine::build(const std::vector<RawEdge>& raw_data){

    // Pass 1: đếm bậc ra (Count Out - degree) -> mảng nodes
    for (const auto& edge : raw_data){
        nodes[edge.u]++;
    }

    uint32_t total_edges = 0;
    for (size_t i = 0; i < num_nodes; i++){
        uint32_t degree = nodes[i];
        nodes[i] = total_edges;
        total_edges += degree; 
    }
    nodes[num_nodes] = total_edges; // Mốc chặn sau cùng

    edges.resize(total_edges);
    weights.resize(total_edges);

    double num_bits = -(total_edges * std::log(0.01)) / (std::log(2) * std::log(2));
    uint32_t num_blocks = static_cast<uint32_t>(num_bits / 64) + 1;
    bloom_filter.resize(num_blocks, 0);
    // Pass 2: Điền dữ liệu mảng edges và weights với mảng offset
    std::vector<uint32_t> offsets = nodes;
    for (const auto& edge : raw_data){
        uint32_t insert_pos = offsets[edge.u];

        edges[insert_pos] = edge.v;
        weights[insert_pos] = edge.weight;

        uint64_t edge_key = ((uint64_t)edge.u << 32) | edge.v;
        set_bloom_bit(edge_key);

        offsets[edge.u]++;
    }

    #pragma omp parallel
    {
        std::vector<std::pair<uint32_t, float>> temp;
        #pragma omp for schedule(dynamic, 1024)
        for (size_t i = 0; i < num_nodes; i++){
            uint32_t start = nodes[i];
            uint32_t end = nodes[i+1];

            if (end  > start){
                temp.clear();
                for (uint32_t j = start; j < end; j++){
                    temp.push_back({edges[j], weights[j]});
                }
                std::sort(temp.begin(), temp.end());
                for (uint32_t j = start; j < end; j++){
                    edges[j] = temp[j - start].first;
                    weights[j] = temp[j - start].second;
                }
            }
        }
    }
}

// Kỹ thuật bitset
void GraphEngine::set_bloom_bit(uint64_t edge_key){
    // Tìm đúng thùng chứa (chia 64)
    uint32_t bucket = (edge_key >> 6) % bloom_filter.size();
    // Tìm vị trí bit trong thùng đó
    uint32_t bit_pos = edge_key & 63;
    bloom_filter[bucket] |= (1ULL << bit_pos);
}


// Check tại bit_pos có đang bật bit = 1 không?
bool GraphEngine::check_bloom_bit(uint64_t edge_key){
    uint32_t bucket = (edge_key >> 6) % bloom_filter.size();
    uint32_t bit_pos = edge_key & 63;
    return (bloom_filter[bucket] & (1ULL << bit_pos)) != 0;
}

bool GraphEngine::has_edge(uint32_t u, uint32_t v){
    if (u >= num_nodes) return false;
    
    uint64_t edge_key = ((uint64_t)u << 32 | v);

    if (!check_bloom_bit(edge_key)){
        return false;
    }

    uint32_t start = nodes[u];
    uint32_t end = nodes[u + 1];

    auto it = std::lower_bound(edges.begin() + start, edges.begin() + end, v);

    if (it != (edges.begin() + end) && *it == v){
        return true;
    }

    return false;
}

std::vector<uint32_t> GraphEngine::bfs(uint32_t start_node){
    std::vector<uint32_t> dist(num_nodes, -1);
    std::vector<uint32_t> current_frontier, next_frontier;
    std::vector<uint8_t> visited(num_nodes, 0);

    dist[start_node] = 0;
    current_frontier.push_back(start_node);
    visited[start_node] = 1;
    while (!current_frontier.empty()){
        #pragma omp parallel
        {
            std::vector<uint32_t> local_next; 
            #pragma omp for schedule (dynamic, 1024)
            for (auto x : current_frontier){
                for (size_t i = nodes[x]; i < nodes[x + 1]; i++){
                    
                    uint32_t neighbor = edges[i];
                    if (visited[neighbor] == 0 && __sync_bool_compare_and_swap(&visited[neighbor], 0, 1)){
                        dist[neighbor] = dist[x] + 1;
                        local_next.push_back(neighbor);
                    }
                }
            }
            #pragma omp critical
            {
                next_frontier.insert(next_frontier.end(), local_next.begin(), local_next.end());
            }
        }
        current_frontier.swap(next_frontier);
        next_frontier.clear();
    }
    return dist;
}

GraphEngine::AStarResult GraphEngine::a_star(uint32_t start_node, uint32_t target_node, HeuristicFunc h){

    // Khởi tạo mảng vô cực
    const float INF = std::numeric_limits<float>::infinity();
    AStarResult result;

    result.dist.assign(num_nodes, INF);
    result.parent.assign(num_nodes, UINT32_MAX);
    result.dist[start_node] = 0.0f;

    using P = std::pair <float, uint32_t>;
    std::priority_queue<P,std::vector<P>, std::greater<P>> pq;
    pq.push({0.0f + h(start_node, target_node) , start_node});


    while (!pq.empty()){
        auto  [current_f, u] = pq.top(); pq.pop();

        if (current_f > result.dist[u] + h(u, target_node)) continue;
        
        if (u == target_node) return result;

        uint32_t start = nodes[u];
        uint32_t end = nodes[u+1];

        for (uint32_t i = start; i < end; ++i){
            uint32_t v = edges[i];
            float w = weights[i];

            if (result.dist[v] > result.dist[u] + w){
                result.dist[v] = result.dist[u] + w;
                result.parent[v] = u;
                pq.push({result.dist[v] + h(v, target_node), v});
            }
        }
    }
    return result;
}
