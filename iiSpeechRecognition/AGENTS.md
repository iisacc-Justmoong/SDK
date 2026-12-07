# iiSpeechRecognition 에이전트 지침

[동작 계약](docs/Specification.md)을 먼저 읽는다. 오디오 입력 지원과 시간 정렬된 전사 지원을 따로 검증한다. 모델·백엔드 실행과 시퀀스 매핑을 암묵적으로 수행하지 않고 테스트와 문서 쌍을 함께 갱신한다. iiSDKBuilder와 이 프로젝트의 `build/`를 사용한다.

Markdown 변경 후 `python3 -B tools/sync_docs.py`로 구조화 문서를 갱신하고 `--check`로 확인한다.
