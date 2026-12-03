#include <cstdlib>
#include <ctime>
#include "Console.h"
#include "Game.h"

int main() {
    // 난수 초기화는 프로그램 시작 시 한 번만 한다.
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
    setupConsole();
    while (true) {
        int menu = titleMenu();
        if (menu == 0) playGame();
        if (menu == 1) break;
        if (menu == 2) showTutorial();
    }
    return 0;
}
