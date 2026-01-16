#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <random>
#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <unordered_set>
using namespace std;

// Enum for attribute selection criterion
enum Criterion { IG, IGR, NWIG };

// Each example = one row of dataset (attributes + class label)
struct Example {
    vector<string> attributes;
    string label;
};

// Decision tree node structure
struct TreeNode {
    string attribute;
    bool isLeaf;
    string label;
    int attrIndex;
    unordered_map<string, TreeNode*> children;

    TreeNode() : isLeaf(false), attrIndex(-1) {}
};

class DecisionTree {
public:
    Criterion criterion;
    int maxDepth;
    TreeNode* root = nullptr;
    string majorityClass = "unknown";

    DecisionTree(Criterion crit, int maxD) : criterion(crit), maxDepth(maxD) {}

    string mostCommonLabel(const vector<const Example*>& data) const {
        unordered_map<string, int> freq;
        for (const auto* ex : data) freq[ex->label]++;
        string majority;
        int maxCount = -1;
        for (const auto& [label, count] : freq)
            if (count > maxCount) maxCount = count, majority = label;
        return majority;
    }

    double entropy(const vector<const Example*>& data) {
        unordered_map<string, int> classCounts;
        for (const auto* ex : data) classCounts[ex->label]++;
        double ent = 0.0;
        int total = data.size();
        for (const auto& [label, count] : classCounts) {
            double p = (double)count / total;
            ent -= p * log2(p);
        }
        return ent;
    }

    double informationGain(const vector<const Example*>& data, int attrIndex) {
        double baseEntropy = entropy(data);
        unordered_map<string, vector<const Example*>> partitions;
        for (const auto* ex : data)
            partitions[ex->attributes[attrIndex]].push_back(ex);
        double weightedEntropy = 0.0;
        for (const auto& [val, subset] : partitions) {
            double p = (double)subset.size() / data.size();
            weightedEntropy += p * entropy(subset);
        }
        return baseEntropy - weightedEntropy;
    }

    double informationGainRatio(const vector<const Example*>& data, int attrIndex) {
        double ig = informationGain(data, attrIndex);
        unordered_map<string, int> counts;
        for (const auto* ex : data) counts[ex->attributes[attrIndex]]++;
        double iv = 0.0;
        int total = data.size();
        for (const auto& [val, count] : counts) {
            double p = (double)count / total;
            iv -= p * log2(p);
        }
        return iv == 0 ? 0 : ig / iv;
    }

    double normalizedWeightedIG(const vector<const Example*>& data, int attrIndex) {
        double ig = informationGain(data, attrIndex);
        unordered_set<string> uniqueVals;
        for (const auto* ex : data) uniqueVals.insert(ex->attributes[attrIndex]);
        int k = uniqueVals.size(), n = data.size();
        double norm = log2(k + 1), penalty = 1.0 - ((double)(k - 1) / n);
        return (ig / norm) * penalty;
    }

    int getBestAttribute(const vector<const Example*>& data, const vector<int>& attrIndices) {
        double bestScore = -1e9;
        int bestAttr = attrIndices[0];
        for (int attr : attrIndices) {
            double score = (criterion == IG) ? informationGain(data, attr) :
                           (criterion == IGR) ? informationGainRatio(data, attr) :
                                                normalizedWeightedIG(data, attr);
            if (score > bestScore) bestScore = score, bestAttr = attr;
        }
        return bestAttr;
    }

    TreeNode* buildTree(const vector<const Example*>& data, int depth, const vector<int>& attrIndices) {
        TreeNode* node = new TreeNode();
        if (data.empty() || attrIndices.empty() || (maxDepth && depth == maxDepth)) {
            node->isLeaf = true;
            node->label = mostCommonLabel(data);
            return node;
        }
        bool allSame = all_of(data.begin(), data.end(), [&](const Example* e) { return e->label == data[0]->label; });
        if (allSame) {
            node->isLeaf = true;
            node->label = data[0]->label;
            return node;
        }

        int bestAttr = getBestAttribute(data, attrIndices);
        node->attrIndex = bestAttr;
        node->attribute = "attr" + to_string(bestAttr);
        vector<int> newAttrIndices;
        for (int i : attrIndices) if (i != bestAttr) newAttrIndices.push_back(i);

        unordered_map<string, vector<const Example*>> partitions;
        for (const auto* ex : data)
            partitions[ex->attributes[bestAttr]].push_back(ex);

        for (const auto& [val, subset] : partitions) {
            node->children[val] = buildTree(subset, depth + 1, newAttrIndices);
        }

        return node;
    }

