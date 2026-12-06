# Congregation 글로벌 메뉴 기능별 iiSDK 모듈 배정

기준일: 2026-11-25. Congregation의 글로벌 메뉴에서 당시 비활성인 명령과 비어 있던 하위 메뉴를 기능별로 나열하고, 각 기능의 주 담당 모듈과 함께 구성할 모듈을 정리했다. [메뉴 정의](../../../../Product/Congregation/App/Application/AppMenu.h)와 [기존 모듈별 배정 문서](../../../../Product/Congregation/docs/GLOBAL_MENU_SDK_ALLOCATION.md)를 기준으로 작성했다.

2026-12-03 기준 아래 표는 배정 당시의 기능 목록이며 현재 미구현 목록은 아니다. `Toggle Last State`, `Select > All`·`Reselect`, `View > 100%`·`200%`·`Fit Artboard on Screen`·`Show > Grid`·`Extras`, `Sequence > Zoom In`·`Zoom Out`은 Congregation에 연결됐다. `Image > Auto Tone`·`Auto Contrast`·`Auto Color`·`Reveal All`, `Layer > Flatten Image`·`Merge Layers`·`Merge Visible`·`Copy CSS`·`Copy SVG`, `File > Revert`, `Image > Crop`, `Image > Image Rotation`의 고정 회전·반전, `Layer > Rename Layer`, `Layer > Arrange`의 네 방향과 `Layer > Layer Mask`의 표시·숨김 생성·삭제·활성화도 제품에 연결됐다. 실제 구현·검증은 [제품 런타임 문서](../../../../Product/Congregation/docs/NATIVE_RUNTIME.md), 이번 목표에서 상세 조작 화면 때문에 제외한 항목은 [보류 목록](../../../../Product/Congregation/docs/GLOBAL_MENU_UI_DEFERRALS.md)을 따른다. 별표는 배정 당시의 신규 제안 표기이며 현재 소스 현황은 아래 기록을 따른다.

아래 211행은 당시 비활성 명령 162개와 빈 하위 메뉴 49개이다. **†**는 당시 `No commands available`만 있던 하위 메뉴로, 세부 기능이 정해지지 않았으므로 배정이 잠정적이다. Help의 `Help unavailable`은 상태 행으로 별도 기록한다. 당시 활성 상태이지만 불완전했던 경로도 별도 표에 둔다.

**`*`는 2026-11-25 당시 신규 제안 표기이다.** 별표가 없는 모듈은 당시 SDK 작업 공간에 있었다. 모듈 소스가 해당 메뉴 기능의 완성이나 앱 연결을 뜻하지는 않는다. 현재 소스 현황은 아래 기록을 따른다.

주 담당은 기능의 핵심 계약을 맡는 제안이다. 협력 모듈은 해당 문서 작업·파일 입출력·계산 등의 경계를 함께 구성할 후보이며, 실제 파일 입출력이나 해당 백엔드를 쓰지 않는 구현에서는 생략할 수 있다. 모듈 간 직접 링크나 공개 타입 의존성을 뜻하지 않는다. Congregation이 독립 인터페이스를 조합하고 제품 명령·이력·오류를 연결한다. 파일 생성은 iiFileProvider가 담당한다. [SDK 독립성 지침](../../../AGENT.md)

메뉴 화면과 설정 화면에는 LVUI와 iiGUI를 공통으로 사용한다. 표의 iiGUI는 그 공통 표시 외에 클립보드·파일 선택·플랫폼 기능처럼 별도 경계가 필요한 경우에만 적는다. 생성형 기능에는 폐기된 ONNX 및 ONNX Runtime을 다시 도입하지 않는다.

구현 시 각 SDK는 C++ API와 독립적인 연동 인터페이스, Python API를 제공한다. Congregation은 동일한 제품 명령을 AI 에이전트가 호출할 수 있도록 CLI 또는 이에 준하는 인터페이스와 MCP를 구성한다. `iiAgentApplicationInterface`를 앱의 명령 등록과 연동할 수 있지만, 현재 제품에서 이 통합이 완성되었다고 가정하지 않는다.

2026-12-04 작업 소스의 `Edit > Cut`·`Clear`는 `iiPaintEngine`의 래스터 패치, `iiSharedCanvas`의 프레임·이력, `iiGUI`의 클립보드를 연결한다. 조밀·청크 래스터와 선택은 헤드리스 검사를 통과했으며 마스크 편집과 모든 데스크톱 실행 검증은 아직 남았다. 자세한 경계는 제품 런타임 문서에 있다.

`View > Fit Layer on Screen`은 현재 제품의 캔버스 뷰가 `iiSharedCanvas`의 선택 레이어 렌더·래스터화·알파 경계 조회를 조합한다. 64메가픽셀 초과 영역과 배경 의존 합성은 아직 지원하지 않는다. 별표의 `iiViewport`는 이 동작을 제공하는 구현된 SDK가 아니라 향후 배정 제안이다.

