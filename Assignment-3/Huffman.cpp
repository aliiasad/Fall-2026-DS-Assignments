#include <iostream>
#include <string>

// PriorityQueue
template <typename T>
class PriorityQueue {
private:
    T* arr;
    int capacity;
    int size;
    bool isMinHeap;

    void incDown(int currParent) {
        int smallest = currParent;
        int leftChild = 2 * currParent + 1;
        int rightChild = 2 * currParent + 2;
        if (leftChild < size && arr[leftChild] < arr[smallest]) smallest = leftChild;
        if (rightChild < size && arr[rightChild] < arr[smallest]) smallest = rightChild;
        if (smallest != currParent) {
            T temp = arr[smallest];
            arr[smallest] = arr[currParent];
            arr[currParent] = temp;
            incDown(smallest);
        }
    }

    void decDown(int currParent) {
        int largest = currParent;
        int leftChild = 2 * currParent + 1;
        int rightChild = 2 * currParent + 2;
        if (leftChild < size && arr[leftChild] > arr[largest]) largest = leftChild;
        if (rightChild < size && arr[rightChild] > arr[largest]) largest = rightChild;
        if (largest != currParent) {
            T temp = arr[largest];
            arr[largest] = arr[currParent];
            arr[currParent] = temp;
            decDown(largest);
        }
    }

    void incUp(int idx) {
        if (idx <= 0) return;
        int parent = (idx - 1) / 2;
        if (arr[idx] < arr[parent]) {
            T temp = arr[idx];
            arr[idx] = arr[parent];
            arr[parent] = temp;
            incUp(parent);
        }
    }

    void decUp(int idx) {
        if (idx <= 0) return;
        int parent = (idx - 1) / 2;
        if (arr[idx] > arr[parent]) {
            T temp = arr[idx];
            arr[idx] = arr[parent];
            arr[parent] = temp;
            decUp(parent);
        }
    }

public:
    PriorityQueue(int maxSize, bool minHeap = true) {
        capacity = maxSize;
        size = 0;
        isMinHeap = minHeap;
        arr = new T[capacity];
    }
    ~PriorityQueue() { delete[] arr; }

    bool isEmpty() const { return size == 0; }
    bool isFull() const { return size == capacity; }
    int getSize() const { return size; }
    void makeEmpty() { size = 0; }

    void enqueue(const T& value) {
        if (isFull()) { std::cout << "Queue overflow\n"; return; }
        arr[size] = value;
        if (isMinHeap) incUp(size); else decUp(size);
        size++;
    }

    void dequeue(T& result) {
        if (isEmpty()) { std::cout << "Queue underflow\n"; return; }
        result = arr[0];
        arr[0] = arr[size - 1];
        size--;
        if (isMinHeap) { if (size > 0) incDown(0); }
        else           { if (size > 0) decDown(0); }
    }
};

// Huffman tree
class Node {
    public:
        char ch;
        int freq;
        Node *left, *right;
        Node(char c, int f, Node* l = nullptr, Node* r = nullptr)
            : ch(c), freq(f), left(l), right(r) {}
        bool isLeaf() const { return !left && !right; }
};

// The PQ compares elements with < and >. Raw Node* would compare addresses,
// so we wrap the pointer and compare by frequency instead.
class HeapItem {
    public:
        Node* node;
        HeapItem() : node(nullptr) {}              // PQ does new T[capacity]
        HeapItem(Node* n) : node(n) {}
        bool operator<(const HeapItem& o) const { return node->freq < o.node->freq; }
        bool operator>(const HeapItem& o) const { return node->freq > o.node->freq; }
};

Node* buildTree(const std::string& text) {
    int freq[256] = {0};
    for (unsigned char c : text) 
        freq[c]++;

    PriorityQueue<HeapItem> pq(256, true);     // min-heap; at most 256 distinct chars
    for (int i = 0; i < 256; i++)
        if (freq[i] > 0)
            pq.enqueue(HeapItem(new Node((char)i, freq[i])));

    // Greedy step: merge the two smallest until one tree remains
    while (pq.getSize() > 1) {
        HeapItem a, b;
        pq.dequeue(a);
        pq.dequeue(b);
        pq.enqueue(HeapItem(new Node('\0', a.node->freq + b.node->freq, a.node, b.node)));
    }

    HeapItem root;
    pq.dequeue(root);
    return root.node;
}

void buildCodes(Node* node, const std::string& prefix, std::string codes[256]) {
    if (!node) return;
    if (node->isLeaf()) {
        codes[(unsigned char)node->ch] = prefix.empty() ? "0" : prefix; // single-char input
        return;
    }
    buildCodes(node->left,  prefix + "0", codes);
    buildCodes(node->right, prefix + "1", codes);
}

std::string encode(const std::string& text, Node* root, std::string codes[256]) {
    buildCodes(root, "", codes);
    std::string bits;
    for (unsigned char c : text) bits += codes[c];
    return bits;
}

std::string decode(const std::string& bits, Node* root) {
    std::string out;
    if (!root) return out;
    if (root->isLeaf()) {                      // single distinct character
        out.assign(bits.size(), root->ch);
        return out;
    }
    Node* cur = root;
    for (char b : bits) {
        cur = (b == '0') ? cur->left : cur->right;
        if (cur->isLeaf()) {
            out += cur->ch;
            cur = root;
        }
    }
    return out;
}

void freeTree(Node* node) {
    if (!node) return;
    freeTree(node->left);
    freeTree(node->right);
    delete node;
}

int main() {
    std::string text = "I LOVE DSA";

    Node* root = buildTree(text);
    std::string codes[256];
    std::string encoded = encode(text, root, codes);

    std::cout << "Codes:\n";
    for (int i = 0; i < 256; i++)
        if (!codes[i].empty())
            std::cout << "  '" << (char)i << "' -> " << codes[i] << "\n";

    std::cout << "Encoded: " << encoded << "\n";
    std::cout << "Bits: " << encoded.size() << " (vs " << text.size() * 8 << " uncompressed)\n";
    std::cout << "Decoded: " << decode(encoded, root) << "\n";

    freeTree(root);
    return 0;
}