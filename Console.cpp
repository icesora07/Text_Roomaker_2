#include "Console.h"
#include <cstdlib>

#define NOMINMAX
#include <windows.h>

void setupConsole() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

}

void clearScreen() {
    // 첫 버전은 읽기 쉬운 화면 전체 지우기 방식. 입력이 있을 때만 호출한다.
    std::system("cls");
}

KeyInput readInput() {
    // Shift는 나중에 따로 조회하지 않고, 방향키가 눌린 순간의 상태를 읽는다.
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    INPUT_RECORD event;
    DWORD count;
    while (ReadConsoleInputW(input, &event, 1, &count) && count == 1) {
        if (event.EventType != KEY_EVENT || !event.Event.KeyEvent.bKeyDown) continue;
        const KEY_EVENT_RECORD& press = event.Event.KeyEvent;
        int key = 0;
        switch (press.wVirtualKeyCode) {
        case VK_UP: case 'W': key = 'w'; break;
        case VK_DOWN: case 'S': key = 's'; break;
        case VK_LEFT: case 'A': key = 'a'; break;
        case VK_RIGHT: case 'D': key = 'd'; break;
        case VK_RETURN: key = 13; break;
        case VK_ESCAPE: key = 27; break;
        case VK_SPACE: key = ' '; break;
        case VK_SHIFT: case VK_CONTROL: case VK_MENU: continue;
        default: key = press.uChar.UnicodeChar; break;
        }
        return {key, (press.dwControlKeyState & SHIFT_PRESSED) != 0};
    }
    return {27, false};
}

// 메뉴는 Shift 여부와 무관하게 방향만 사용한다.
int readKey() { return readInput().key; }

