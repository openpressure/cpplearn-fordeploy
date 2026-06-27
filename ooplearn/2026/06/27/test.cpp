#include <array>
#include <iomanip>
#include <iostream>
#include <memory>
#include <queue>
#include <string>
#include <vector>

class compress_this {
private:
    struct AdjacentRun {
        unsigned char value;
        std::size_t length;
    };

    struct Node {
        unsigned char value;
        int frequency;
        unsigned char minValue;
        Node* left;
        Node* right;

        Node(unsigned char inputValue, int inputFrequency)
            : value(inputValue),
              frequency(inputFrequency),
              minValue(inputValue),
              left(nullptr),
              right(nullptr) {}

        Node(Node* leftNode, Node* rightNode)
            : value(0),
              frequency(leftNode->frequency + rightNode->frequency),
              minValue(leftNode->minValue < rightNode->minValue ? leftNode->minValue : rightNode->minValue),
              left(leftNode),
              right(rightNode) {}

        bool isLeaf() const {
            return left == nullptr && right == nullptr;
        }
    };

    struct NodeCompare {
        bool operator()(const Node* lhs, const Node* rhs) const {
            if (lhs->frequency != rhs->frequency) {
                return lhs->frequency > rhs->frequency;
            }

            return lhs->minValue > rhs->minValue;
        }
    };

    std::array<int, 128> frequencies{};
    std::array<std::string, 128> huffmanCodes{};
    std::vector<AdjacentRun> adjacentRuns;
    std::vector<std::unique_ptr<Node>> nodeStorage;
    std::string inputData;
    std::string compressedBits;
    std::string errorMessage;

    void reset() {
        isCompressed = false;
        compressRatio = 0.0;
        originalBytes = 0;
        originalBits = 0;
        compressedBitsCount = 0;
        savedBits = 0;
        uniqueSymbolCount = 0;
        treeNodeCount = 0;
        adjacentRunCount = 0;
        longestRunLength = 0;

        frequencies.fill(0);
        huffmanCodes.fill("");
        adjacentRuns.clear();
        nodeStorage.clear();
        inputData.clear();
        compressedBits.clear();
        errorMessage.clear();
    }

    bool checkAsciiOnly(const std::string& data) {
        for (unsigned char ch : data) {
            if (ch > 127) {
                errorMessage = "ASCII 범위를 벗어난 데이터가 포함되어 압축을 거부했습니다.";
                return false;
            }
        }

        return true;
    }

    Node* makeLeaf(unsigned char value, int frequency) {
        nodeStorage.push_back(std::make_unique<Node>(value, frequency));
        return nodeStorage.back().get();
    }

    Node* makeParent(Node* left, Node* right) {
        nodeStorage.push_back(std::make_unique<Node>(left, right));
        return nodeStorage.back().get();
    }

    Node* buildHuffmanTree() {
        std::priority_queue<Node*, std::vector<Node*>, NodeCompare> pq;

        for (int i = 0; i < static_cast<int>(frequencies.size()); ++i) {
            if (frequencies[i] > 0) {
                pq.push(makeLeaf(static_cast<unsigned char>(i), frequencies[i]));
                ++uniqueSymbolCount;
            }
        }

        if (pq.empty()) {
            return nullptr;
        }

        while (pq.size() > 1) {
            Node* left = pq.top();
            pq.pop();

            Node* right = pq.top();
            pq.pop();

            pq.push(makeParent(left, right));
        }

        treeNodeCount = nodeStorage.size();
        return pq.top();
    }

    void buildAdjacentRunMetrics() {
        if (inputData.empty()) {
            return;
        }

        unsigned char currentValue = static_cast<unsigned char>(inputData[0]);
        std::size_t currentLength = 1;

        for (std::size_t i = 1; i < inputData.size(); ++i) {
            unsigned char ch = static_cast<unsigned char>(inputData[i]);

            if (ch == currentValue) {
                ++currentLength;
            } else {
                adjacentRuns.push_back({currentValue, currentLength});
                currentValue = ch;
                currentLength = 1;
            }
        }

        adjacentRuns.push_back({currentValue, currentLength});
        adjacentRunCount = adjacentRuns.size();

        for (const AdjacentRun& run : adjacentRuns) {
            if (run.length > longestRunLength) {
                longestRunLength = run.length;
            }
        }
    }

