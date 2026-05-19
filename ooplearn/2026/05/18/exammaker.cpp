#include <iostream>
#include <string>
#include <fstream>
#include <vector>
#include <random>
#include <cstdio>
#include <algorithm>
#include <future>
#include <sstream>
#include <thread>
#include <deque>
using namespace std;

const int CHUNK_SIZE = 8192;

struct Problem {
    int a;
    int b;
};

struct ChunkText {
    string problems;
    string answers;
};

double calculate(int a, int b, char op) {
    switch(op) {
        case '+':
            return a + b;
        case '-':
            return a - b;
        case '*':
            return a * b;
        case '/':
            return static_cast<double>(a) / b;
    }
    return 0;
}

bool isValidOperator(char op) {
    return op == '+' || op == '-' || op == '*' || op == '/';
}

int appendFile(ifstream& fin, ofstream& fout) {
    const int copyBufferSize = 1 << 20;
    char buffer[copyBufferSize];

    while(fin) {
        fin.read(buffer, copyBufferSize);
        fout.write(buffer, fin.gcount());
    }

    return 0;
}

ChunkText makeChunk(char op, int num, int start, int currentChunkSize, unsigned int seed) {
    mt19937 rd(seed);
    uniform_int_distribution<int> distInt(1,10);
    vector<Problem> buffer;
    buffer.reserve(currentChunkSize);

    for(int i=0;i<currentChunkSize;i++) {
        buffer.push_back({distInt(rd), distInt(rd)});
    }

    ostringstream problems;
    ostringstream answers;

    for(int i=0;i<currentChunkSize;i++) {
        const Problem& p = buffer[i];
        problems << start + i + 1 << ". "
                 << p.a << ' ' << op << ' ' << p.b << " = ?\n";
    }

    for(int i=0;i<currentChunkSize;i++) {
        const Problem& p = buffer[i];
        answers << num + start + i + 1 << ". "
                << p.a << ' ' << op << ' ' << p.b << " = "
                << calculate(p.a, p.b, op) << '\n';
    }

    return {problems.str(), answers.str()};
}

int examMaker(char op, int num, const string& path) {
    const string answerPath = path + ".answers.tmp";
    const unsigned int baseSeed = random_device{}();
    const unsigned int workerCount = max(1u, thread::hardware_concurrency());
    const unsigned int maxPendingChunks = workerCount * 2;

    ofstream fout(path);
    ofstream answerOut(answerPath);
    if(!fout || !answerOut) return 1;

    deque<future<ChunkText>> pending;

    for(int start=0;start<num;start+=CHUNK_SIZE) {
        int currentChunkSize = min(CHUNK_SIZE, num - start);
        int chunkIndex = start / CHUNK_SIZE;
        unsigned int chunkSeed = baseSeed + static_cast<unsigned int>(chunkIndex * 9973);

        pending.push_back(
            async(
                launch::async,
                makeChunk,
                op,
                num,
                start,
                currentChunkSize,
                chunkSeed
            )
        );

        if(pending.size() >= maxPendingChunks) {
            ChunkText chunk = pending.front().get();
            pending.pop_front();
            fout << chunk.problems;
            answerOut << chunk.answers;
        }
    }

    while(!pending.empty()) {
        ChunkText chunk = pending.front().get();
        pending.pop_front();
        fout << chunk.problems;
        answerOut << chunk.answers;
    }

    answerOut.close();

    ifstream answerIn(answerPath);
    if(!answerIn) return 1;

    appendFile(answerIn, fout);
    fout.close();
    answerIn.close();

    remove(answerPath.c_str());

    return 0;
}

int main() {
    string PATH = "./exam.txt";
    char op;
    int num;

    cout << "File save PATH(Default: ./exam.txt): ";
    if(!(cin >> PATH)) return 1;
    cout << "Operator(+-*/): ";
    if(!(cin >> op)) return 1;
    if(!isValidOperator(op)) return 1;

    cout << "Problem number: ";
    if(!(cin >> num)) return 1;
    if(num < 1) return 1;

    return examMaker(op,num,PATH);
}
