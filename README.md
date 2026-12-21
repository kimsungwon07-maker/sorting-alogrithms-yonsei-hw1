# 정렬 알고리즘의 구조적 비교 — 과제 1 복구판

기존 저장소: https://github.com/kimsungwon07-maker/sorting-alogrithms-yonsei-hw1

2026-12-21 복구판. 기존 제출 ZIP(커밋 5e7a6f73efab415e7870b5172d2a72539d78a094)은 정렬 함수 3개와 헤더 2개, README만 포함했으며 실행 진입점과 공통 함수 구현이 누락되어 있었습니다. 이 파일들은 제출 이후 재구성한 코드입니다. 원래 실험 결과를 되살렸다고 주장하지 않습니다.

## 구성

- `shellsort.c`: 기존 쉘 정렬 유지 (gap=n/2부터 절반씩 감소).
- `quicksort.c`: 마지막 원소 피벗 Lomuto 분할 수정, 작은 부분만 실제 재귀 호출.
- `cubesort.c`: 3단계 이진 탐색 및 계층적 버킷 분할을 사용하는 **binary-cube 기반 독립 구현 변형**. 원저자의 정확한 구현을 복제한 것이 아님.
- `sort.h`, `sortctx.h`: 공통 인터페이스 및 내부 구현 선언.
- `sortctx.c`: 누락된 공통 함수 6개 구현, 비교·이동·추가 동적 할당량 계측.
- `main.c`, `workload.c/h`: 재현 가능한 데이터 생성, 성능 측정, 결과 검증.
- `tests/test_sort.c`: 정렬, 순열, 중복 키 안정성, 경계 입력, 서로 다른 자료형 검증.
- `results/`: 실제 복구판 시험 결과와 환경 정보(아래 명령으로 재생성 가능).
- `REPORT_CORRECTIONS.md`: 제출 보고서 수정 사항 및 실험 해석.

## 실행

Linux / WSL 또는 GCC 및 GNU Make가 있는 환경. Python이나 외부 라이브러리는 필요하지 않습니다. 단일 스레드 C11 프로그램입니다.

```bash
make
make test
make run
```

`make test`가 각 알고리즘의 PASS를 출력해야 합니다. `make run`은 48개 집계 행이 포함된 `results/benchmark.csv`를 생성합니다. 원래 저장된 측정 파일을 덮어쓰므로 이전 결과가 필요하면 먼저 복사하십시오. Make 없이 컴파일하려면 아래처럼 실행할 수 있습니다.

```bash
cc -I. -O2 -std=c11 -Wall -Wextra -Wpedantic main.c shellsort.c quicksort.c cubesort.c sortctx.c workload.c -o benchmark
./benchmark
```

개발자 진단(선택):
```bash
make sanitize
```

주소 및 미정의 동작 sanitizer를 이용합니다. 제공된 실행 환경에서는 LeakSanitizer가 ptrace 제한으로 동작하지 않아 `ASAN_OPTIONS=detect_leaks=0 make sanitize`로 주소 오류/UB 검사를 별도로 통과했습니다. 따라서 이 결과를 자동 누수 검사 통과로 해석해서는 안 됩니다. 모든 계측된 보조 할당은 sortEnd에서 현재 사용량이 0인지 확인합니다.

## 공통 함수 및 계측 정의

`sortBegin`, `sortEnd`, `sortElemAt`, `sortMove`, `sortCompareAt`, `sortCompareTmp`를 모두 정의했습니다. 비교 함수는 일관된 순서 관계를 제공해야 하고, size는 원소의 실제 크기여야 합니다. n<2는 아무것도 하지 않고 통계를 0으로 초기화합니다. 유효하지 않은 인자(정렬이 필요한 경우)나 보조 메모리 할당 실패는 오류 메시지와 함께 프로그램을 종료합니다. stats=NULL도 사용할 수 있습니다.

기존 정렬 함수의 인자와 반환형은 유지했습니다. `SortStats` 끝에 `peak_extra_bytes` 필드를 추가하였으므로 새 헤더로 다시 컴파일해야 합니다.

- comparisons: key 비교 콜백 호출 횟수.
- moves: 순서 변경 관련 원소 전체를 다른 주소로 복사한 횟수. 임시 저장소·버킷·출력 사이의 복사도 포함하며 동일 주소 복사는 제외합니다. 버킷 포인터 이동이나 테스트 입력 복사는 제외합니다.
- peak_extra_bytes: 정렬 함수가 직접 할당한 보조 힙의 최대 사용량(바이트). 입력 배열, 검증 배열, 호출 스택, malloc 내부 오버헤드는 제외합니다. 큐브가 사용하는 메타데이터와 원소 저장소는 포함합니다.
- 추가 공간 이론: Shell은 고정 원소 크기에서 O(1), Quick은 보조 힙 O(1) + 최악 O(log n) 재귀 스택, Cube 변형은 O(n).
- 실행 시간: CLOCK_MONOTONIC을 사용한 정렬 함수 호출 구간의 경과 시간. 할당과 계측을 포함하며 입력 생성·복사와 결과 검증은 제외합니다. 환경 부하 등에 따라 숫자가 달라질 수 있습니다.

