# Congregation 글로벌 메뉴의 iiSDK 모듈 배정

기준일: 2026-11-25. [글로벌 메뉴 정의](../../../../Product/Congregation/App/Application/AppMenu.h)의 당시 작업 트리와 관련 SDK 소스를 정적으로 검토한 배정 제안이다. 앱을 실행하여 메뉴를 조작한 결과는 아니며, 설치된 빌드와 현재 작업 트리는 다를 수 있다.

2026-12-03 기준 `Toggle Last State`, `Select > All`·`Reselect`, `View > 100%`·`200%`·`Fit Artboard on Screen`·`Show > Grid`·`Extras`, `Sequence > Zoom In`·`Zoom Out`은 Congregation에 연결됐다. 아래 배정과 수량은 2026-11-25 당시의 기록이므로 현재 비활성 개수로 해석하지 않는다. 실제 동작과 검증 범위는 [제품 런타임 문서](../../../../Product/Congregation/docs/NATIVE_RUNTIME.md), 상세 조작 화면이 필요해 제외한 항목은 [보류 목록](../../../../Product/Congregation/docs/GLOBAL_MENU_UI_DEFERRALS.md)을 따른다. `iiViewport`는 여전히 제안이며 나머지 당시 제안 모듈의 현재 소스 현황은 아래 기록을 따른다.

당시 메뉴 정의의 비활성 명령 162개와 빈 하위 메뉴 49개, 합계 211개를 각각 한 번씩 주 담당 모듈에 배정했다. 기존 모듈에는 137개, 신규 제안 모듈에는 74개를 배정했다. Help의 `Help unavailable`은 기능이 아닌 상태 행이므로 211개에 포함하지 않고 별도로 기록한다. 메뉴 항목 뒤의 **†**는 당시 하위 명령 없이 `No commands available`만 있던 분류이다. 분류의 세부 기능은 아직 정의되지 않았으므로 해당 배정은 잠정적이다.

기존 모듈 배정은 당시 소스 존재를 뜻하며, 그 명령의 API나 Congregation 연결이 완성되었다는 뜻은 아니다. 신규 이름은 당시 책임 배정 제안이었으며 이후 소스 현황은 아래 별도 기록을 따른다.

주 담당 외에도 Congregation이 문서·선택·현재 프레임을 전달하고 명령, 변경 이력, LVUI 뷰모델, 파일 접근과 오류 처리를 연결한다. SDK 간 직접 참조를 새로 추가하지 않고 앱이 독립 인터페이스와 콜백을 조합한다. 파일 생성과 게시는 iiFileProvider를 사용한다. 이 원칙은 기존 구현의 모든 의존성 전환이 완료되었다는 주장이 아니다. [SDK 독립성 지침](../../../AGENT.md)

2026-12-04 작업 소스의 Cut·Clear는 `iiPaintEngine` 래스터 패치, `iiSharedCanvas`의 프레임·이력과 `iiGUI` 클립보드를 연결한다. 조밀·청크 래스터는 헤드리스 검사를 통과했으며 마스크 편집과 전 데스크톱 실행 검증은 별도 미완료 항목이다.

`Image > Auto Tone`·`Auto Contrast`·`Auto Color`·`Reveal All`, `Layer > Flatten Image`·`Merge Layers`·`Merge Visible`·`Copy CSS`·`Copy SVG`, `File > Revert`, `Image > Crop`, `Image > Image Rotation`의 고정 회전·반전, `Layer > Rename Layer`, `Layer > Arrange`의 네 방향과 `Layer > Layer Mask`의 표시·숨김 생성, 삭제, 활성화·비활성화는 현재 제품에 연결되어 있다. `Fit Layer on Screen`은 현재 제품 캔버스 뷰에서 `iiSharedCanvas` 레이어 렌더·래스터화·알파 경계 조회를 조합한다. 대형 탐색 영역과 배경 의존 합성의 제한은 제품 런타임 문서에 명시한다. 제안된 `iiViewport` 모듈을 구현한 것은 아니다.

`Select > Grow`·`Similar`는 `iiPaintEngine` 0.5.5의 다중 색상 확장과 `iiSharedCanvas`의 프레임 표본·선택 이력을 제품에서 조합한다. 대형 선택 예산과 실제 플랫폼 실행 검증의 경계는 제품 런타임 문서를 따른다.

## 1. 기존 모듈에 배정한 기능

### iiSharedCanvas