    void train(const vector<Example>& trainingData) {
        vector<const Example*> dataPtrs;
        for (const auto& ex : trainingData) dataPtrs.push_back(&ex);
        vector<int> attrIndices(trainingData[0].attributes.size());
        iota(attrIndices.begin(), attrIndices.end(), 0);
        majorityClass = mostCommonLabel(dataPtrs);
        root = buildTree(dataPtrs, 0, attrIndices);
    }

    string predict(const Example& example) const {
        TreeNode* node = root;
        while (!node->isLeaf) {
            string val = example.attributes[node->attrIndex];
            if (node->children.count(val)) node = node->children.at(val);
            else return majorityClass;
        }
        return node->label;
    }

    void clearNode(TreeNode* node) {
        if (!node) return;
        for (auto& [_, child] : node->children) clearNode(child);
        delete node;
    }

    void clear() {
        clearNode(root);
        root = nullptr;
    }

    int countNodes(TreeNode* node) const {
        if (!node) return 0;
        int count = 1;
        for (const auto& [_, child] : node->children)
            count += countNodes(child);
        return count;
    }

    int computeDepth(TreeNode* node) const {
        if (!node || node->isLeaf) return 0;
        int maxDepthChild = 0;
        for (const auto& [_, child] : node->children)
            maxDepthChild = max(maxDepthChild, computeDepth(child));
        return 1 + maxDepthChild;
    }
};

// === Load dataset ===
vector<Example> loadDataset(const string& filename, bool isIris) {
    ifstream file(filename);
    vector<Example> dataset;
    string line;
    if (isIris) getline(file, line); // skip header
    while (getline(file, line)) {
        if (line.empty()) continue;
        stringstream ss(line);
        string token;
        Example ex;
        while (getline(ss, token, ',')) ex.attributes.push_back(token);
        if (!ex.attributes.empty()) {
            if (isIris) ex.attributes.erase(ex.attributes.begin()); // remove ID
            ex.label = ex.attributes.back(); ex.attributes.pop_back();
            dataset.push_back(ex);
        }
    }
    return dataset;
}

// === Main Experiment Runner ===
int main(int argc, char* argv[]) {
    if (argc != 3) {
        cerr << "Usage: ./decision_tree <criterion> <maxDepth>\n";
        return 1;
    }

    string criterionStr = argv[1];
    int maxDepth = stoi(argv[2]);
    Criterion criterion;

    if (criterionStr == "IG") criterion = IG;
    else if (criterionStr == "IGR") criterion = IGR;
    else if (criterionStr == "NWIG") criterion = NWIG;
    else {
        cerr << "Invalid criterion. Use IG, IGR, or NWIG\n";
        return 1;
    }

    vector<pair<string, bool>> datasets = {
        {"iris.csv", true},     // (filename, isIris)
        {"adult.data", false}
    };

    mt19937 rng(random_device{}());

    for (auto& [filename, isIris] : datasets) {
        vector<Example> dataset = loadDataset(filename, isIris);
        string datasetName = isIris ? "iris" : "adult";

        double totalAcc = 0, totalNodes = 0, totalDepth = 0;
        for (int run = 0; run < 20; ++run) {
            shuffle(dataset.begin(), dataset.end(), rng);
            int splitIdx = dataset.size() * 0.8;
            vector<Example> train(dataset.begin(), dataset.begin() + splitIdx);
            vector<Example> test(dataset.begin() + splitIdx, dataset.end());

            DecisionTree tree(criterion, maxDepth);
            tree.train(train);

            int correct = 0;
            for (const auto& ex : test)
                if (tree.predict(ex) == ex.label) correct++;

            double acc = (double)correct / test.size();
            totalAcc += acc;
            totalNodes += tree.countNodes(tree.root);
            totalDepth += tree.computeDepth(tree.root);
            tree.clear();
        }

        double avgAcc = totalAcc / 20;
        double avgNodes = totalNodes / 20;
        double avgDepth = totalDepth / 20;

        cout << "Dataset: " << datasetName << " | Criterion: " << criterionStr << " | MaxDepth: " << maxDepth << "\n";
        cout << "  Average Accuracy: " << avgAcc * 100 << "%\n";
        cout << "  Average Nodes: " << avgNodes << "\n";
        cout << "  Average Depth: " << avgDepth << "\n\n";

        // Write to CSV
        string csvFile = "results_" + datasetName + "_" + criterionStr + ".csv";
        bool writeHeader = false;
        ifstream check(csvFile);
        if (!check.good()) writeHeader = true;
        check.close();

        ofstream log(csvFile, ios::app);
        if (writeHeader) {
            log << "MaxDepth,AvgAccuracy,AvgNodes,AvgTreeDepth\n";
        }
        log << maxDepth << "," << avgAcc << "," << avgNodes << "," << avgDepth << "\n";
        log.close();
    }
    return 0;
}
