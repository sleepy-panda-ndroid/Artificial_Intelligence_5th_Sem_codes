#include <iostream>
#include <vector>
#include <map>
#include <set>
#include <fstream>
#include <sstream>
#include <random>
#include <algorithm>
#include <ctime>
#include <climits>
#include <queue>
#include <filesystem>
namespace fs = std::filesystem;
using namespace std;

typedef pair<set<int>, set<int>> cut;

int n, m;
vector<tuple<int, int, int>> edges;
map<int, vector<pair<int, int>>> adj;
mt19937 rng(time(0));

void read_input(const string& filename) {
    ifstream fin(filename);
    fin >> n >> m;
    edges.clear();
    adj.clear();
    for (int i = 0; i < m; ++i) {
        int u, v, w;
        fin >> u >> v >> w;
        edges.emplace_back(u, v, w);
        adj[u].emplace_back(v, w);
        adj[v].emplace_back(u, w);
    }
    fin.close();
}

int compute_cut(const cut& c) {
    set<int> X = c.first, Y = c.second;
    int cut_weight = 0;
    for (auto [u, v, w] : edges) {
        if ((X.count(u) && Y.count(v)) || (X.count(v) && Y.count(u))) {
            cut_weight += w;
        }
    }
    return cut_weight;
}

cut randomized_cut(int trials = 50) {
    uniform_int_distribution<int> coin(0, 1);
    int max_cut_value = 0;
    cut max_cut;
    for (int t = 0; t < trials; ++t) {
        set<int> X, Y;
        for (int i = 1; i <= n; ++i) {
            int toss = coin(rng);
            if (toss == 1) X.insert(i);
            else Y.insert(i);
        }
        int cut_value = compute_cut({X, Y});
        if (max_cut_value < cut_value) {
            max_cut.first = X;
            max_cut.second = Y;
            max_cut_value = cut_value;
        }
    }
    return max_cut;
}

cut greedy_cut() {
    auto max_edge = *max_element(edges.begin(), edges.end(), [](auto& a, auto& b) {
        return get<2>(a) < get<2>(b);
    });

    set<int> X, Y;
    int u = get<0>(max_edge), v = get<1>(max_edge);
    X.insert(u);
    Y.insert(v);

    for (int i = 1; i <= n; ++i) {
        if (i == u || i == v) continue;
        int wX = 0, wY = 0;
        for (auto [nb, wt] : adj[i]) {
            if (X.count(nb)) wY += wt;
            if (Y.count(nb)) wX += wt;
        }
        if (wX > wY) X.insert(i);
        else Y.insert(i);
    }
    return make_pair(X, Y);
}

cut semi_greedy_cut(double alpha) {
    static random_device rd;
    static mt19937 rng(rd());

    auto max_edge = *max_element(edges.begin(), edges.end(), [](auto& a, auto& b) {
        return get<2>(a) < get<2>(b);
    });

    int u = get<0>(max_edge), v = get<1>(max_edge);
    set<int> X, Y;
    vector<bool> assigned(n + 1, false);
    X.insert(u);
    Y.insert(v);
    assigned[u] = assigned[v] = true;

    int remaining = n - 2;

    while (remaining--) {
        vector<tuple<int, int, int, int>> candidates; // {greedy_value, node, σX, σY}

        int wmin = INT_MAX, wmax = INT_MIN;

        for (int i = 1; i <= n; ++i) {
            if (assigned[i]) continue;

            int sigmaX = 0, sigmaY = 0;
            for (auto [nb, wt] : adj[i]) {
                if (X.count(nb)) sigmaX += wt;
                if (Y.count(nb)) sigmaY += wt;
            }

            int greedy_val = max(sigmaX, sigmaY);
            candidates.emplace_back(greedy_val, i, sigmaX, sigmaY);

            wmin = min({wmin, sigmaX, sigmaY});
            wmax = max({wmax, sigmaX, sigmaY});
        }

        if (candidates.empty()) break;

        double mu = wmin + alpha * (wmax - wmin);

        vector<tuple<int, int, int>> RCL; // {node, σX, σY}
        for (auto& [greedy_val, node, sigmaX, sigmaY] : candidates) {
            if (greedy_val >= mu) {
                RCL.emplace_back(node, sigmaX, sigmaY);
            }
        }

        if (RCL.empty()) break;

        uniform_int_distribution<int> dist(0, (int)RCL.size() - 1);
        auto [chosen, sigmaX, sigmaY] = RCL[dist(rng)];

        assigned[chosen] = true;
        if (sigmaY >= sigmaX) X.insert(chosen);
        else Y.insert(chosen);
    }
    return {X, Y};
}