문서·레이어·마스크와 저장할 선택 정보, 변경 이력 및 영상 편집 타임라인 모델을 담당한다. 필요하면 기존 API를 확장한다.

- **File > Place Linked…**
- **File > File Info…**
- **Edit > Toggle Last State**
- **Select > All Layers**
- **Select > Deselect Layers**
- **Select > Find Layers**
- **Select > Isolate Layers**
- **Select > Load Selection…**
- **Select > Save Selection…**
- **View > Pixel Aspect Ratio** †
- **Layer > Copy CSS**
- **Layer > Copy SVG**
- **Layer > Rename Layer…**
- **Layer > Layer Style** †
- **Layer > New Fill Layer** †
- **Layer > New Adjustment Layer** †
- **Layer > Layer Content Options…**
- **Layer > Layer Mask** †
- **Layer > Vector Mask** †
- **Layer > Video Layers** †
- **Layer > Rasterize** †
- **Layer > New Layer-Based Slice**
- **Layer > Group Layers**
- **Layer > Ungroup Layers**
- **Layer > Arrange** †
- **Layer > Combine Shapes** †
- **Layer > Align** †
- **Layer > Distribute** †
- **Layer > Lock Layers…**
- **Layer > Link Layers**
- **Layer > Select Linked Layers**
- **Layer > Merge Layers**
- **Layer > Merge Visible**
- **Layer > Flatten Image**
- **Image > Image Size…**
- **Image > Canvas Size…**
- **Image > Image Rotation** †
- **Image > Crop**
- **Image > Trim…**
- **Image > Reveal All**
- **Image > Duplicate…**
- **Image > Apply Image…**
- **Image > Calculations…**
- **Sequence > Sequence Settings…**
- **Sequence > Match Frame**
- **Sequence > Reverse Match Frame**
- **Sequence > Add Edit**
- **Sequence > Add Edit to All Tracks**
- **Sequence > Trim Edit**
- **Sequence > Extend Selected Edit to Playhead**
- **Sequence > Apply Video Transition**
- **Sequence > Apply Audio Transition**
- **Sequence > Apply Default Transitions to Selection**
- **Sequence > Lift**
- **Sequence > Extract**
- **Sequence > Close Gap**
- **Sequence > Go to Gap** †
- **Sequence > Linked Selection**
- **Sequence > Make Subsequence**
- **Sequence > Simplify Sequence…**
- **Sequence > Add Tracks…**
- **Sequence > Delete Tracks…**
- **Sequence > Captions** †
- **Sequence > Selection Follows Playhead**
- **Sequence > Show Through Edits**

### iiPaintEngine

비트맵 선택·변형·획·채우기와 브러시 프리셋의 계산을 담당한다.

- **Edit > Fade…**
- **Edit > Cut**
- **Edit > Paste Special** †
- **Edit > Clear**
- **Edit > Fill…**
- **Edit > Stroke…**
- **Edit > Free Transform**
- **Edit > Transform** †
- **Edit > Define Brush Preset…**
- **Select > All**
- **Select > Reselect**
- **Select > Select and Mask…**
- **Select > Modify** †
- **Select > Grow**
- **Select > Similar**
- **Select > Transform Selection**

### iiGraphicAdjust

이미지 조정·효과와 변형 알고리즘을 담당한다. 일부 명령은 새 알고리즘이나 앱 연결이 필요하다.

- **Edit > Content-Aware Fill…**
- **Edit > Content-Aware Scale**
- **Edit > Puppet Warp**
- **Edit > Perspective Warp**
- **Edit > Auto-Align Layers…**
- **Edit > Auto-Blend Layers…**
- **Edit > Sky Replacement…**
- **Select > Color Range…**
- **View > 32-bit Preview Options…**
- **Layer > Matting** †
- **Image > Adjustments** †
- **Image > Auto Tone**
- **Image > Auto Contrast**
- **Image > Auto Color**
- **Image > Analysis** †
- **Filter > Gaussian Blur**
- **Filter > Filter Gallery…**
- **Filter > Adaptive Wide Angle…**
- **Filter > Lens Correction…**
- **Filter > Liquify…**
- **Filter > Vanishing Point…**
- **Filter > Noise** †
- **Filter > Render** †
- **Filter > Video** †
- **Filter > Sharpen** †
- **Filter > Stylize** †
- **Filter > Distort** †
- **Filter > Pixelate** †
- **Filter > Blur** †
- **Filter > Blur Gallery** †
- **Filter > Other** †

