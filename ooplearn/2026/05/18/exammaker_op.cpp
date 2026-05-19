#include <algorithm>
#include <cstdio>
#include <cstring>
#include <deque>
#include <future>
#include <string>
#include <thread>

using namespace std;

const int CHUNK_SIZE = 8192;

struct ChunkText {
    string problems;
    string answers;
};

struct FastRand {
    unsigned int state;

    explicit FastRand(unsigned int seed) : state(seed ? seed : 2463534242u) {}

    unsigned int next() {
        unsigned int x = state;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        state = x;
        return x;
    }

    int nextOneToTen() {
        return static_cast<int>(next() % 10u) + 1;
    }
};

bool isValidOperator(char op) {
    return op == '+' || op == '-' || op == '*' || op == '/';
}

void appendUInt(string& out, unsigned int value) {
    char buf[10];
    int len = 0;

    do {
        buf[len++] = static_cast<char>('0' + value % 10u);
        value /= 10u;
    } while(value != 0);

    while(len > 0) {
        out.push_back(buf[--len]);
    }
}

void appendNumber(string& out, int value) {
    if(value < 0) {
        out.push_back('-');
        appendUInt(out, static_cast<unsigned int>(-value));
        return;
    }
    appendUInt(out, static_cast<unsigned int>(value));
}

void appendDivision(string& out, int a, int b) {
    appendNumber(out, a / b);
    int rem = a % b;
    if(rem == 0) return;

    out.push_back('.');
    for(int i=0;i<6 && rem != 0;i++) {
        rem *= 10;
        out.push_back(static_cast<char>('0' + rem / b));
        rem %= b;
    }
}

void appendResult(string& out, int a, int b, char op) {
    switch(op) {
        case '+':
            appendNumber(out, a + b);
            break;
        case '-':
            appendNumber(out, a - b);
            break;
        case '*':
            appendNumber(out, a * b);
            break;
        case '/':
            appendDivision(out, a, b);
            break;
    }
}

void appendProblemLine(string& out, int index, int a, int b, char op) {
    appendNumber(out, index);
    out.append(". ", 2);
    appendNumber(out, a);
    out.push_back(' ');
    out.push_back(op);
    out.push_back(' ');
    appendNumber(out, b);
    out.append(" = ?\n", 5);
}

void appendAnswerLine(string& out, int index, int a, int b, char op) {
    appendNumber(out, index);
    out.append(". ", 2);
    appendNumber(out, a);
    out.push_back(' ');
    out.push_back(op);
    out.push_back(' ');
    appendNumber(out, b);
    out.append(" = ", 3);
    appendResult(out, a, b, op);
    out.push_back('\n');
}

ChunkText makeChunk(char op, int num, int start, int currentChunkSize, unsigned int seed) {
    FastRand rd(seed);
    string problems;
    string answers;

    problems.reserve(static_cast<size_t>(currentChunkSize) * 18u);
    answers.reserve(static_cast<size_t>(currentChunkSize) * 24u);

    for(int i=0;i<currentChunkSize;i++) {
        int a = rd.nextOneToTen();
        int b = rd.nextOneToTen();

        appendProblemLine(problems, start + i + 1, a, b, op);
        appendAnswerLine(answers, num + start + i + 1, a, b, op);
    }

    return {move(problems), move(answers)};
}

bool writeAll(FILE* file, const string& text) {
    const char* data = text.data();
    size_t left = text.size();

    while(left > 0) {
        size_t written = fwrite(data, 1, left, file);
        if(written == 0) return false;
        data += written;
        left -= written;
    }

    return true;
}

bool appendFile(const char* srcPath, FILE* out) {
    FILE* in = fopen(srcPath, "rb");
    if(!in) return false;

    const size_t bufferSize = 1u << 20;
    char* buffer = new char[bufferSize];

    while(true) {
        size_t n = fread(buffer, 1, bufferSize, in);
        if(n > 0 && fwrite(buffer, 1, n, out) != n) {
            delete[] buffer;
            fclose(in);
            return false;
        }
        if(n < bufferSize) {
            if(ferror(in)) {
                delete[] buffer;
                fclose(in);
                return false;
            }
            break;
        }
    }

    delete[] buffer;
    fclose(in);
    return true;
}

int examMaker(char op, int num, const string& path) {
    string answerPath = path + ".answers.tmp";
    unsigned int workerCount = max(1u, thread::hardware_concurrency());
    unsigned int maxPendingChunks = workerCount * 2u;
    unsigned int baseSeed = 2166136261u;

    FILE* fout = fopen(path.c_str(), "wb");
    FILE* answerOut = fopen(answerPath.c_str(), "wb");
    if(!fout || !answerOut) {
        if(fout) fclose(fout);
        if(answerOut) fclose(answerOut);
        return 1;
    }

    setvbuf(fout, nullptr, _IOFBF, 1 << 20);
    setvbuf(answerOut, nullptr, _IOFBF, 1 << 20);

    deque<future<ChunkText>> pending;

    for(int start=0;start<num;start+=CHUNK_SIZE) {
        int currentChunkSize = min(CHUNK_SIZE, num - start);
        int chunkIndex = start / CHUNK_SIZE;
        unsigned int chunkSeed = baseSeed + static_cast<unsigned int>(chunkIndex * 2654435761u);

        pending.push_back(async(launch::async, makeChunk, op, num, start, currentChunkSize, chunkSeed));

        if(pending.size() >= maxPendingChunks) {
            ChunkText chunk = pending.front().get();
            pending.pop_front();
            if(!writeAll(fout, chunk.problems) || !writeAll(answerOut, chunk.answers)) return 1;
        }
    }

    while(!pending.empty()) {
        ChunkText chunk = pending.front().get();
        pending.pop_front();
        if(!writeAll(fout, chunk.problems) || !writeAll(answerOut, chunk.answers)) return 1;
    }

    fclose(answerOut);

    if(!appendFile(answerPath.c_str(), fout)) {
        fclose(fout);
        remove(answerPath.c_str());
        return 1;
    }

    fclose(fout);
    remove(answerPath.c_str());

    return 0;
}

int main() {
    char pathBuffer[4096];
    char op;
    int num;

    fputs("File save PATH(Default: ./exam.txt): ", stdout);
    if(scanf("%4095s", pathBuffer) != 1) return 1;

    fputs("Operator(+-*/): ", stdout);
    if(scanf(" %c", &op) != 1) return 1;
    if(!isValidOperator(op)) return 1;

    fputs("Problem number: ", stdout);
    if(scanf("%d", &num) != 1) return 1;
    if(num < 1) return 1;

    return examMaker(op, num, pathBuffer);
}