`Select > Grow`·`Similar`는 `iiPaintEngine` 0.5.5의 색상 확장 계산과 `iiSharedCanvas` 표본·선택 이력을 제품에서 조합한다. 독립 에이전트의 C++·Python·MCP 경로도 제공한다. 현재는 64메가픽셀 또는 한 변 16384픽셀을 넘는 선택 영역을 거부한다. 실제 운영체제별 메뉴 실행은 아직 검증하지 않았다.

## File

| 기능 | 주 담당 | 협력 모듈 |
| --- | --- | --- |
| Open As… | `iiDocumentSession`* | `iiSharedCanvas`, `iiFileProvider`, `iiVisualCodec`, `iiGUI` |
| Open Recent † | `iiDocumentSession`* | `iiSharedCanvas`, `iiFileProvider` |
| Close | `iiDocumentSession`* | `iiSharedCanvas` |
| Close All | `iiDocumentSession`* | `iiSharedCanvas` |
| Close Others | `iiDocumentSession`* | `iiSharedCanvas` |
| Save a Copy… | `iiDocumentSession`* | `iiSharedCanvas`, `iiFileProvider` |
| Revert | `iiDocumentSession`* | `iiSharedCanvas`, `iiFileProvider` |
| Place Linked… | `iiSharedCanvas` | `iiResource`, `iiFileProvider`, `iiVisualCodec::Image` |
| Automate † | `iiAutomation`* | `iiAgentApplicationInterface` |
| Scripts † | `iiAutomation`* | `iiAgentApplicationInterface` |
| Import † | `iiVisualCodec` | `iiSharedCanvas`, `iiFileProvider` |
| File Info… | `iiSharedCanvas` | `iiFileProvider`, `iiVisualCodec::Image` |
| Print… | `iiPrint`* | `iiSharedCanvas`, `iiColorManager` |
| Print One Copy | `iiPrint`* | `iiSharedCanvas`, `iiColorManager` |

## Edit

| 기능 | 주 담당 | 협력 모듈 |
| --- | --- | --- |
| Toggle Last State | `iiSharedCanvas` | — |
| Fade… | `iiPaintEngine` | `iiSharedCanvas` |
| Cut | `iiPaintEngine` | `iiSharedCanvas`, `iiGUI` |
| Paste Special † | `iiPaintEngine` | `iiSharedCanvas`, `iiGUI` |
| Clear | `iiPaintEngine` | `iiSharedCanvas` |
| Search (명령 검색으로 잠정 해석) | `iiCommandRegistry`* | — |
| Check Spelling… | `iiTextServices`* | `iiSharedCanvas` |
| Find and Replace Text… | `iiTextServices`* | `iiSharedCanvas` |
| Fill… | `iiPaintEngine` | `iiSharedCanvas` |
| Stroke… | `iiPaintEngine` | `iiSharedCanvas` |
| Content-Aware Fill… | `iiGraphicAdjust` | `iiSharedCanvas` |
| Content-Aware Scale | `iiGraphicAdjust` | `iiSharedCanvas` |
| Puppet Warp | `iiGraphicAdjust` | `iiSharedCanvas` |
| Perspective Warp | `iiGraphicAdjust` | `iiSharedCanvas` |
| Free Transform | `iiPaintEngine` | `iiSharedCanvas`, `iiGraphicAdjust` |
| Transform † | `iiPaintEngine` | `iiSharedCanvas`, `iiGraphicAdjust` |
| Auto-Align Layers… | `iiGraphicAdjust` | `iiSharedCanvas`, `iiVisualCodec::OpenCV` |
| Auto-Blend Layers… | `iiGraphicAdjust` | `iiSharedCanvas` |
| Sky Replacement… | `iiGraphicAdjust` | `iiSharedCanvas`, `iiVisualCodec::Vision` |
| Define Brush Preset… | `iiPaintEngine` | `iiSharedCanvas`, `iiPresetManager`*, `iiFileProvider` |
| Define Pattern… | `iiPresetManager`* | `iiFileProvider`, `iiSharedCanvas` |
| Define Custom Shape… | `iiPresetManager`* | `iiFileProvider`, `iiSharedCanvas` |
| Purge † | `iiResource` | — |
| Presets † | `iiPresetManager`* | `iiFileProvider`, `iiSharedCanvas` |
| Color Settings… | `iiColorManager` | `iiSharedCanvas` |
| Assign Profile… | `iiColorManager` | `iiSharedCanvas` |
| Convert to Profile… | `iiColorManager` | `iiSharedCanvas` |
| Keyboard Shortcuts… | `iiCommandRegistry`* | `iiGUI`, `iiFileProvider` |
| Menus… | `iiCommandRegistry`* | `iiGUI`, `iiFileProvider` |
| Toolbar… | `iiCommandRegistry`* | `iiGUI`, `iiFileProvider` |

