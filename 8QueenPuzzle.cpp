#include <bits/stdc++.h>
using namespace std;

int N; // Board size

// final config of the board
vector<vector<int>> goalBoard;
// get goal position of a tile
unordered_map<int, pair<int, int>> goalPositionLookUp;
pair<int, int> goalPosition(int value) {
    return goalPositionLookUp[value];
}

// structure of searching node
struct PuzzleState {
    vector<vector<int>> board;
    int g, h;
    PuzzleState* parent;

    PuzzleState(vector<vector<int>> _board, int _g, int _h, PuzzleState* _parent)
        : board(_board), g(_g), h(_h), parent(_parent) {}

    int priorityFunc() const {
        return g + h;
    }
};

// Custom comparator for priority queue (min-heap based on f = g + h)
struct Compare {
    bool operator()(PuzzleState* a, PuzzleState* b) {
        if(a->priorityFunc() > b->priorityFunc()) return true;
        else if(a->h > b->h) return true;
        else return false;
    }
};

// Solvability check
bool isSolvable(const vector<vector<int>>& board) {
    vector<int> flattened;
    int blank_row = 0; // Row where the blank (0) is

    // find the position of blank row and flatten the 2D array into 1D array and skip the blank
    for (int i = 0; i < N; ++i){
        for (int j = 0; j < N; ++j) {
            if (board[i][j] == 0) blank_row = i;
            else flattened.push_back(board[i][j]);
        }
    }
    // count the number of inversions
    int inversions = 0;
    for (int i = 0; i < flattened.size(); ++i) {
        for (int j = i + 1; j < flattened.size(); ++j) {
            if (goalPosition(flattened[i]).first > goalPosition(flattened[j]).first) inversions++;

            else if(goalPosition(flattened[i]).first == goalPosition(flattened[j]).first){
                if(goalPosition(flattened[i]).second > goalPosition(flattened[j]).second) inversions++;
            }
        }
    }

    if (N % 2 == 1){
        // Odd grid: solvable if inversions even
        return inversions % 2 == 0;
    }
    else{
        // Even grid
        int row_from_bottom = N - blank_row;
        if (row_from_bottom % 2 == 0)
            return inversions % 2 == 1;
        else
            return inversions % 2 == 0;
    }
}


// define directions as pairs of two integers- (dx, dy)
vector<pair<int,int>> directions = {{-1,0}, {1,0}, {0,-1}, {0,1}}; // up, down, left, right

// whether the current configuration of the board is goal configuration
bool isGoal(const vector<vector<int>>& board) {
    return board == goalBoard;
}

//serially prints the elements of the current config of the board
string serialize(const vector<vector<int>>& board) {
    string s;
    for (auto& row : board){
        for (auto x : row){
            s += to_string(x) + ",";
        }
    }
    return s;
}

//heuristic function declaration :
int hamming(const vector<vector<int>>& board) {
    int count = 0;
    for (int i = 0; i < N; ++i){
        for (int j = 0; j < N; ++j){
            if (board[i][j] != 0 && board[i][j] != goalBoard[i][j]) count++;
        }
    }
    return count;
}
int manhattan(const vector<vector<int>>& board) {
    int dist = 0;
    for (int i = 0; i < N; ++i){
        for (int j = 0; j < N; ++j){
            if (board[i][j] != 0) {
                int goal_i = goalPosition(board[i][j]).first;
                int goal_j = goalPosition(board[i][j]).second;

                dist += abs(i - goal_i) + abs(j - goal_j);
            }
        }
    }
    return dist;
}
int euclidean(const vector<vector<int>>& board) {
    double dist = 0.0;
    for (int i = 0; i < N; ++i){
        for (int j = 0; j < N; ++j){
            if (board[i][j] != 0) {
                int goal_i = goalPosition(board[i][j]).first;
                int goal_j = goalPosition(board[i][j]).second;
                dist += sqrt((i - goal_i) * (i - goal_i) + (j - goal_j) * (j - goal_j));
            }
        }
    }
    return int(dist);
}
int linearConflict(const vector<vector<int>>& board) {
    int manh = manhattan(board);
    int conflict = 0;

    // Row conflicts
    for (int i = 0; i < N; ++i) {
        vector<int> tiles;
        for (int j = 0; j < N; ++j) {
            int tile = board[i][j];
            if (tile != 0 && goalPosition(tile).first == i){
                // Tile belongs to this row in goal confid
                tiles.push_back(tile);
            }
        }
        // Count inversions among tiles
        for (int x = 0; x < tiles.size(); ++x) {
            for (int y = x+1; y < tiles.size(); ++y) {
                // clearly x < y but if goal(tile(x)) > goal(tile(y)) then inversion
                if (goalPosition(tiles[x]).second > goalPosition(tiles[y]).second) conflict++;
            }
        }
    }
    // Column conflicts
    for (int j = 0; j < N; ++j) {
        vector<int> tiles;
        for (int i = 0; i < N; ++i) {
            int tile = board[i][j];
            if (tile != 0 && goalPosition(tile).second == j){
                // Tile belongs to this column in goal config
                tiles.push_back(tile);
            }
        }
        // Count inversions among tiles
        for (int x = 0; x < tiles.size(); ++x) {
            for (int y = x+1; y < tiles.size(); ++y) {
                //..
                if(goalPosition(tiles[x]).first > goalPosition(tiles[y]).first) conflict++;
            }
        }
    }
    return manh + 2 * conflict;
}