    void buildCodeTable(const Node* node, const std::string& currentCode) {
        if (node == nullptr) {
            return;
        }

        if (node->isLeaf()) {
            huffmanCodes[node->value] = currentCode.empty() ? "0" : currentCode;
            return;
        }

        buildCodeTable(node->left, currentCode + "0");
        buildCodeTable(node->right, currentCode + "1");
    }

    void buildCompressedBits() {
        for (unsigned char ch : inputData) {
            compressedBits += huffmanCodes[ch];
        }

        compressedBitsCount = compressedBits.size();
        savedBits = originalBits - compressedBitsCount;
        compressRatio = originalBits == 0
                            ? 0.0
                            : static_cast<double>(compressedBitsCount) / static_cast<double>(originalBits);
    }

public:
    bool isCompressed = false;
    double compressRatio = 0.0;

    std::size_t originalBytes = 0;
    std::size_t originalBits = 0;
    std::size_t compressedBitsCount = 0;
    std::size_t savedBits = 0;
    std::size_t uniqueSymbolCount = 0;
    std::size_t treeNodeCount = 0;
    std::size_t adjacentRunCount = 0;
    std::size_t longestRunLength = 0;

    bool compress(const std::string& data) {
        reset();

        if (!checkAsciiOnly(data)) {
            return false;
        }

        if (data.empty()) {
            errorMessage = "빈 문자열은 압축할 데이터가 없어 거부했습니다.";
            return false;
        }

        inputData = data;
        originalBytes = inputData.size();
        originalBits = originalBytes * 8;

        for (unsigned char ch : inputData) {
            ++frequencies[ch];
        }

        buildAdjacentRunMetrics();

        Node* root = buildHuffmanTree();
        buildCodeTable(root, "");
        buildCompressedBits();

        isCompressed = true;
        return true;
    }

    void printReport() const {
        std::cout << "Original data: " << inputData << '\n';
        std::cout << "Original bits: " << originalBits << '\n';
        std::cout << "Compressed bits: " << compressedBitsCount << '\n';
        std::cout << "Saved bits: " << savedBits << '\n';
        std::cout << "Compression ratio: " << std::fixed << std::setprecision(3)
                  << compressRatio << '\n';
        std::cout << "Unique symbols: " << uniqueSymbolCount << '\n';
        std::cout << "Tree nodes: " << treeNodeCount << '\n';
        std::cout << "Adjacent runs: " << adjacentRunCount << '\n';
        std::cout << "Longest run length: " << longestRunLength << '\n';
        std::cout << "Compressed bit stream: " << compressedBits << "\n\n";

        std::cout << "Adjacent byte run table\n";
        for (const AdjacentRun& run : adjacentRuns) {
            std::cout << "  '" << static_cast<char>(run.value) << "'"
                      << " x " << run.length << '\n';
        }

        std::cout << '\n';
        std::cout << "Frequency and code table\n";
        for (int i = 0; i < static_cast<int>(frequencies.size()); ++i) {
            if (frequencies[i] > 0) {
                std::cout << "  '" << static_cast<char>(i) << "'"
                          << " freq=" << frequencies[i]
                          << " code=" << huffmanCodes[i] << '\n';
            }
        }
    }

    const std::string& getCompressedBits() const {
        return compressedBits;
    }

    const std::array<int, 128>& getFrequencies() const {
        return frequencies;
    }

    const std::array<std::string, 128>& getCodes() const {
        return huffmanCodes;
    }

    const std::string& getErrorMessage() const {
        return errorMessage;
    }
};

int main() {
    compress_this compressor;
    std::string sample = "aaaabbbbcccc";

    if (compressor.compress(sample)) {
        std::cout << "[Compression success]\n";
        compressor.printReport();
    } else {
        std::cout << "[Compression failed]\n";
        std::cout << compressor.getErrorMessage() << '\n';
    }

    std::cout << "\n[ASCII safety check example]\n";
    std::string invalidSample = "abc";
    invalidSample.push_back(static_cast<char>(200));

    if (!compressor.compress(invalidSample)) {
        std::cout << compressor.getErrorMessage() << '\n';
    }

    return 0;
}