## Select

| 기능 | 주 담당 | 협력 모듈 |
| --- | --- | --- |
| All | `iiPaintEngine` | `iiSharedCanvas` |
| Reselect | `iiPaintEngine` | `iiSharedCanvas` |
| All Layers | `iiSharedCanvas` | — |
| Deselect Layers | `iiSharedCanvas` | — |
| Find Layers | `iiSharedCanvas` | — |
| Isolate Layers | `iiSharedCanvas` | — |
| Color Range… | `iiGraphicAdjust` | `iiSharedCanvas` |
| Focus Area… | `iiVisualCodec::OpenCV` | `iiSharedCanvas`, `iiPaintEngine` |
| Subject | `iiVisualCodec::Vision` | `iiSharedCanvas`, `iiPaintEngine` |
| Sky | `iiVisualCodec::Vision` | `iiSharedCanvas`, `iiPaintEngine` |
| Select and Mask… | `iiPaintEngine` | `iiSharedCanvas` |
| Modify † | `iiPaintEngine` | `iiSharedCanvas` |
| Grow | `iiPaintEngine` | `iiSharedCanvas` |
| Similar | `iiPaintEngine` | `iiSharedCanvas` |
| Transform Selection | `iiPaintEngine` | `iiSharedCanvas` |
| Load Selection… | `iiSharedCanvas` | — |
| Save Selection… | `iiSharedCanvas` | — |
| New 3D Extrusion | `iiVisualCodec::CAD` | `iiSharedCanvas`, `ii3DScene`* |

## View

| 기능 | 주 담당 | 협력 모듈 |
| --- | --- | --- |
| Proof Setup † | `iiColorManager` | `iiSharedCanvas` |
| Proof Colors | `iiColorManager` | `iiSharedCanvas` |
| Gamut Warning | `iiColorManager` | `iiSharedCanvas` |
| Pixel Aspect Ratio † | `iiSharedCanvas` | — |
| Pixel Aspect Ratio Correction | `iiViewport`* | `iiSharedCanvas` |
| 32-bit Preview Options… | `iiGraphicAdjust` | `iiSharedCanvas` |
| Fit Layer on Screen | `iiViewport`* | `iiSharedCanvas` |
| Fit Artboard on Screen | `iiViewport`* | `iiSharedCanvas` |
| 100% | `iiViewport`* | `iiSharedCanvas` |
| 200% | `iiViewport`* | `iiSharedCanvas` |
| Print Size | `iiViewport`* | `iiSharedCanvas`, `iiGUI` |
| Actual Size | `iiViewport`* | `iiSharedCanvas`, `iiGUI` |
| Flip Horizontal | `iiViewport`* | `iiSharedCanvas` |
| Pattern Preview | `iiViewport`* | `iiSharedCanvas` |
| Extras | `iiViewport`* | `iiSharedCanvas` |
| Show † | `iiViewport`* | `iiSharedCanvas` |
| Snap | `iiViewport`* | `iiSharedCanvas` |
| Snap To † | `iiViewport`* | `iiSharedCanvas` |
| Guides † | `iiViewport`* | `iiSharedCanvas` |
| Lock Slices | `iiViewport`* | `iiSharedCanvas` |
| Clear Slices | `iiViewport`* | `iiSharedCanvas` |

## Layer

| 기능 | 주 담당 | 협력 모듈 |
| --- | --- | --- |
| Copy CSS | `iiSharedCanvas` | `iiGUI` |
| Copy SVG | `iiSharedCanvas` | `iiGUI` |
| Quick Export as JPG | `iiVisualCodec::Image` | `iiSharedCanvas`, `iiFileProvider` |
| Export As… | `iiVisualCodec::Image` | `iiSharedCanvas`, `iiFileProvider`, `iiGUI` |
| Rename Layer… | `iiSharedCanvas` | — |
| Layer Style † | `iiSharedCanvas` | `iiGraphicAdjust` |
| New Fill Layer † | `iiSharedCanvas` | `iiGraphicAdjust` |
| New Adjustment Layer † | `iiSharedCanvas` | `iiGraphicAdjust` |
| Layer Content Options… | `iiSharedCanvas` | `iiGraphicAdjust` |
| Layer Mask † | `iiSharedCanvas` | `iiPaintEngine` |
| Vector Mask † | `iiSharedCanvas` | `iiPaintEngine` |
| Mask All Objects | `iiVisualCodec::Vision` | `iiSharedCanvas`, `iiPaintEngine` |
| Video Layers † | `iiSharedCanvas` | `iiVisualCodec::Video` |
| Rasterize † | `iiSharedCanvas` | `iiPaintEngine` |
| New Layer-Based Slice | `iiSharedCanvas` | `iiViewport`* |
| Group Layers | `iiSharedCanvas` | — |
| Ungroup Layers | `iiSharedCanvas` | — |
| Arrange † | `iiSharedCanvas` | — |
| Combine Shapes † | `iiSharedCanvas` | — |
| Align † | `iiSharedCanvas` | — |
| Distribute † | `iiSharedCanvas` | — |
| Lock Layers… | `iiSharedCanvas` | — |
| Link Layers | `iiSharedCanvas` | — |
| Select Linked Layers | `iiSharedCanvas` | — |
| Merge Layers | `iiSharedCanvas` | `iiPaintEngine` |
| Merge Visible | `iiSharedCanvas` | `iiPaintEngine` |
| Flatten Image | `iiSharedCanvas` | `iiPaintEngine` |
| Matting † | `iiGraphicAdjust` | `iiSharedCanvas` |

