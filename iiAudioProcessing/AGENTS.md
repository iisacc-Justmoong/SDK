# iiAudioProcessing 에이전트 지침

[동작 계약](docs/Specification.md)을 먼저 읽는다. PCM 처리와 파일·장치·코덱 경계를 지키고 테스트 및 문서 쌍을 함께 갱신한다. 빌드에는 iiSDKBuilder와 이 프로젝트의 `build/`를 사용한다.

Markdown 변경 후 `python3 -B tools/sync_docs.py`로 구조화 문서를 갱신하고 `--check`로 확인한다.
