#include <iostream>
#include <fstream>
#include <string>

using namespace std;

/*
 * 학습 단계별 fstream 문자열 치환 예제
 *
 * Step 1: 파일을 열어 한 줄씩 읽기 (ifstream)
 * Step 2: 읽은 문자열에서 target 검색 및 replace 수행
 * Step 3: 임시 파일에 결과 쓰기 (ofstream)
 * Step 4: 원본 파일과 임시 파일 교체 (rename)
 */

bool replaceStringInFile(const string& filename, const string& target, const string& replacement) {
    // Step 1: 원본 파일 열기 (읽기 모드)
    ifstream inFile(filename);
    if (!inFile.is_open()) {
        cerr << "Error: Could not open input file '" << filename << "'" << endl;
        return false;
    }

    // Step 2: 임시 파일 열기 (쓰기 모드)
    string tempFilename = filename + ".tmp";
    ofstream outFile(tempFilename);
    if (!outFile.is_open()) {
        cerr << "Error: Could not open temporary file '" << tempFilename << "'" << endl;
        inFile.close();
        return false;
    }

    string line;
    size_t replacements = 0;

    // Step 3: 한 줄씩 읽으면서 문자열 치환
    while (getline(inFile, line)) {
        size_t pos = 0;

        // target을 찾을 때마다 replacement로 교체
        while ((pos = line.find(target, pos)) != string::npos) {
            line.replace(pos, target.length(), replacement);
            pos += replacement.length(); // 중복 치환 방지
            ++replacements;
        }

        // 치환된 줄을 임시 파일에 기록
        outFile << line << '\n';
    }

    // Step 4: 파일 스트림 닫기
    inFile.close();
    outFile.close();

    // Step 5: 원본 파일을 백업하고 임시 파일을 원본 이름으로 변경
    string backupFilename = filename + ".bak";
    if (rename(filename.c_str(), backupFilename.c_str()) != 0) {
        cerr << "Error: Failed to backup original file" << endl;
        return false;
    }

    if (rename(tempFilename.c_str(), filename.c_str()) != 0) {
        cerr << "Error: Failed to rename temporary file to original" << endl;
        // 백업 복구 시도
        rename(backupFilename.c_str(), filename.c_str());
        return false;
    }

    cout << "Replaced " << replacements << " occurrence(s) of \"" << target << "\" with \"" << replacement << "\"" << endl;
    return true;
}

int main(int argc, char* argv[]) {
    // 테스트용 기본 인자
    string filename = "sample.txt";
    string target = "hello";
    string replacement = "world";

    // 명령줄 인자가 제공되면 사용
    if (argc >= 4) {
        filename = argv[1];
        target = argv[2];
        replacement = argv[3];
    } else if (argc != 1) {
        cerr << "Usage: " << argv[0] << " <filename> <target> <replacement>" << endl;
        return 1;
    }

    if (replaceStringInFile(filename, target, replacement)) {
        cout << "File processing completed successfully." << endl;
    } else {
        cerr << "File processing failed." << endl;
        return 1;
    }

    return 0;
}
