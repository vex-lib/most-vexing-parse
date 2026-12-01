typedef struct Node {
    int value;
} Node;

static constexpr int DEFAULT_STEP = 4;

[[nodiscard]]
static int readNode(Node *node) {
    if (node == nullptr) {
        return DEFAULT_STEP;
    }
    return (*node).value;
}

int main() {
    return readNode(nullptr) == 4 ? 0 : 1;
}
