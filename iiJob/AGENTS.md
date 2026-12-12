# iiJob agent instructions

- Keep public APIs C++23 and Qt-free; use iiSDKCore Contracts and keep other SDK modules independent.
- The application owns authorization, worker lifetime and database-file creation.
- Never retry an unknown side effect until the host has verified its outcome.
- Preserve successful items and attempt history when retrying failures.
- Put builds under `build/` and temporary test resources under `resources/`.
- Update the paired Markdown and agent JSON when changing documentation.

---
수정: Codex (GPT) · 2026-12-10 01:22 KST · 공통 SDK 계약과 라이선스 서술 정리

## 작성·변경 기록

- 변경: Codex | 2026-12-10T01:22:00+09:00 | 공통 Core 계약과 문서 정합성 반영.
