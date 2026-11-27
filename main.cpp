#include "httplib.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <queue>
#include <algorithm>
#include <chrono>

using namespace std;

// 단어와 빈도수
struct WordData {
    string word;
    int freq;
};

// 빈도수가 낮은 단어가 Heap의 맨 위에 오도록 설정
struct Compare {
    bool operator()(WordData a, WordData b) {
        if (a.freq != b.freq)
            return a.freq > b.freq;

        return a.word < b.word;
    }
};

// Trie의 각 노드
struct TrieNode {
    TrieNode* children[26];
    bool isEnd;
    string word;
    int freq;

    TrieNode() {
        isEnd = false;
        word = "";
        freq = 0;

        for (int i = 0; i < 26; i++)
            children[i] = nullptr;
    }
};

// Trie 자료구조
class Trie {
private:
    TrieNode* root;

    // 해당 노드 아래의 단어들을 탐색
    void dfs(TrieNode* node,
             priority_queue<WordData, vector<WordData>, Compare>& heap) {

        if (node == nullptr) return;

        if (node->isEnd) {
            heap.push({node->word, node->freq});

            if (heap.size() > 10)
                heap.pop();
        }

        for (int i = 0; i < 26; i++)
            dfs(node->children[i], heap);
    }

    // 메모리 정리
    void deleteNodes(TrieNode* node) {
        if (node == nullptr) return;

        for (int i = 0; i < 26; i++)
            deleteNodes(node->children[i]);

        delete node;
    }

public:
    Trie() {
        root = new TrieNode();
    }

    ~Trie() {
        deleteNodes(root);
    }

    // 단어를 Trie에 삽입
    void insert(string word, int freq) {
        TrieNode* current = root;

        for (int i = 0; i < word.length(); i++) {
            int index = word[i] - 'a';

            if (current->children[index] == nullptr)
                current->children[index] = new TrieNode();

            current = current->children[index];
        }

        current->isEnd = true;
        current->word = word;
        current->freq = freq;
    }

    // Prefix에 해당하는 단어 최대 10개 검색
    vector<WordData> autocomplete(string prefix) {
        TrieNode* current = root;

        for (int i = 0; i < prefix.length(); i++) {
            int index = prefix[i] - 'a';

            if (index < 0 || index >= 26)
                return {};

            if (current->children[index] == nullptr)
                return {};

            current = current->children[index];
        }

        priority_queue<WordData, vector<WordData>, Compare> heap;

        dfs(current, heap);

        vector<WordData> results;

        while (!heap.empty()) {
            results.push_back(heap.top());
            heap.pop();
        }

        reverse(results.begin(), results.end());

        return results;
    }
};

// Vector를 이용한 선형 검색
vector<WordData> searchVector(
    const vector<WordData>& dataset, string prefix) {

    priority_queue<WordData, vector<WordData>, Compare> heap;

    for (int i = 0; i < dataset.size(); i++) {
        string word = dataset[i].word;

        if (word.find(prefix) == 0) {
            heap.push(dataset[i]);

            if (heap.size() > 10)
                heap.pop();
        }
    }

    vector<WordData> results;

    while (!heap.empty()) {
        results.push_back(heap.top());
        heap.pop();
    }

    reverse(results.begin(), results.end());

    return results;
}

// 단어를 소문자로 변환하고 알파벳만 남기기
string cleanWord(string word) {
    string result = "";

    for (char c : word) {
        if (c >= 'A' && c <= 'Z')
            result += c + 32;
        else if (c >= 'a' && c <= 'z')
            result += c;
    }

    return result;
}

// CSV 파일에서 데이터 불러오기
vector<WordData> loadDataset(string filename) {
    ifstream file(filename);
    vector<WordData> dataset;
    string line;

    if (!file.is_open()) {
        cout << "CSV file not found!\n";
        return dataset;
    }

    while (getline(file, line)) {
        stringstream ss(line);
        vector<string> columns;
        string value;

        while (getline(ss, value, ','))
            columns.push_back(value);

        string word;
        string frequency;

        if (columns.size() >= 4) {
            word = cleanWord(columns[1]);
            frequency = columns[3];
        }
        else if (columns.size() >= 2) {
            word = cleanWord(columns[0]);
            frequency = columns[1];
        }
        else {
            continue;
        }

        // 빈도수가 숫자인지 확인
        if (word.empty() || frequency.empty())
            continue;

        if (frequency.back() == '\r')
            frequency.pop_back();

        bool valid = true;

        for (char c : frequency) {
            if (c < '0' || c > '9')
                valid = false;
        }

        if (!valid) continue;

        int freq = stoi(frequency);

        // 중복 단어의 빈도수 합산
        bool found = false;

        for (int i = 0; i < dataset.size(); i++) {
            if (dataset[i].word == word) {
                dataset[i].freq += freq;
                found = true;
                break;
            }
        }

        if (!found)
            dataset.push_back({word, freq});
    }

    return dataset;
}

