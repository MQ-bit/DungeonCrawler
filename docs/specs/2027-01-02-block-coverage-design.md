# 막는 범위 설계

2027-01-02. 사용자가 "방패 범위를 다른 게임에서는 어떻게 하는지 조사하고 그대로 적용"해 달라고 했다.

## 1. 다른 게임

| 게임 | 막는 범위 | 방패가 향하는 쪽 |
|---|---|---|
| Dark and Darker | 무기가 방패에 실제로 닿아야 막힌다. 옆과 뒤는 막지 못하고, 큰 방패일수록 많이 가린다 | 1인칭이라 보는 쪽 |
| Vermintide 2 | 정면 각도(전체). 무기 대부분 90도, 검과 방패 120도, 철퇴와 방패 180도 | 1인칭이라 보는 쪽 |
| Valheim | 보는 쪽에서 오는 공격만 막는다 | 막기를 누르면 앞을 본다 |
| 엘든 링 | 정면만 막고 옆과 뒤는 뚫린다. 정확한 각도는 공개된 값이 없고 플레이어 짐작은 150~180도 | 고정하면 적 쪽 |

- Vermintide 2의 각도는 플레이어가 모드로 읽은 값이고, 각도 밖도 스태미나를 더 쓰고 막는다는 설명이 많다.
- 자료: [Dark and Darker 막기](https://metabot.gg/en/darkanddarker/guides/melee-combat-fundamentals-blocking-dodging), [방패 크기](https://darkanddarker.wiki.spellsandguns.com/Pavise), [Vermintide 2 각도](https://forums.fatsharkgames.com/t/how-does-push-block-angle-work/38809), [Valheim 막기](https://eip.gg/valheim/guides/how-to-block-and-parry-perfectly-valheim/), [엘든 링 대형 방패](https://steamcommunity.com/app/1245620/discussions/0/4365752664039815492/)

## 2. 전에 어긋나 있던 것

- 적을 고정하지 않고 막은 채 걸으면 몸이 걷는 쪽으로 돌았다. 재 보니 옆으로 걸으면 카메라에서 90도, 뒤로 걸으면 180도 벗어나 적의 공격이 막히지 않았다.
- 옆걸음에서는 골반이 도는데 상체가 그대로 따라 돌았다. 몸은 정면을 봐도 방패가 오른쪽 걸음에서 약 80도, 뒷걸음에서 30~45도 벗어나, 보이는 방패와 막히는 범위가 달랐다. 적을 고정했을 때도 같은 상체 블렌드를 쓴다.
- 방패와 대형 무기의 범위가 120도로 같았다.

## 3. 규칙

- 막는 동안 몸은 카메라가 보는 쪽을 향하고, 이동은 옆걸음과 뒷걸음이 된다. 도는 속도는 걸을 때와 같은 초당 500도다(완전히 뒤돌아 있으면 0.33초).
- 방패는 정면 120도(좌우 60도), 방패 없이 무기로 막으면 90도(좌우 45도)를 막는다. 투사체도 같다.
- 범위 밖과 내린 방패는 아무것도 막지 못한다.
- 보이는 방패도 막는 범위의 가운데를 향한다. 어느 쪽으로 걸어도 정면에서 10도 안이다(검과 도끼로 잰 값).
- 방패끼리는 범위가 같다. 지금 방패 여섯은 크기가 비슷하고(높이 74~86cm), 등급은 수치만 다르게 하기로 했다.

## 4. 넣지 않은 것

- 방패에 실제로 닿았는지 보는 판정: 1인칭은 방패를 위아래로 겨눌 수 있지만, 3인칭인 이 게임은 막는 자세가 하나라 머리나 다리로 온 공격을 플레이어가 막을 방법이 없다.
- 방패별 각도: 몸을 다 가리는 대형 방패가 생기면 아이템에 값을 둔다.

## 5. 구현

- `UWarriorFunctionLibrary::IsValidBlock`: 방패를 꼈는지에 따라 각도를 고른다.
- `AWarriorHeroCharacter::OnBlockingTagChanged`: 막는 동안 이동 방향 회전을 끄고 카메라 방향 회전을 켠다.
- `UWarriorHeroLinkedAnimLayer::IsStrafing`: 고정했거나 막는 중이면 `MasterAnimLayer_Hero`가 방향별 블렌드 스페이스를 쓴다.
- `ABP_Hero` 상체 블렌드의 `bMeshSpaceRotationBlend`를 켰다. 상체 몽타주(막기, 포션, 무기 꺼내기)가 골반 방향을 물려받지 않는다.