모든 비교에서 입력 레코드에는 key와 처음의 위치 tag가 들어 있습니다. tag는 comparator가 비교하지 않습니다. 결과 키의 순서와 모든 tag의 유일성 및 원래 key 보존을 검사하며, 동일 키의 tag가 증가하는지를 안정성 검사로 사용합니다. 동일 키가 없는 배열에서 안정성 검사를 통과하는 것은 자명하므로, 중복 조건을 중요하게 봅니다.

## 실험 조건

- 크기: 100, 1000, 5000, 10000
- 입력: random(0..n-1 섞음), ascending, descending, duplicates(0..15)
- 3회 반복, 고정 xorshift32 초기값 20260930 + 7919×반복번호(0,1,2)
- 각 반복에서 세 알고리즘은 동일 입력의 복사본을 사용합니다. 실행 순서를 순환시킵니다.
- CSV의 시간·비교·이동은 평균, peak_extra_heap_bytes는 3회 중 최대, stable_runs는 안정적으로 정렬된 실행 횟수.
- 총 4 × 4 × 3 × 3 = 144회 실행. 모든 실행에서 실제 결과를 검증했습니다.
- `make test`에서는 별도로 길이 0~7의 3진 전체 입력, 큰 배열 및 분할 경계, 내림차순 comparator, NULL stats, int/문자열과 qsort 대조를 수행합니다.
- 제공된 결과는 복구 시점 ChatGPT 실행 환경에서 새로 측정한 값이며 기존 제출 시점 또는 사용자 Codespaces 측정값이 아닙니다.

## Cube 변형의 원리 및 범위

원저자의 설명(아래 참고)에서는 이진 탐색으로 버킷을 찾고 overflow 뒤에 버킷을 quadsort로 정렬해 분할합니다. 본 코드는 이를 그대로 가져오지 않고, plane → bucket → record의 세 축에서 각각 이진 탐색하는 단순 변형입니다. 모든 버킷은 삽입 시점부터 정렬 상태를 유지합니다. B를 n의 세제곱근 이상의 2의 거듭제곱(최소 8)로 정하고 버킷이 B개를 초과하면 반으로 나누며, plane도 B개 버킷을 초과하면 나눕니다. 바깥의 plane 포인터 배열은 필요에 따라 확장합니다. 각 축의 최댓값을 이용하여 더 큰 최댓값을 가진 첫 구역을 찾고, 버킷 내부에서도 upper bound(처음으로 key보다 큰 원소) 위치에 삽입하므로 중복 키의 원래 순서를 유지합니다. 정렬된 버킷들을 순서대로 출력합니다.

이 구현에서는 원저자의 O(n) 최선/O(n log n) 최악 시간복잡도를 그대로 주장할 수 없습니다. 비교 횟수 O(n log n), 최악 원소 이동 및 총 시간 O(n B)=O(n^(4/3)) (고정 크기 원소와 상수 비용 비교 가정), 추가 공간 O(n)입니다. 최악 원소 이동은 역순 삽입에서 발생할 수 있습니다. 포인터 이동도 시간에 들어가며 별도 원소 이동 카운트에는 들어가지 않습니다.

## 참고 및 AI 사용 내역

- Igor van den Hoven (scandum), *cubesort*, https://github.com/scandum/cubesort — 다차원 버킷과 이진 탐색, overflow 개념의 참고 자료. 이 저장소의 소스 코드를 복제하지 않았으며 실제 구현은 독립 변형입니다.
- 기존 제출 ZIP의 shellsort.c 및 quicksort.c의 인터페이스와 구조를 활용했습니다. 원본 quicksort의 임시 피벗 덮어쓰기 및 cubePartition의 정렬 불변식 오류를 수정했습니다.
- 2026-12-21: ChatGPT에서 제출 ZIP 및 교수 피드백, 기존 보고서의 내용을 바탕으로 누락된 함수/실행 프로그램 복구, Cube 변형 재구성, 테스트 및 벤치마크 생성, 실제 실행, README와 보고서 수정안 작성에 도움을 받았습니다. 기존 제출물과 복구판을 구별하며 사용자가 코드와 결과를 검토해야 합니다.