## Image

| 기능 | 주 담당 | 협력 모듈 |
| --- | --- | --- |
| Mode † | `iiColorManager` | `iiSharedCanvas` |
| Adjustments † | `iiGraphicAdjust` | `iiSharedCanvas` |
| Auto Tone | `iiGraphicAdjust` | `iiSharedCanvas` |
| Auto Contrast | `iiGraphicAdjust` | `iiSharedCanvas` |
| Auto Color | `iiGraphicAdjust` | `iiSharedCanvas` |
| Image Size… | `iiSharedCanvas` | `iiGraphicAdjust` |
| Canvas Size… | `iiSharedCanvas` | — |
| Image Rotation † | `iiSharedCanvas` | `iiGraphicAdjust` |
| Crop | `iiSharedCanvas` | `iiGraphicAdjust` |
| Trim… | `iiSharedCanvas` | `iiGraphicAdjust` |
| Reveal All | `iiSharedCanvas` | — |
| Duplicate… | `iiSharedCanvas` | — |
| Apply Image… | `iiSharedCanvas` | `iiGraphicAdjust` |
| Calculations… | `iiSharedCanvas` | `iiGraphicAdjust` |
| Variables † | `iiDocumentVariables`* | `iiSharedCanvas` |
| Apply Data Set… | `iiDocumentVariables`* | `iiSharedCanvas` |
| Trap… | `iiPrint`* | `iiColorManager`, `iiSharedCanvas` |
| Analysis † | `iiGraphicAdjust` | `iiSharedCanvas` |

## Sequence

| 기능 | 주 담당 | 협력 모듈 |
| --- | --- | --- |
| Sequence Settings… | `iiSharedCanvas` | — |
| Render Effects in Work Area | `iiTimelineRender`* | `iiSharedCanvas`, `iiGraphicAdjust`, `iiFileProvider` |
| Render Entire Work Area | `iiTimelineRender`* | `iiSharedCanvas`, `iiFileProvider` |
| Render Selection | `iiTimelineRender`* | `iiSharedCanvas`, `iiFileProvider` |
| Render Audio | `iiAudioProcessing`* | `iiSharedCanvas` |
| Delete Render Files | `iiTimelineRender`* | `iiFileProvider` |
| Delete Work Area Render Files | `iiTimelineRender`* | `iiFileProvider` |
| Match Frame | `iiSharedCanvas` | — |
| Reverse Match Frame | `iiSharedCanvas` | — |
| Add Edit | `iiSharedCanvas` | — |
| Add Edit to All Tracks | `iiSharedCanvas` | — |
| Trim Edit | `iiSharedCanvas` | — |
| Extend Selected Edit to Playhead | `iiSharedCanvas` | — |
| Apply Video Transition | `iiSharedCanvas` | `iiTimelineRender`* |
| Apply Audio Transition | `iiSharedCanvas` | `iiAudioProcessing`* |
| Apply Default Transitions to Selection | `iiSharedCanvas` | `iiTimelineRender`*, `iiAudioProcessing`* |
| Lift | `iiSharedCanvas` | — |
| Extract | `iiSharedCanvas` | — |
| Zoom In | `iiViewport`* | `iiSharedCanvas` |
| Zoom Out | `iiViewport`* | `iiSharedCanvas` |
| Close Gap | `iiSharedCanvas` | — |
| Go to Gap † | `iiSharedCanvas` | — |
| Snap in Timeline | `iiViewport`* | `iiSharedCanvas` |
| Linked Selection | `iiSharedCanvas` | — |
| Selection Follows Playhead | `iiSharedCanvas` | — |
| Show Through Edits | `iiSharedCanvas` | — |
| Normalize Mix Track… | `iiAudioProcessing`* | `iiSharedCanvas` |
| Make Subsequence | `iiSharedCanvas` | — |
| Auto Reframe Sequence… | `iiVisualCodec::Vision` | `iiSharedCanvas` |
| Transcribe Sequence… | `iiSpeechRecognition`* | `iiSharedCanvas` |
| Simplify Sequence… | `iiSharedCanvas` | — |
| Add Tracks… | `iiSharedCanvas` | — |
| Delete Tracks… | `iiSharedCanvas` | — |
| Captions † | `iiSharedCanvas` | — |

