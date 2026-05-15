# fstream 파일 문자열 치환 학습 가이드

C++ 표준 라이브러리의 `<fstream>`을 사용하여 파일 내 특정 문자열을 검색하고 자동으로 치환하는 방법을 단계별로 학습합니다.

---

## 핵심 개념

### 1. fstream 계열 클래스

| 클래스 | 헤더 | 용도 |
|--------|------|------|
| `ifstream` | `<fstream>` | 파일 입력(읽기) 전용 |
| `ofstream` | `<fstream>` | 파일 출력(쓰기) 전용 |
| `fstream` | `<fstream>` | 입력/출력 겸용 |

`ifstream`은 입력 스트림으로 동작하며 `>>`, `getline()` 등으로 데이터를 읽습니다.  
`ofstream`은 출력 스트림으로 동작하며 `<<` 연산자로 데이터를 기록합니다.

### 2. 파일 열기 상태 확인

스틴은 `is_open()` 멤버 함수로 파일이 정상적으로 열렸는지 확인해야 합니다. 파일 열기에 실패하면 스트림 객체는 `false`로 평가됩니다.

```cpp
ifstream inFile("data.txt");
if (!inFile.is_open()) {
    cerr << "파일을 열 수 없습니다." << endl;
}
```

### 3. 문자열 검색과 치환

`<string>` 헤더의 `find()`와 `replace()`를 조합하여 문자열을 치환합니다.

```cpp
string line = "hello world hello";
size_t pos = line.find("hello");      // 첫 번째 "hello" 위치 반환
if (pos != string::npos) {
    line.replace(pos, 5, "hi");       // pos부터 5글자를 "hi"로 교체
}
```

- `find(target, pos)`: `pos` 위치부터 `target`을 검색. 실패 시 `string::npos` 반환.
- `replace(pos, len, str)`: `pos`부터 `len` 길이만큼을 `str`로 교체.

### 4. 임시 파일(Temp File) 패턴

파일을 **직접 수정**하는 것은 위험합니다. 원본 데이터가 손상되면 복구가 어렵기 때문입니다. 따라서 다음 절차를 따릅니다.

1. 원본 파일을 읽기 전용으로 개방
2. 새 임시 파일에 수정된 내용을 기록
3. 모든 입출력이 끝나면 원본 파일을 백업 이름으로 변경
4. 임시 파일을 원본 파일 이름으로 변경

이 패턴은 데이터 손상 위험을 최소화하며, 오류 발생 시 백업으로 복구할 수 있습니다.

### 5. C 스타일 파일 이름 변경 (`rename`)

C++17까지는 표준 파일시스템 API가 제한적이었으므로, `<cstdio>`의 `rename()`을 많이 사용합니다.

```cpp
#include <cstdio>

rename("oldname.txt", "newname.txt");  // 성공 시 0, 실패 시 0이 아닌 값 반환
```

C++17 이후에는 `<filesystem>`의 `std::filesystem::rename()`을 사용할 수도 있습니다.

---

## 단계별 학습

### Step 0: 준비 — 테스트 파일 만들기

`sample.txt`를 생성합니다.

```
hello world
this is a hello message
say hello to everyone
hellohello
```

### Step 1: 파일 읽기 (`ifstream`)

가장 기본적인 파일 읽기 코드입니다.

```cpp
#include <iostream>
#include <fstream>
#include <string>

using namespace std;

int main() {
    ifstream inFile("sample.txt");
    if (!inFile.is_open()) {
        cerr << "파일 열기 실패" << endl;
        return 1;
    }

    string line;
    while (getline(inFile, line)) {
        cout << line << endl;
    }

    inFile.close();
    return 0;
}
```

**학습 포인트**
- `getline(stream, str)`은 한 줄씩 읽어 `str`에 저장합니다.
- 파일의 끝에 도달하면 루프가 종료됩니다.

### Step 2: 파일 쓰기 (`ofstream`)

새 파일에 문자열을 기록합니다.