// Trie와 Vector 검색 속도 비교
void runBenchmark(const vector<WordData>& dataset) {
    vector<int> sizes = {500, 1000, 2500, 4000, 5000};

    vector<string> prefixes = {
        "a", "ap", "app", "the", "com",
        "pro", "st", "in", "re", "un",
        "wh", "sh", "ch", "tr", "pl",
        "ex", "de", "con", "per", "str"
    };

    ofstream file("benchmark_results.csv");

    file << "DatasetSize,BuildTime,TrieSearch,VectorSearch\n";

    cout << "\nDataset Size | Build(ms) | Trie(ms) | Vector(ms)\n";

    int repeats = 100;

    for (int size : sizes) {
        if (size > dataset.size())
            continue;

        // 작은 데이터셋 생성
        vector<WordData> subDataset(
            dataset.begin(), dataset.begin() + size
        );

        // Trie 생성 및 삽입 시간 측정
        auto start = chrono::high_resolution_clock::now();

        Trie trie;

        for (auto item : subDataset)
            trie.insert(item.word, item.freq);

        auto end = chrono::high_resolution_clock::now();

        double buildTime =
            chrono::duration<double, milli>(end - start).count();

        // Trie 검색 시간
        start = chrono::high_resolution_clock::now();

        for (int i = 0; i < repeats; i++) {
            for (string prefix : prefixes)
                trie.autocomplete(prefix);
        }

        end = chrono::high_resolution_clock::now();

        double trieTime =
            chrono::duration<double, milli>(end - start).count()
            / (repeats * prefixes.size());

        // Vector 검색 시간
        start = chrono::high_resolution_clock::now();

        for (int i = 0; i < repeats; i++) {
            for (string prefix : prefixes)
                searchVector(subDataset, prefix);
        }

        end = chrono::high_resolution_clock::now();

        double vectorTime =
            chrono::duration<double, milli>(end - start).count()
            / (repeats * prefixes.size());

        cout << size << " | "
             << buildTime << " | "
             << trieTime << " | "
             << vectorTime << "\n";

        file << size << ","
             << buildTime << ","
             << trieTime << ","
             << vectorTime << "\n";
    }

    cout << "\nBenchmark completed!\n";
}

// 메인 함수
int main() {

    // 1. CSV 데이터 불러오기
    vector<WordData> dataset =
        loadDataset("word-freq-top5000.csv");

    if (dataset.empty()) {
        cout << "No data loaded.\n";
        return 1;
    }

    cout << "Loaded " << dataset.size() << " words.\n";

    // 2. 성능 비교
    runBenchmark(dataset);

    // 3. 전체 단어를 Trie에 삽입
    Trie fullTrie;

    for (auto item : dataset)
        fullTrie.insert(item.word, item.freq);

    // 4. 웹 서버 실행
    httplib::Server server;

    // 메인 웹페이지
    server.Get("/", [](const httplib::Request& req,
                       httplib::Response& res) {

        ifstream file("index.html");
        stringstream buffer;

        buffer << file.rdbuf();

        res.set_content(buffer.str(), "text/html");
    });

    // 검색 요청 처리
    server.Get("/search", [&fullTrie](
        const httplib::Request& req,
        httplib::Response& res) {

        string prefix = "";

        if (req.has_param("q"))
            prefix = cleanWord(req.get_param_value("q"));

        auto start = chrono::high_resolution_clock::now();

        vector<WordData> results;

        if (!prefix.empty())
            results = fullTrie.autocomplete(prefix);

        auto end = chrono::high_resolution_clock::now();

        double time =
            chrono::duration<double, milli>(end - start).count();

        // JSON 결과 만들기
        string json = "{\"time_ms\":" + to_string(time);
        json += ",\"results\":[";

        for (int i = 0; i < results.size(); i++) {
            json += "{\"word\":\"" + results[i].word +
                    "\",\"freq\":" + to_string(results[i].freq) + "}";

            if (i < results.size() - 1)
                json += ",";
        }

        json += "]}";

        res.set_content(json, "application/json");
    });

    cout << "\nWebsite running at port 8080!\n";

    server.listen("0.0.0.0", 8080);

    return 0;
}