## Filter

| 기능 | 주 담당 | 협력 모듈 |
| --- | --- | --- |
| Gaussian Blur | `iiGraphicAdjust` | `iiSharedCanvas` |
| Generative filter | `iiLocalDiffusion` | `iiSharedCanvas` |
| Filter Gallery… | `iiGraphicAdjust` | `iiSharedCanvas` |
| Adaptive Wide Angle… | `iiGraphicAdjust` | `iiSharedCanvas` |
| Lens Correction… | `iiGraphicAdjust` | `iiSharedCanvas` |
| Liquify… | `iiGraphicAdjust` | `iiSharedCanvas` |
| Vanishing Point… | `iiGraphicAdjust` | `iiSharedCanvas` |
| 3D † | `ii3DRender`* | — |
| Noise † | `iiGraphicAdjust` | `iiSharedCanvas` |
| Render † | `iiGraphicAdjust` | `iiSharedCanvas` |
| Video † | `iiGraphicAdjust` | `iiSharedCanvas` |
| Sharpen † | `iiGraphicAdjust` | `iiSharedCanvas` |
| Stylize † | `iiGraphicAdjust` | `iiSharedCanvas` |
| Distort † | `iiGraphicAdjust` | `iiSharedCanvas` |
| Pixelate † | `iiGraphicAdjust` | `iiSharedCanvas` |
| Blur † | `iiGraphicAdjust` | `iiSharedCanvas` |
| Blur Gallery † | `iiGraphicAdjust` | `iiSharedCanvas` |
| Other † | `iiGraphicAdjust` | `iiSharedCanvas` |

## 3D

| 기능 | 주 담당 | 협력 모듈 |
| --- | --- | --- |
| New 3D Layer from File… | `iiVisualCodec::Asset3D` | `ii3DScene`*, `iiSharedCanvas`, `iiFileProvider` |
| Merge 3D Layers | `ii3DScene`* | `iiSharedCanvas` |
| Export 3D Layer… | `iiVisualCodec::Asset3D` | `ii3DScene`*, `iiSharedCanvas`, `iiFileProvider` |
| Spherical Panorama † | `iiVisualCodec::Spatial` | — |
| Download Content… | `iiNetwork` | `iiFileProvider` |
| New 3D Extrusion from Selected Layer | `iiVisualCodec::CAD` | `ii3DScene`*, `iiSharedCanvas` |
| New 3D Extrusion from Selected Path | `iiVisualCodec::CAD` | `ii3DScene`*, `iiSharedCanvas` |
| New 3D Extrusion from Current Selection | `iiVisualCodec::CAD` | `ii3DScene`*, `iiSharedCanvas` |
| New Mesh from Layer † | `iiMeshProcessing`* | `ii3DScene`*, `iiSharedCanvas` |
| Group Objects | `ii3DScene`* | `iiSharedCanvas` |
| Group All Objects in Scene | `ii3DScene`* | `iiSharedCanvas` |
| Move Objects to Ground Plane | `ii3DScene`* | `iiSharedCanvas` |
| Pack Objects on Ground Plane | `ii3DScene`* | `iiSharedCanvas` |
| New Tiled Painting from Layer | `ii3DScene`* | `iiSharedCanvas`, `iiPaintEngine` |
| Generate UVs… | `iiMeshProcessing`* | `ii3DScene`*, `iiSharedCanvas` |
| Paint Falloff… | `ii3DScene`* | `iiSharedCanvas`, `iiPaintEngine` |
| Paint System † | `ii3DScene`* | `iiSharedCanvas`, `iiPaintEngine` |
| Paint on Target Texture † | `ii3DScene`* | `iiSharedCanvas`, `iiPaintEngine` |
| Select Paintable Areas | `ii3DScene`* | `iiSharedCanvas` |
| Create Painting Overlay † | `ii3DScene`* | `iiSharedCanvas`, `iiPaintEngine` |
| Split Extrusion | `iiMeshProcessing`* | `ii3DScene`*, `iiSharedCanvas` |
| Apply Cross Section to Scene | `iiMeshProcessing`* | `ii3DScene`*, `iiSharedCanvas` |
| Unify Scene for 3D Printing | `iiMeshProcessing`* | `ii3DScene`*, `iiSharedCanvas` |
| Simplify Mesh… | `iiMeshProcessing`* | `ii3DScene`*, `iiSharedCanvas` |
| Make Work Path from 3D Layer | `iiMeshProcessing`* | `ii3DScene`*, `iiSharedCanvas` |
| Render 3D Layer | `ii3DRender`* | `ii3DScene`*, `iiSharedCanvas` |
| Render Document to File… | `ii3DRender`* | `ii3DScene`*, `iiSharedCanvas`, `iiVisualCodec::Image`, `iiFileProvider` |
| Sketch with Current Brush | `ii3DScene`* | `iiSharedCanvas`, `iiPaintEngine` |
| 3D Print Settings… | `ii3DPrinting`* | `ii3DScene`*, `iiMeshProcessing`* |
| 3D Print… | `ii3DPrinting`* | `ii3DScene`*, `iiMeshProcessing`* |