```cpp
#include <fstream>
#include <string>

using namespace std;

int main() {
    ofstream outFile("output.txt");
    if (!outFile.is_open()) {
        return 1;
    }

    outFile << "first line" << endl;
    outFile << "second line" << '\n';

    outFile.close();
    return 0;
}
```

**학습 포인트**
- `ofstream`은 파일이 없으면 새로 생성하고, 있으면 내용을 덮어씁니다.
- `endl`은 개행 문자를 출력하고 버퍼를 비웁니다. 단순 개행은 `'\n'`이 효율적입니다.

### Step 3: 문자열 검색

한 줄에서 특정 단어의 위치를 찾습니다.

```cpp
#include <iostream>
#include <string>

using namespace std;

int main() {
    string line = "hello world hello";
    string target = "hello";

    size_t pos = line.find(target);
    if (pos != string::npos) {
        cout << "Found at position: " << pos << endl;
    } else {
        cout << "Not found" << endl;
    }

    return 0;
}
```

**학습 포인트**
- `string::npos`는 `size_t`의 최대값으로, "찾지 못함"을 의미합니다.

### Step 4: 한 줄 내 모든 치환

`find`와 `replace`를 반복하여 한 줄에 있는 모든 대상 문자열을 치환합니다.

```cpp
#include <iostream>
#include <string>

using namespace std;

int main() {
    string line = "hello world hello everyone hello";
    string target = "hello";
    string replacement = "hi";

    size_t pos = 0;
    while ((pos = line.find(target, pos)) != string::npos) {
        line.replace(pos, target.length(), replacement);
        pos += replacement.length();  // 중복 치환 방지
    }

    cout << line << endl;  // hi world hi everyone hi
    return 0;
}
```

**학습 포인트**
- 치환 후 `pos`를 `replacement.length()`만큼 전진시켜야 방금 치환한 문자열을 다시 검색하는 무한 루프를 방지할 수 있습니다.
- 예: `"hellohello"`에서 `"hello"`를 `"hi"`로 바꿀 때, 첫 치환 후 `pos`를 2만큼 이동해야 두 번째 `"hello"`를 찾습니다.

### Step 5: 임시 파일에 기록

읽기와 쓰기를 동시에 수행합니다.

```cpp
#include <iostream>
#include <fstream>
#include <string>

using namespace std;

int main() {
    ifstream inFile("sample.txt");
    ofstream outFile("sample.txt.tmp");

    string line;
    while (getline(inFile, line)) {
        // 치환 로직 수행...
        outFile << line << '\n';
    }

    inFile.close();
    outFile.close();

    return 0;
}
```

**학습 포인트**
- 같은 파일을 동시에 읽고 쓰는 것은 매우 위험합니다. 반드시 별도의 임시 파일을 사용합니다.

### Step 6: 원본 파일 교체

C 스타일 `rename`을 사용하여 원본 파일을 백업하고 임시 파일을 원본 이름으로 변경합니다.

```cpp
#include <cstdio>
#include <string>

using namespace std;

int main() {
    string original = "sample.txt";
    string temp = "sample.txt.tmp";
    string backup = "sample.txt.bak";

    // 1. 원본을 백업 이름으로 변경
    if (rename(original.c_str(), backup.c_str()) != 0) {
        perror("Backup failed");
        return 1;
    }

    // 2. 임시 파일을 원본 이름으로 변경
    if (rename(temp.c_str(), original.c_str()) != 0) {
        perror("Rename failed");
        // 실패 시 백업에서 복구 시도
        rename(backup.c_str(), original.c_str());
        return 1;
    }

    return 0;
}
```

**학습 포인트**
- `c_str()`은 `std::string`을 C 스타일 문자열(`const char*`)로 변환합니다.
- 두 번째 `rename`이 실패하면 백업 파일을 원래 이름으로 되돌려 데이터 손실을 방지합니다.

### Step 7: 종합 코드

모든 단계를 하나의 함수로 통합한 최종 예제입니다.