### iiColorManager

문서 색상 모드, 프로파일·교정 설정과 색상 관리 계약을 담당한다. 임의의 ICC 프로파일 변환과 교정은 현재 제공 범위에 맞춰 확장해야 한다.

- **Edit > Color Settings…**
- **Edit > Assign Profile…**
- **Edit > Convert to Profile…**
- **View > Proof Setup** †
- **View > Proof Colors**
- **View > Gamut Warning**
- **Image > Mode** †

### iiVisualCodec

이미지·영상·Vision·공간 영상·3D 자산 및 CAD의 해당 구성요소를 담당한다. 기능별 모델, 알고리즘, 플랫폼 지원은 별도 확인이 필요하다.

- **File > Import** †
- **Select > Focus Area…** — `iiVisualCodec::OpenCV`
- **Select > Subject** — `iiVisualCodec::Vision`
- **Select > Sky** — `iiVisualCodec::Vision`
- **Select > New 3D Extrusion** — `iiVisualCodec::CAD`
- **Layer > Quick Export as JPG** — `iiVisualCodec::Image`
- **Layer > Export As…** — `iiVisualCodec::Image`
- **Layer > Mask All Objects** — `iiVisualCodec::Vision`
- **Sequence > Auto Reframe Sequence…** — `iiVisualCodec::Vision`
- **3D > New 3D Layer from File…** — `iiVisualCodec::Asset3D`
- **3D > Export 3D Layer…** — `iiVisualCodec::Asset3D`
- **3D > Spherical Panorama** † — `iiVisualCodec::Spatial`
- **3D > New 3D Extrusion from Selected Layer** — `iiVisualCodec::CAD`
- **3D > New 3D Extrusion from Selected Path** — `iiVisualCodec::CAD`
- **3D > New 3D Extrusion from Current Selection** — `iiVisualCodec::CAD`

### iiResource

정리할 자원의 식별과 계약을 담당한다. 실제 캐시 삭제는 자원을 소유한 모듈이 수행한다.

- **Edit > Purge** †

### iiNetwork

콘텐츠 다운로드의 네트워크 전송을 담당한다. 저장은 앱이 iiFileProvider와 연결한다.

- **3D > Download Content…**

### iiLocalDiffusion

사용자가 선택한 지원 백엔드를 통한 생성형 이미지 처리 인터페이스를 담당한다.

- **Filter > Generative filter**

### 활성화되어 있지만 불완전한 메뉴 경로

아래 항목은 위의 211개 비활성 명령·빈 하위 메뉴와 별도로 관리한다. 기능을 실제 수정할 때에는 주 담당 SDK뿐 아니라 Congregation의 연결도 함께 확인해야 한다.

