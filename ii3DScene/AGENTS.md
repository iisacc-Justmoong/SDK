# ii3DScene 에이전트 지침

- 편집은 `ii::scene3d::apply`의 값 기반 트랜잭션이다. 입력은 보존하고 결과 리비전, 변경·삭제 ID를 호출자가 통지한다. C 바인딩과 단일 `execute` 진입점을 가진 Python 바인딩도 같은 구현을 사용한다. 이전 C++ 이름은 Core 장면과 함께 사용하지 않는 소비자에서만 `II3DSCENE_ENABLE_LEGACY_NAMESPACE`로 선택할 수 있으며 C++ 소비자는 다시 빌드한다.
- 계층과 그룹은 기하 소유나 병합이 아니다. 자산 ID, 표면 ID 및 보수적 경계는 앱이 공급한다. 그룹화는 형제 객체만 허용하며 월드 변환을 유지한다.
- 바닥은 +Y 기준이며 모든 기하 하위 항목에 로컬 경계가 필요하다. 표면 페인팅 대상은 기하 ID가 바뀌면 무효화한다.
- [계약](docs/contract.md), [메시 처리 분리 판단](docs/mesh-processing-decision.md) 및 짝을 이루는 JSON을 함께 유지한다. iiSDKBuilder와 iiSDKCore Contracts를 사용하고 기능 SDK 간 결합은 앱에서 수행한다.
- 소스 변경 시 `build/`에서 빌드와 자동 테스트를 수행한다. 앱 실행이나 GUI 조작을 암묵적으로 수행하지 않는다.