// class of functions
class HeuristicFunc{
    private:
    function<int(const vector<vector<int>>&)> func;
    public:
    HeuristicFunc(const string& heuristicName) {
        if (heuristicName == "hamming") {
            func = hamming;
        } else if (heuristicName == "manhattan") {
            func = manhattan;
        } else if (heuristicName == "euclidean") {
            func = euclidean;
        } else if (heuristicName == "linear_conflict") {
            func = linearConflict;
        } else {
            cerr << "Invalid heuristic!" << endl;
            exit(1);
        }
    }

    int operator()(const vector<vector<int>>& board) const{
        return func(board);
    }
};

// actual function that solves the problem
void solve(const vector<vector<int>>& startBoard, string heuristicName) {
    HeuristicFunc heuristicFunc(heuristicName);

    priority_queue<PuzzleState*, vector<PuzzleState*>, Compare> openList;
    unordered_set<string> closedList;
    int nodes_explored = 0, nodes_expanded = 0;
    PuzzleState* start = new PuzzleState(startBoard, 0, heuristicFunc(startBoard), nullptr);
    openList.push(start);
    nodes_explored++;

    while (!openList.empty()) {
        PuzzleState* current = openList.top();
        openList.pop();
        nodes_expanded ++;

        if (isGoal(current->board)){
            // Found solution
            vector<vector<vector<int>>> path;
            PuzzleState* temp = current;
            while (temp) {
                path.push_back(temp->board);
                temp = temp->parent;
            }
            reverse(path.begin(), path.end());

            cout << "Minimum number of moves = " << path.size() - 1 << endl;
            for (auto& board : path) {
                for (auto& row : board) {
                    for (auto val : row){
                        cout << val << " ";
                    }
                    cout << endl;
                }
                cout << endl;
            }
            cout << "Nodes Explored: " << nodes_explored << endl;
            cout << "Nodes Expanded: " << nodes_expanded << endl;
            return;
        }

        closedList.insert(serialize(current->board));

        // Find blank position
        int x, y;
        for (int i = 0; i < N; ++i){
            for (int j = 0; j < N; ++j){
                if (current->board[i][j] == 0) x = i, y = j;
            }
        }

        // Try all moves
        for (pair<int, int> Pair : directions){

            int nx = x + Pair.first, ny = y + Pair.second;

            if (nx >= 0 && nx < N && ny >= 0 && ny < N) {
                auto newBoard = current->board;
                swap(newBoard[x][y], newBoard[nx][ny]);
                if (closedList.count(serialize(newBoard))) continue;
                PuzzleState* neighbor = new PuzzleState(newBoard, current->g + 1, heuristicFunc(newBoard), current);
                openList.push(neighbor);
                nodes_explored++;
            }
        }
    }
    cout << "No solution found" << endl;
}


int main() {
    cin >> N;
    vector<vector<int>> startBoard(N, vector<int>(N));
    for (int i = 0; i < N; ++i){
        for (int j = 0; j < N; ++j){
            cin >> startBoard[i][j];
        }
    }

    cout<<endl;

    // Generate goal state
    goalBoard = vector<vector<int>>(N, vector<int>(N));
    goalPositionLookUp = unordered_map<int, pair<int,int>>(N);
    for (int i = 0; i < N; ++i){
        for (int j = 0; j < N; ++j){
            //if need a custom goal state replace this with cin>>
            goalBoard[i][j] = (i * N + j + 1) % (N * N);
            //cin>>goalBoard[i][j];
            goalPositionLookUp[goalBoard[i][j]] = make_pair(i, j);
        }
    }

    // check if it is really solvable or not
    if (!isSolvable(startBoard)) {
        cout << "Unsolvable puzzle" << endl;
        return 0;
    }

    // solve
    string heuristicName;
    cout << "Enter heuristic (hamming, manhattan, euclidean, linear_conflict): ";
    cin >> heuristicName;
    solve(startBoard, heuristicName);
    return 0;
}