cut local_search(const cut& initial_cut, int depthLimit = INT_MAX) {
    set<int> X = initial_cut.first;
    set<int> Y = initial_cut.second;

    bool improved = true;
    int depth = 0;

    while (improved && depth < depthLimit) {
        improved = false;
        for (int v = 1; v <= n; ++v) {
            bool in_X = X.count(v);
            bool in_Y = Y.count(v);

            if (in_X || in_Y) {
                int w_now = 0, w_after = 0;
                for (auto [nb, wt] : adj[v]) {
                    if ((in_X && X.count(nb)) || (in_Y && Y.count(nb))) w_after += wt;
                    else w_now += wt;
                }

                if (w_after > w_now) {
                    improved = true;
                    if (in_X) {
                        X.erase(v); Y.insert(v);
                    } 
                    else {
                        Y.erase(v); X.insert(v);
                    }
                }
            } 
            else {
                cout << "Error: " << v << " is in neither X nor Y" << endl;
            }
        }
        ++depth;
    }

    return make_pair(X, Y);
}

cut grasp_cut(int iterations = 20, double alpha = 0.5, int depth_limit = INT_MAX, int early_stop_threshold = 10) {
    int best_cut_value = 0;
    cut best_cut;
    int no_improve = 0;
    for (int i = 0; i < iterations; ++i) {
        cut current_cut = semi_greedy_cut(alpha);
        if (current_cut.first.size() + current_cut.second.size() != n) {
            cout << "Semi-greedy-cut not working"<<endl;
            break;
        }
        cut local_result = local_search(current_cut, depth_limit);
        int cut_value = compute_cut(local_result);
        if (best_cut_value < cut_value) {
            best_cut_value = cut_value;
            best_cut = local_result;
            no_improve = 0;
        }
        else{
            no_improve++;
        }
        if(no_improve > early_stop_threshold){
            cout<<"skipping because of early stop threshold"<<endl;
            break;
        }
    }
    return best_cut;
}
int main(int argc, char* argv[]) {
    if (argc != 2) {
        cerr << "Usage: input folder name not provided" << endl;
        return 1;
    }

    string folder_path = argv[1];
    ofstream fout("graph.csv"); // Replace with your student ID

    if (!fout.is_open()) {
        cerr << "Unable to open csv file" << endl;
        return 1;
    }

    fout << "Graph,|V|,|E|,Simple Randomized,Simple Greedy,Semi-greedy-1,Local search Average,GRASP Best\n";

    for (const auto& entry : fs::directory_iterator(folder_path)) {
        if (entry.is_regular_file() && entry.path().extension() == ".rud") {
            string filename = entry.path().string();  // Full path, including the file name and extension
            string graph_name = entry.path().filename().stem().string();  // File name without extension


            cout << "Processing: " << filename << endl;

            read_input(filename);

            int rand_cut = compute_cut(randomized_cut());
            int greedy = compute_cut(greedy_cut());
            int semi_greedy = compute_cut(semi_greedy_cut(0.5));
            int local = compute_cut(local_search(greedy_cut(), 10));  // Set depth limit if desired
            int grasp = compute_cut(grasp_cut(20, 0.5, 10, 10));       // 20 iterations

            fout << graph_name << "," << n << "," << m << ","
                 << rand_cut << "," << greedy << "," << semi_greedy << ","
                 << local << "," << grasp << "\n";
            cout << graph_name << "," << n << "," << m << ","
                 << rand_cut << "," << greedy << "," << semi_greedy << ","
                 << local << "," << grasp << "\n";
        }
    }

    fout.close();
    cout << "Results written to 2105148.csv" << endl;
    return 0;
}