## Help

| 기능 | 주 담당 | 협력 모듈 |
| --- | --- | --- |
| 도움말: 현재 `Help unavailable` 상태만 표시 | `iiHelp`* | — |

## 활성화되어 있지만 불완전한 기능

| 기능과 현재 제한 | 주 담당 | 협력 모듈 |
| --- | --- | --- |
| Edit > Copy / Copy Merged: 둘 다 선택 영역·선택 레이어가 아닌 프레임 0의 합성 이미지를 복사 | `iiSharedCanvas` | `iiGUI` |
| 텍스트 입력이 포커스를 유지할 때 Edit > Undo / Redo / Copy / Copy Merged / Paste 메뉴 명령이 입력 대상으로 전달되지 않음 | `iiGUI` | `iiSharedCanvas` (캔버스 명령 대상과의 구분) |
| File > Export > Export…: 비트맵 내보내기가 현재 프레임 대신 프레임 0 사용 | `iiSharedCanvas` | `iiVisualCodec::Image`, `iiFileProvider` |
| iPad의 File > Save As… 및 첫 Save: 명시적 파일명 저장 경로 미지원 | `iiGUI` | `iiFileProvider`, `iiSharedCanvas` |
| iPad의 File > Export > Export…: 폴더 선택 후 파일명이 `Canvas.png`로 고정 | `iiGUI` | `iiVisualCodec::Image`, `iiFileProvider` |
| iPad·Android의 View > Screen Mode > Presentation 및 Window > Presentation: 호스트 전체 화면 전환 미지원 | `iiGUI` | — |
| Android의 New document…, Add canvas…, Open…, Save As…, 첫 Save, Export…, Place Embedded…, Image > Place image…, Edit > Preferences > Preferences…: 보조 창 또는 파일 선택기 미지원 | `iiGUI` | `iiFileProvider`, `iiSharedCanvas` (파일·문서 처리 시) |

## 경계와 현재 제공 범위

- [iiSharedCanvas](../../../iiSharedCanvas/README.md)의 `TimelineProject`는 영상 편집 모델이며, 그 자체는 시퀀스 렌더러나 오디오 믹서가 아니다. 프로젝트와 문서 소유 미디어는 `.iisc`에 저장할 수 있다.
- [iiGraphicAdjust](../../../iiGraphicAdjust/README.md)는 다수의 이미지 필터와 변형 계산을 제공한다. 각 메뉴에 필요한 옵션, 결과 적용과 이력 연결은 추가 확인이 필요하다.
- [iiVisualCodec](../../../iiVisualCodec/README.md)은 Image·Video·Vision·OpenCV·Geometry·Asset3D·CAD 등의 구성요소를 가진다. Vision 객체의 추적 ID는 호출자가 제공하며 자동 추적기가 있는 것으로 전제하지 않는다. 모델과 백엔드도 별도로 필요하다. [Vision 인터페이스](../../../iiVisualCodec/src/Vision/Vision.h)
- [iiColorManager](../../../iiColorManager/README.md)는 임의 문서의 ICC 프로파일 변환 전체를 지원한다고 주장하지 않는다. 프로파일 변환·교정과 플랫폼별 지원은 확장이 필요하다.
- 브러시 작성은 [iiPaintEngine::BrushTools](../../../iiPaintEngine/README.md)를 기준으로 한다. `iiBrushTools`는 기존 호환 패키지이며 별도 신규 모듈로 배정하지 않는다.
- [Congregation의 Layer Mask 계약](../../../../Product/Congregation/docs/MASK_WORKFLOW.md)처럼 글로벌 메뉴가 비어 있어도 앱의 다른 경로에 기능이 있을 수 있다.
- 이 문서는 소스 기반의 배정 제안이다. 앱을 실행하여 메뉴를 조작하거나 각 플랫폼에서 실제 동작을 검증한 결과는 아니다.

Congregation의 `Layer > Vector Mask` 전체 표시·숨김·제거·활성 전환은 iiSharedCanvas 벡터 자산과 마스크를 사용하며 공유 자산을 보존하고 실행 취소할 수 있다. 경로 선택에 필요한 Current Path는 미구현이다. 제품의 헤드리스 검사 결과와 플랫폼별 검증은 Congregation 계약 문서를 따른다.

Congregation의 `Edit > Purge > Histories`는 앱 소유 실행 이력을 정리하며 문서와 파일을 변경하지 않는다. 여러 열린 문서의 이력을 일괄 정리하며 나머지 Purge 항목은 별도 작업이다.

