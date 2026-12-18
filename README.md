# 🎮 Dungeon Warrior - Unreal Engine Portfolio

- 언리얼 엔진 개인 포트폴리오 프로젝트
- 프로젝트명: Warrior
- 개발 형태: 1인 개발
- 사용 엔진: Unreal Engine 5.9 (5.4에서 제작 후 업그레이드)
- 개발 언어: C++

* * *

## 📌 프로젝트 소개

Dungeon Warrior는 Unreal Engine 5.9 기반으로 제작한 3D 액션 RPG / 웨이브 서바이벌 프로토타입입니다.

입력 처리, 전투 시스템, 상태 관리, UI 연동, 웨이브 진행 구조를 중심으로 구현했습니다.

📽[시연 영상 확인]  

https://youtu.be/KUoWcPJ1syo

📜[기술 문서 확인]

https://naver.me/F8lLjVdk

[Details.md](Details.md)

* * *

## 📦 에셋 안내

강의에서 제공한 에셋과 마켓플레이스 에셋은 라이선스상 공개 레포에 올릴 수 없어 `.gitignore`로 제외했습니다.
레포에는 C++ 코드, 설정, 직접 만든 블루프린트·맵·위젯만 들어 있습니다.

- 제외한 폴더: `Content/Assets`, `Content/Medieval_Sewer_Dungeon`, `Content/ThirdPerson`, `Content/Lighting`
- 그래서 레포만 받아서 열면 메시, 애니메이션, 이펙트가 빠진 채로 열립니다. 실행 모습은 위 시연 영상에서 볼 수 있습니다.

* * *

## 🛠 기술 스택

- Unreal Engine 5.9
- C++
- Gameplay Ability System
- Gameplay Tags
- Enhanced Input
- UMG
- AI
- DataTable


* * *

## 📌 주요 구현 내용

### 전투 시스템

- Enhanced Input 기반 입력 처리
- AbilitySystemComponent를 통한 Ability 활성화 및 취소
- Gameplay Tag 기반 상태 관리
- AttributeSet 기반 체력, Rage, 대미지 후처리
- HeroUIComponent delegate 기반 UI 갱신

### 타겟 락 시스템

- 타겟 탐색
- 카메라 회전 보정
- 이동 속도 변경
- 입력 컨텍스트 전환
- 종료 시 상태 복구 처리

### 웨이브 서바이벌 시스템

- DataTable 기반 웨이브 정의
- Soft Class + Async Load 기반 적 클래스 선로딩
- 웨이브 상태 전이 관리
- Spawn Point 및 NavigationSystem 기반 위치 보정
- 웨이브 완료 후 다음 상태 전환 처리

### 데이터 기반 구성

- StartUpData로 초기 Ability / Gameplay Effect 주입
- 무기별 Ability / 입력 / 애니메이션 레이어 데이터 분리
- 캐릭터 코드 수정 없이 데이터 변경으로 기능 확장 가능하도록 구성

* * *

## 🚀 프로젝트 목표

- 상태 기반 전투 구조 설계
- GAS / Gameplay Tags 연동
- 웨이브 시스템 설계
- 런타임 안정화 및 디버깅 경험

