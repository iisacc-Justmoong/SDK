# iiDocumentSession 작업 지침

[계약](docs/Contract.md)과 [에이전트 색인](docs/agent-index.json)을 함께 유지한다. 문서의 JSON 투영은 `python3 -B src/sync_docs.py`로 갱신하고 `--check`로 검사한다. iiSDKBuilder와 프로젝트의 `build/`를 사용한다. 외부 효과와 동시 접근은 호스트가 제어한다.
