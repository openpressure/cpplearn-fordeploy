#include <cassert>
#include <iostream>
#include <sstream>
#include <string>

// 한 줄에 정수 하나씩 읽어 합계를 출력합니다. 정수가 아닌 줄은 건너뜁니다.
void sumLines(std::istream& input, std::ostream& output) {
    std::string line;
    int total = 0;
    while (std::getline(input, line)) {
        std::istringstream parser(line);
        int value;
        if (parser >> value) {
            total += value;
        } else {
            output << "무시: " << line << '\n';
        }
    }
    output << "합계: " << total << '\n';
}

// 입력 문자열 하나로 함수를 실행하고, 출력 전체를 돌려줍니다.
std::string runSum(const std::string& text) {
    std::istringstream input(text);
    std::ostringstream output;
    sumLines(input, output);
    return output.str();
}

int main() {
    std::string out = runSum("10\nabc\n5");   // 마지막 줄에 줄바꿈이 없어도 읽힙니다.
    assert(out.find("무시: abc") != std::string::npos);
    assert(out.find("합계: 15") != std::string::npos);

    std::string empty = runSum("");            // 입력이 없으면 곧바로 EOF
    assert(empty == "합계: 0\n");

    std::cout << "stream demo 통과\n";
}