2026-12-04 현재 당시 별표로 제안된 모듈 중 `ii3DPrinting`, `ii3DRender`, `ii3DScene`, `iiAudioProcessing`, `iiAutomation`, `iiCommandRegistry`, `iiDocumentSession`, `iiDocumentVariables`, `iiPresetManager`, `iiPrint`, `iiSpeechRecognition`, `iiTextServices`, `iiTimelineRender`의 SDK 소스와 CMake 프로젝트가 존재한다. `iiHelp`, `iiMeshProcessing`, `iiViewport`는 같은 위치에서 프로젝트를 확인하지 못했다. 소스의 존재만으로 설치, 플랫폼별 검증 또는 Congregation 메뉴 연결을 뜻하지 않는다.

Congregation의 `Select > Isolate Layers`는 문서 가시성을 바꾸지 않는 선택 레이어 목록 필터다. 여러 시각 행 선택을 지원하며 그룹 자체 선택은 아직 지원하지 않는다.

Congregation의 `Select > Deselect Layers`는 선택 집합과 활성 레이어 및 마스크 편집 대상을 해제하며 픽셀 선택·문서·Undo/Redo 이력을 보존한다.

Congregation의 `Select > Find Layers` 이름 필터는 데스크톱 `iiTextServices` Unicode 검색을 사용하고 문서나 이력은 변경하지 않는다. 다른 레이어 검색 조건은 아직 구현 범위에 포함하지 않는다.

Congregation의 `View > Show > Selection Edges`는 캔버스 선택 오버레이의 창별 표시 선호를 사용한다. 기존 픽셀 선택 및 문서 이력을 보존하며 새 선택에서는 경계 표시를 복원한다.

Congregation `Select > All Layers`는 세션 선택 집합으로 구현되어 일괄 이동·검증된 병합과 Isolate Layers에 전달된다. 임의의 다중 행·그룹 선택과 일부 다중 대상 명령은 아직 지원하지 않는다.

Congregation의 `Edit > Transform` 고정 회전·반전은 선택된 지원 정적 레이어를 앱의 경계 계획과 `iiSharedCanvas` 편집 트랜잭션으로 처리한다. 픽셀 선택·마스크 및 일부 특수 레이어 대상은 아직 미구현이다.

`View > Flip Horizontal`은 현재 Congregation의 창별 캔버스 표시·입력 및 독립 에이전트 세션에 구현되어 있다. `iiViewport`는 향후 책임 배정이며 별도의 구현된 SDK 모듈을 뜻하지 않는다.

`Layer > Layer Mask > Apply`의 제한된 정적 비트맵 경로는 Congregation에서 구현했으며, 범용 래스터·애니메이션 마스크 처리의 iiSharedCanvas 배정은 계속 남아 있다.

`Layer > Layer Mask > From Transparency`의 제한된 정적 비트맵 경로는 Congregation에서 구현했다. 애니메이션이나 효과가 있는 레이어를 포함한 범용 변환은 남아 있다.

`View > Pixel Aspect Ratio` 기본 프리셋의 문서 메타데이터는 iiSharedCanvas를 사용하며 창별 `Pixel Aspect Ratio Correction`은 현재 Congregation 구현이다. iiViewport는 제안 모듈이며 구현된 SDK로 간주하지 않는다. 사용자 프리셋 생성·삭제·초기화는 구현했고 자석 올가미의 두 축 보정은 남아 있다.

Congregation의 `Layer > Link Layers`와 `Select Linked Layers`는 iiSharedCanvas의 레이어 연결 관계를 사용해 시각 레이어에 연결됐다. 그룹 자체 연결과 다중 대상 대화형 변형은 아직 남아 있다. 제품별 검증 범위는 Congregation의 `docs/LAYER_LINK_COMMANDS.md`를 따른다.

Congregation의 `Layer > Align` 및 `Distribute` 정적 레이어 경로는 iiSharedCanvas의 정렬·분포 계산과 제품의 내용 경계 측정을 조합한다. 그룹·애니메이션·효과와 마스크 가시 경계는 미지원이며 제품별 계약은 `docs/LAYER_ALIGNMENT.md`를 따른다.

2026-12-04 제품의 `File > Save a Copy…`는 `.iisc`, 지원 래스터 형식과 PSD 사본을 메뉴 및 독립 에이전트에 연결했다. 형식·손실 경고는 제품의 [사본 저장 계약](../../../../Product/Congregation/docs/FILE_SAVE_COPY.md)과 [검증 범위](../../../../Product/Congregation/docs/NATIVE_VERIFICATION.md)를 따른다.

2026-12-04 제품의 `Image > Image Rotation > Arbitrary…`는 iiSharedCanvas 회전 계획을 사용하는 각도·방향 입력과 독립 에이전트를 연결했다. 지원 범위 및 검증은 제품의 [이미지 회전 계약](../../../../Product/Congregation/docs/IMAGE_ORIENTATION_MENU.md)을 따른다.