- **iiSharedCanvas · iiGUI — Edit > Copy / Copy Merged:** 현재는 동일한 액션으로 연결되어 선택 영역과 선택 레이어를 사용하지 않고 프레임 0의 합성 이미지를 복사한다. 현재 프레임과 복사 대상을 구분해 생성하고 클립보드로 전달하도록 배정한다. [명령 연결](../../../../Product/Congregation/App/Application/AppMenu.h) · [복사 처리](../../../../Product/Congregation/App/Application/Application.cpp)
- **iiGUI — Edit > Undo / Redo / Copy / Copy Merged / Paste:** 텍스트 입력 위젯이 포커스를 유지한 채 메뉴 명령이 전달되면 현재 처리기는 명령을 텍스트 입력으로 전달하지 않고 반환한다. 앱이 입력 대상과 캔버스 대상을 구분하고 iiGUI가 해당 입력 대상으로 전달하는 경계를 담당한다. 키보드 입력 경로와 구분한다. [명령 처리](../../../../Product/Congregation/App/Application/Application.cpp)
- **iiSharedCanvas · iiVisualCodec — File > Export > Export…:** 현재 비트맵 내보내기는 프레임 0을 사용한다. Congregation이 현재 프레임을 지정하고 렌더와 인코딩을 연결하도록 배정한다. [내보내기 구현](../../../../Product/Congregation/App/Canvas/Artwork.cpp)
- **iiGUI · iiFileProvider — iPad의 File > Save As… 및 첫 Save:** 현재 명시적 파일명 저장 경로가 중단된다. 파일 선택과 저장 연결을 배정한다. 이미 저장 가능한 경로가 있는 Save는 별도 경로이다. [파일 대화상자 처리](../../../../Product/Congregation/App/Application/Application.cpp)
- **iiGUI · iiVisualCodec — iPad의 File > Export > Export…:** 현재 폴더 선택 뒤 `Canvas.png`라는 고정 이름을 사용한다. 파일명과 형식 선택 및 선택한 형식의 인코딩을 배정한다. [앱의 기본 파일명](../../../../Product/Congregation/App/Application/Application.cpp) · [UIKit 파일 선택기](../../../iiGUI/src/Platform/HostIOS.mm)
- **iiGUI — iPad·Android의 View > Screen Mode > Presentation 및 Window > Presentation:** 현재 앱은 상태를 변경한 뒤 호스트 전체 화면 전환을 요청하나, 해당 호스트는 전환을 지원하지 않는다. 앱이 플랫폼의 지원 범위에 따라 UI 상태와 창 동작을 조합하도록 배정한다. [앱 명령](../../../../Product/Congregation/App/Application/Application.cpp) · [iPad 호스트](../../../iiGUI/src/Platform/HostIOS.mm) · [Android 호스트](../../../iiGUI/src/Platform/HostAndroid.cpp)
- **iiGUI · iiFileProvider — Android의 New document…, Add canvas…, Open…, Save As…, 첫 Save, Export…, Place Embedded…, Image > Place image…, Edit > Preferences > Preferences…:** 현재 Android 호스트의 보조 창과 문서 선택기가 미지원이므로 이 경로를 완료할 수 없다. 플랫폼 화면·선택기와 파일 처리를 배정한다. 앱은 필요에 맞게 화면을 연결한다. [Android 호스트](../../../iiGUI/src/Platform/HostAndroid.cpp) · [앱의 창과 파일 연결](../../../../Product/Congregation/App/Application/Application.cpp)

## 2. 신규 제안 모듈에 배정한 기능

아래는 2026-11-25 작업 공간에서 해당 이름의 모듈을 확인하지 못해 새로 제안한 책임이다. 현재 소스와 설치·검증 상태는 날짜가 붙은 후속 기록을 따른다.

### iiDocumentSession

열린 문서 집합, 최근 문서와 저장·닫기 절차의 공통 계약을 담당한다.

- **File > Open As…**
- **File > Open Recent** †
- **File > Close**
- **File > Close All**
- **File > Close Others**
- **File > Save a Copy…**
- **File > Revert**

### iiAutomation

명령 시퀀스, 일괄 실행과 교체 가능한 스크립트 실행 인터페이스를 담당한다.

- **File > Automate** †
- **File > Scripts** †

### iiPrint

2D 인쇄 설정, 출력 작업과 인쇄 준비를 담당한다.

- **File > Print…**
- **File > Print One Copy**
- **Image > Trap…**

### iiCommandRegistry

명령 검색, 단축키와 메뉴·도구 모음 구성을 담당한다.

- **Edit > Search** — 명령 검색으로 잠정 해석; 문서 텍스트 검색은 iiTextServices에 배정
- **Edit > Keyboard Shortcuts…**
- **Edit > Menus…**
- **Edit > Toolbar…**

### iiTextServices

맞춤법 검사와 텍스트 검색·치환을 담당한다.

- **Edit > Check Spelling…**
- **Edit > Find and Replace Text…**

### iiPresetManager

종류에 종속되지 않는 프리셋 식별, 분류와 버전 관리를 담당한다.

- **Edit > Define Pattern…**
- **Edit > Define Custom Shape…**
- **Edit > Presets** †

### iiViewport

캔버스·타임라인의 좌표 변환, 배율, 표시 범위와 스냅 계산을 담당한다.

- **View > Pixel Aspect Ratio Correction**
- **View > Fit Layer on Screen**
- **View > Fit Artboard on Screen**
- **View > 100%**
- **View > 200%**
- **View > Print Size**
- **View > Actual Size**
- **View > Flip Horizontal**
- **View > Pattern Preview**
- **View > Extras**
- **View > Show** †
- **View > Snap**
- **View > Snap To** †
- **View > Guides** †
- **View > Lock Slices**
- **View > Clear Slices**
- **Sequence > Zoom In**
- **Sequence > Zoom Out**
- **Sequence > Snap in Timeline**

### iiDocumentVariables

문서 변수, 데이터 집합과 반복 출력용 값 결합을 담당한다.

- **Image > Variables** †
- **Image > Apply Data Set…**

### iiTimelineRender

