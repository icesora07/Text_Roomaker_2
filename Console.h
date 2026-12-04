#pragma once
// 키와 Shift 상태를 같은 입력 이벤트에서 읽는다. 메뉴에서는 key만 사용한다.
struct KeyInput {
    int key;
    bool shift;
};
void setupConsole();
KeyInput readInput();