2026-12-04 제품의 레이어 그룹 메뉴와 패널은 iiSharedCanvas 그룹 관계 및 이력에 연결되었다. 현재 지원 범위와 계속 구현할 제한은 제품의 [레이어 그룹 계약](../../../../Product/Congregation/docs/LAYER_GROUP_COMMANDS.md)을 따른다.

2026-12-04 제품의 `Select > Modify > Feather…`는 iiSharedCanvas의 밀집·타일 마스크 페더와 선택 이력을 메뉴 및 독립 에이전트에 연결했다. 지원 범위와 알고리즘 차이는 제품의 [선택 영역 페더 계약](../../../../Product/Congregation/docs/SELECT_MODIFY_FEATHER.md)을 따른다.

2026-12-04 제품의 `Select > Modify > Expand…`와 `Contract…`는 iiPaintEngine 형태학과 선택 이력을 연결했다. 정사각형 커널, 입력 범위 및 검증 제한은 제품의 [확장·축소 계약](../../../../Product/Congregation/docs/SELECT_MODIFY_EXPAND_CONTRACT.md)을 따른다.

2026-12-04 `Select > Modify > Border…`와 `Smooth…`는 iiPaintEngine의 중앙 테두리·중앙값 선택 연산을 제품 메뉴 및 독립 에이전트에 연결했다. [선택 영역 계약](../../../../Product/Congregation/docs/SELECT_MODIFY_BORDER_SMOOTH.md)에 경계와 예산을 기록한다.

2026-12-04 iiGraphicAdjust의 즉시 필터 일부를 Congregation 메뉴와 독립 에이전트에 연결했다. [제품 필터 계약](../../../../Product/Congregation/docs/FILTER_IMMEDIATE.md)에서 선택·알파·지원 범위와 검증 경계를 확인한다.

2026-12-04 Congregation에서 선택 레이어·그룹의 JPG 빠른 내보내기를 연결했다. [제품 계약](../../../../Product/Congregation/docs/LAYER_QUICK_EXPORT_JPG.md)은 설정과 보존·오류 경계를 기록한다.

2026-12-05 `iiDocumentSession` 0.1.1을 Congregation의 데스크톱 다중 문서 세션에 연결했다. 실제 연결된 명령과 형식·저장·실행 검증 범위는 [제품 문서 세션 계약](../../../../Product/Congregation/docs/FILE_DOCUMENT_SESSIONS.md)을 따른다.

`Image > Duplicate…`는 iiSharedCanvas와 iiDocumentSession을 통해 독립 미저장 문서를 만든다. 지원 범위와 병합 제한은 [제품 문서 세션 계약](../../../../Product/Congregation/docs/FILE_DOCUMENT_SESSIONS.md)을 따른다.

사용자 픽셀 비율은 Congregation 설정과 iiSharedCanvas 메타데이터를 사용한다. `Render > Clouds`와 `Difference Clouds`는 iiGraphicAdjust와 iiSharedCanvas를 조합한다. 메뉴 용량은 iiGUI가 제공하며 세부 제한은 [제품 계약](../../../../Product/Congregation/docs/VIEW_PIXEL_ASPECT.md)과 [구름 필터 계약](../../../../Product/Congregation/docs/FILTER_RENDER_CLOUDS.md)을 따른다.

`View > Snap`의 격자·문서 경계는 현재 Congregation의 독립 좌표 계산으로 구현했다. 안내선·레이어·슬라이스 및 별도 `iiViewport` 모듈은 아직 구현 상태로 표시하지 않는다. [제품 맞춤 계약](../../../../Product/Congregation/docs/VIEW_SNAP.md)을 따른다.

`File > Print One Copy`는 현재 iiPrint 배치와 문서 사본을 사용하여 Congregation의 CUPS·Windows 어댑터에 연결했다. 상세 인쇄 화면과 실제 장치 출력 검증을 뜻하지 않는다. [제품 인쇄 계약](../../../../Product/Congregation/docs/FILE_PRINT_ONE_COPY.md)을 따른다.

`View > Snap To > Layers`는 현재 iiSharedCanvas의 레이어와 투명 경계 데이터를 사용해 Congregation에 연결했다. 지원하는 콘텐츠와 실패 조건은 [제품 맞춤 계약](../../../../Product/Congregation/docs/VIEW_SNAP.md)을 따른다.

`Edit > Define Brush Preset…`의 구현은 iiSharedCanvas, iiPaintEngine 및 iiPresetManager를 연결하며, 상세 동작과 아직 구현하지 않은 명령은 [제품 계약](../../../../Product/Congregation/docs/EDIT_DEFINE_BRUSH_PRESET.md)과 보류 목록을 따른다.