시퀀스의 범위별 렌더 작업과 렌더 결과 관리를 담당한다.

- **Sequence > Render Effects in Work Area**
- **Sequence > Render Entire Work Area**
- **Sequence > Render Selection**
- **Sequence > Delete Render Files**
- **Sequence > Delete Work Area Render Files**

### iiAudioProcessing

오디오 믹싱, 전환 처리와 정규화를 담당한다.

- **Sequence > Render Audio**
- **Sequence > Normalize Mix Track…**

### iiSpeechRecognition

교체 가능한 음성 인식 백엔드와 시간 정보가 있는 전사 결과를 담당한다.

- **Sequence > Transcribe Sequence…**

### ii3DScene

장면 객체, 계층, 배치와 표면 페인팅 대상을 담당한다.

- **3D > Merge 3D Layers**
- **3D > Group Objects**
- **3D > Group All Objects in Scene**
- **3D > Move Objects to Ground Plane**
- **3D > Pack Objects on Ground Plane**
- **3D > New Tiled Painting from Layer**
- **3D > Paint Falloff…**
- **3D > Paint System** †
- **3D > Paint on Target Texture** †
- **3D > Select Paintable Areas**
- **3D > Create Painting Overlay** †
- **3D > Sketch with Current Brush**

### iiMeshProcessing

메시 생성·편집, UV, 단면과 단순화를 담당한다.

- **3D > New Mesh from Layer** †
- **3D > Generate UVs…**
- **3D > Split Extrusion**
- **3D > Apply Cross Section to Scene**
- **3D > Unify Scene for 3D Printing**
- **3D > Simplify Mesh…**
- **3D > Make Work Path from 3D Layer**

### ii3DRender

장면 렌더링과 렌더 결과 생성을 담당한다.

- **Filter > 3D** †
- **3D > Render 3D Layer**
- **3D > Render Document to File…**

### ii3DPrinting

3D 인쇄 설정, 출력 데이터 준비와 장치 전달을 담당한다.

- **3D > 3D Print Settings…**
- **3D > 3D Print…**

### iiHelp

문맥별 도움말 문서의 탐색과 연결을 담당한다. 실제 도움말 내용은 Congregation이 제공한다.

- **Help > 도움말** — 현재는 `Help unavailable` 상태 행만 있으며 세부 명령은 없다.

## 관련 근거와 확인 범위

- [Congregation 글로벌 메뉴 표시 계약](../../../../Product/Congregation/docs/GlobalApplicationToolbar.md)
- [iiSharedCanvas의 영상 편집 타임라인](../../../iiSharedCanvas/README.md): `TimelineProject`와 문서 소유 미디어는 `.iisc`에 저장할 수 있다. 모델은 시퀀스 렌더러나 오디오 믹서가 아니다.
- [iiGraphicAdjust의 필터·변형 범위](../../../iiGraphicAdjust/README.md): 기존 계산 기반의 재사용 가능 범위를 확인한다.
- [iiVisualCodec의 구성요소](../../../iiVisualCodec/README.md): Image, Video, Vision, OpenCV, Geometry, Asset3D, CAD 등의 분리를 확인한다.
- [iiColorManager의 현재 색상 관리 범위](../../../iiColorManager/README.md): 임의 문서·ICC 프로파일 변환 전체가 이미 지원된다고 전제하지 않는다.
- [iiPaintEngine 브러시 구성요소](../../../iiPaintEngine/README.md): `iiBrushTools`는 별도 신규 모듈 대신 `iiPaintEngine::BrushTools`와 기존 호환 패키지를 기준으로 한다.
- [레이어 마스크 작업 계약](../../../../Product/Congregation/docs/MASK_WORKFLOW.md): Layer > Layer Mask의 표시·숨김 생성, 삭제, 활성화·비활성화가 제품에 연결됐다. Apply와 From Transparency는 미구현이다.
- 생성형 기능은 폐기된 ONNX 및 ONNX Runtime을 다시 도입하지 않고 지원 중인 백엔드와 명시적으로 제공된 모델을 사용하도록 설계한다.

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

`Edit > Define Brush Preset…`은 iiSharedCanvas 합성, iiPaintEngine의 샘플 브러시와 iiPresetManager 브러시 메타데이터를 사용해 Congregation에 연결했다. 저장과 사용자 목록은 앱이 소유하며 세부 한도는 [제품 계약](../../../../Product/Congregation/docs/EDIT_DEFINE_BRUSH_PRESET.md)을 따른다.