```cpp
#include <iostream>
#include <fstream>
#include <string>
#include <cstdio>

using namespace std;

bool replaceStringInFile(const string& filename,
                         const string& target,
                         const string& replacement) {
    ifstream inFile(filename);
    if (!inFile.is_open()) {
        cerr << "Error: Cannot open " << filename << endl;
        return false;
    }

    string tempName = filename + ".tmp";
    ofstream outFile(tempName);
    if (!outFile.is_open()) {
        cerr << "Error: Cannot create temp file" << endl;
        inFile.close();
        return false;
    }

    string line;
    size_t count = 0;

    while (getline(inFile, line)) {
        size_t pos = 0;
        while ((pos = line.find(target, pos)) != string::npos) {
            line.replace(pos, target.length(), replacement);
            pos += replacement.length();
            ++count;
        }
        outFile << line << '\n';
    }

    inFile.close();
    outFile.close();

    string backupName = filename + ".bak";
    if (rename(filename.c_str(), backupName.c_str()) != 0) {
        cerr << "Error: Backup failed" << endl;
        return false;
    }

    if (rename(tempName.c_str(), filename.c_str()) != 0) {
        cerr << "Error: Rename failed" << endl;
        rename(backupName.c_str(), filename.c_str());
        return false;
    }

    cout << "Replaced " << count << " occurrence(s)." << endl;
    return true;
}

int main() {
    if (replaceStringInFile("sample.txt", "hello", "hi")) {
        cout << "Success." << endl;
    } else {
        cerr << "Failed." << endl;
    }
    return 0;
}
```

---

## 주의사항 및 확장 팁

### 텍스트 모드 vs 바이너리 모드

기본적으로 `ifstream`과 `ofstream`은 **텍스트 모드**로 개방됩니다. Windows 환경에서는 `\n`이 `\r\n`으로 변환될 수 있으므로, 바이너리 데이터를 다룰 때는 `ios::binary` 플래그를 명시합니다.

```cpp
ifstream inFile("data.bin", ios::binary);
ofstream outFile("out.bin", ios::binary);
```

### 대용량 파일 처리

파일 전체를 메모리에 올리지 않고 한 줄씩 처리하는 위 방식은 메모리 효율이 좋습니다. 하지만 한 줄의 길이가 매우 긴 경우(수 GB)에는 고정 크기 버퍼 단위로 읽어 처리하는 방법을 고려해야 합니다.

### C++17 `<filesystem>` 활용

C++17 이상에서는 표준 파일시스템 라이브러리를 사용할 수 있습니다.

```cpp
#include <filesystem>
namespace fs = std::filesystem;

fs::rename("old.txt", "new.txt");
fs::remove("temp.txt");
```

### 정규 표현식 기반 치환

패턴 기반 치환이 필요하면 `<regex>`를 활용합니다.

```cpp
#include <regex>

string line = "hello 123 world";
line = regex_replace(line, regex("\\d+"), "NUM");
// 결과: "hello NUM world"
```

---

## 연습 문제

1. **대소문자 무시 치환**: `"Hello"`, `"HELLO"`도 `"hello"`로 인식하여 치환하도록 수정하세요.
2. **여러 파일 일괄 처리**: 디렉토리 내 모든 `.txt` 파일을 대상으로 치환하도록 확장하세요. (C++17 `<filesystem>` 권장)
3. **치환 횟수 제한**: 파일 전체에서 처음 N번만 치환하고 이후는 무시하도록 수정하세요.
4. **메모리 내 처리**: 충분히 작은 파일(수 MB 이하)에 대해서는 `ostringstream`을 사용해 메모리에서 직접 수정한 후 한 번에 원본을 덮어쓰는 버전을 작성하세요.

---

## 참고 헤더 요약

| 헤더 | 주요 기능 |
|------|-----------|
| `<fstream>` | `ifstream`, `ofstream`, `fstream` |
| `<string>` | `std::string`, `find`, `replace` |
| `<cstdio>` | `rename`, `remove`, `perror` |
| `<iostream>` | `cin`, `cout`, `cerr` |
| `<filesystem>` | (C++17) `rename`, `copy`, `remove` |
| `<regex>` | (C++11) `regex_replace` |
