#include "Game.h"
#include "Console.h"
#include <iostream>
#include <vector>
#include <string>
#include <cstdlib>
#include <windows.h>
using namespace std;

// 맵 문자에 맞는 색상으로 출력한다.
void printMapChar(char tile) {
    // 콘솔 출력 창을 다루기 위한 값
    HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);

    // 현재 글자색과 배경색을 저장한다.
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (!GetConsoleScreenBufferInfo(console, &info)) {
        std::cout << tile;
        return;
    }

    int color = 7;  // 기본 색상: 회색

    if (tile == 'M' || tile == 'B' || tile == 'X') {
        color = 12;       // 몬스터: 밝은 빨강
    }
    else if (tile == '@') {
        color = 9;        // 포탈: 밝은 파랑
    }
    else if (tile == '$') {
        color = 14;       // 아이템: 밝은 노랑
    }
    else if (tile == 'v' || tile == '^' || tile == '<' || tile == '>') {
        color = 10;
    }

    SetConsoleTextAttribute(console, color);
    std::cout << tile;

    // 다음에 출력할 글자는 기존 색상으로 복원
    SetConsoleTextAttribute(console, info.wAttributes);
}

// 선언 순서: 화면 출력 -> 선택 메뉴 -> 보상 -> 게임 진행
void drawGame(const Player& player, const Room& room, const string& message) {
	system("cls");
    cout << "  TEXT_ROOMAKER_2\n\n";
    for (int y = 0; y < Room::HEIGHT; y++) {
        cout << "  ";
        for (int x = 0; x < Room::WIDTH; x++) {
            char symbol = room.map[y][x];
            // 공격 예고 범위는 X로 표시한다.
            // 바깥 테두리는 유지하고, 내부 벽 위에는 X를 표시한다.
            if (room.bossWarning && !room.cleared &&
                x > 0 && x < Room::WIDTH - 1 &&
                y > 0 && y < Room::HEIGHT - 1 &&
                room.inBossAttackRange(x, y)) {
                symbol = 'X';
            }
            if (room.cleared && x == 2 && y == 2) symbol = '@';
            if (room.cleared && !room.rewardTaken && x == 10 && y == 6) symbol = '$';
            int monster = room.monsterAt(x, y);
            if (monster != -1) {
                symbol = 'M';
                if (room.element == BOSS) symbol = 'B';
            }
            if (x == player.x && y == player.y) symbol = player.getSymbol();
            printMapChar(symbol);
            cout << ' ';  // 한 칸을 문자 + 공백으로 출력
        }
        cout << "    ";
        if (y == 0) cout << "[ PLAYER ]";
        if (y == 2) cout << "HP : " << player.hp << " / " << player.maxHp;
        if (y == 3) cout << "ATK: " << player.attack;
        if (y == 4) cout << "DEF: " << player.defense;
        if (y == 5) cout << "HEAL / HIT: " << player.healOnHit;
        if (y == 7) cout << "ROOM: " << elementName(room.element);
        if (y == 8) cout << "TURN: " << room.turn;
        if (y == 9) cout << "ENEMIES: " << room.livingCount();
        cout << '\n';
    }
    cout << "\n  " << message << '\n';
    cout << "\n  방 효과: ";

    if (room.cleared) {
        if (room.element == NORMAL) { cout << "클리어 완료"; }
        else { cout << "클리어 완료 - 효과 해제"; }
    }
    else {
        switch (room.element) {
        case NORMAL:
            cout << "효과 없음.";
            break;
        case FIRE:
            cout << "매 턴 플레이어 체력 2 감소";
            break;

        case WATER:
            cout << "플레이어가 주는 피해가 2/3로 감소";
            break;

        case WIND:
            cout << "몬스터가 30% 확률로 공격 회피";
            break;

        case LIGHTNING:
            cout << "이동 시 벽 앞까지 돌진, 만난 몬스터를 처치하고 정지";
            break;

        case GRASS:
            cout << "매 턴 살아 있는 몬스터 체력 2 회복";
            break;

        case ICE:
            cout << "공격이 다음 턴의 위치와 방향에서 실행";
            break;

        case BOSS:
            cout << "보스가 3턴마다 가로/세로 번갈아 공격. 붉은 X는 다음 턴 공격 예고";
            break;
        }
    }

    cout << '\n';
    cout << "  이동: 방향키/WASD | Shift+이동: 2칸 | 공격: Space | 타이틀: Esc\n";
    cout << "  $: 보상 상자 | @: 포탈\n\n";
}

// 방 아래에 선택지를 출력한다. 메뉴 선택은 턴을 소모하지 않는다.
int chooseInRoom(const Player& player, const Room& room, const string& prompt,
    const vector<string>& options) {
    int selected = 0;
    while (true) {
        drawGame(player, room, prompt);
        for (int i = 0; i < static_cast<int>(options.size()); i++) {
            if (i == selected) cout << "> ";
            else cout << "  ";
            cout << options[i] << '\n';
        }
        cout << "\n  위/아래: 선택 | Enter: 확인 | Esc: 취소\n";
		int key = readInput().key;
        if (key == 27) return -1;
        if (key == 'w' && selected > 0) selected--;
        if (key == 's' && selected + 1 < static_cast<int>(options.size())) selected++;
        if (key == 13) return selected;
    }
}

int selectRune(const Player& player, const Room& room) {
    vector<string> options;  // 화면에 표시할 선택지
    vector<int> types;       // 각 선택지에 해당하는 원소 번호
    // 룬을 획득한 순서대로 선택지를 만든다.
    for (int i = 0; i < static_cast<int>(player.runeOrder.size()); i++) {
        int element = player.runeOrder[i];
        string name = elementName(element) + "의 룬";

        // 해당 원소의 방을 클리어했다면 O 표시
        if (player.clearedRooms[element]) {
            name += " O";
        }

        options.push_back(name);
        types.push_back(element);
    }
    // 합성 룬은 마지막에 표시한다.
    if (player.combinedRune) {
        options.push_back("합성 룬 - 보스 방");
        types.push_back(BOSS);
    }
    // 선택지가 없는 경우 메뉴를 열지 않는다.
    if (options.empty()) return -1;
    int selected = chooseInRoom(
        player, room,
        "다음 방을 생성할 룬을 선택하세요.",
        options
    );
    if (selected == -1) return -1;
    return types[selected];
}

// 카드 3개를 가로로 표시하고 선택한 위치를 반환한다.
int chooseCard(const Player& player, const Room& room,
    const string& prompt, const vector<int>& cards) {

    int selected = 0;  // 현재 선택한 카드 위치: 0, 1, 2

    // 각 문자열의 출력 폭을 같게 맞춘다.
    // 한글 한 글자는 콘솔에서 보통 두 칸을 차지한다.
    string titles[4] = {
        "      힘      ",
        "     흡수     ",
        "     활력     ",
        "     수호     "
    };

    string effects[4] = {
        "  공격력 +4   ",
        " 명중 회복 +2 ",
        " 최대체력 +20 ",
        "  방어력 +2   "
    };

    string details[4] = {
        "              ",
        "              ",
        " 현재체력 +20 ",
        "              "
    };

    while (true) {
        drawGame(player, room, prompt);

        // 선택한 카드 위에 표시
        for (int i = 0; i < 3; i++) {
            if (i == selected) { cout << "       vv           "; }
            else { cout << "                    "; }
        } cout << '\n';

        // 카드의 각 줄을 왼쪽 카드부터 차례대로 출력
        for (int line = 0; line < 7; line++) {
            for (int i = 0; i < 3; i++) {
                int card = cards[i];  // 실제 카드 종류 번호
                if (line == 0 || line == 6) { cout << "+--------------+"; }
                else if (line == 1) { cout << "|" << titles[card] << "|"; }
                else if (line == 3) { cout << "|" << effects[card] << "|"; }
                else if (line == 4) { cout << "|" << details[card] << "|"; }
                else { cout << "|              |"; }
                cout << "    ";  // 카드 사이 간격
            }
            cout << '\n';
        }
        cout << "\n  좌/우 또는 A/D: 선택";
        cout << " | Enter: 확인 | Esc: 취소\n";

        int key = readInput().key;

        if (key == 'a' && selected > 0) {
            selected--;
        }

        if (key == 'd' && selected < 2) {
            selected++;
        }

        if (key == 13) return selected;
        if (key == 27) return -1;
    }
}

bool takeReward(Player& player, Room& room) {
    int cards[4] = { 0, 1, 2, 3 };
    // 배열을 섞은 후 앞의 3개를 사용: 같은 카드가 한 선택지에 중복되지 않는다.
    for (int i = 3; i > 0; i--) {
        int j = rand() % (i + 1);
        int temp = cards[i]; cards[i] = cards[j]; cards[j] = temp;
    }
    int reward;
    if (room.element == NORMAL) {
        reward = rand() % 6;  // 시작 방: 6가지 룬 중 무작위
    }
    else {
        reward = (room.element + 1) % 6;  // 원소 방: 기존 보상 순서
    }
    // 섞은 카드 중 앞의 3개를 카드 화면에 전달
    vector<int> cardOptions;

    for (int i = 0; i < 3; i++) {
        cardOptions.push_back(cards[i]);
    }

    string prompt = "보상: " + elementName(reward) + "의 룬 / 카드 1장을 선택하세요.";
    prompt += "\n  보유 룬:";
    bool hasRune = false;
    for (int i = 0; i < 6; i++) {
        if (player.runes[i]) { prompt += " " + elementName(i); hasRune = true; }
    }
    if (!hasRune) prompt += " 없음";
    if (player.combinedRune) prompt += " 합성 룬";
    int selected = chooseCard(player, room, prompt, cardOptions);
    if (selected == -1) return false;
    player.applyCard(cards[selected]);
    player.addRune(reward);
    room.rewardTaken = true;
    return true;
}

void playGame() {
    Player player;
    Room room(NORMAL);
    int nextElement = -1;
    string message = "몬스터를 모두 처치하세요.";

    while (player.hp > 0) {
        drawGame(player, room, message);
        KeyInput input = readInput();
        int key = input.key;
        if (key == 27) return;
        // 무관한 키는 턴과 상호작용을 진행시키지 않는다.
        if (key != 'w' && key != 's' && key != 'a' && key != 'd' && key != ' ') continue;
        room.playTurn(player, key, message, input.shift);
        if (player.hp <= 0) break;
        if (!room.cleared) continue;

        if (room.element == BOSS) {
            drawGame(player, room, "보스 처치! Text_Roomaker_2 클리어!");
            cout << "  아무 키를 누르면 타이틀로 돌아갑니다.\n";
            readInput();
            return;
        }

        if (!room.rewardTaken && player.x == 10 && player.y == 6) {
            if (takeReward(player, room)) {
                nextElement = selectRune(player, room);
                message = "보상 획득! 왼쪽 위 @ 포탈로 이동하세요.";
                if (player.combinedRune) message += " 합성 룬이 완성되었습니다!";
            }
        }
        if (player.x == 2 && player.y == 2) {
            if (!room.rewardTaken) {
                message = "중앙 $에서 보상을 먼저 받으세요.";
            }
            else {
                // 아직 룬을 고르지 않았을 때만 선택 메뉴를 연다.
                if (nextElement == -1) nextElement = selectRune(player, room);
                if (nextElement != -1) {
                    room = Room(nextElement);
                    player.x = 18; player.y = 10;
                    player.dx = -1; player.dy = 0;
                    nextElement = -1;
                    message = "새 방에 입장했습니다.";
                }
            }
        }
    }
    drawGame(player, room, "체력이 0이 되었습니다. GAME OVER");
    cout << "  아무 키를 누르면 타이틀로 돌아갑니다.\n";
    readInput();
}

void showTutorial() {
    system("cls");
    cout << "  [ Text_Roomaker_2 - 튜토리얼 ]\n\n";
    cout << "  방의 원소는 보상 룬과 전투 효과를 결정합니다.\n";
    cout << "  방향키/WASD: 이동과 방향 전환 / Shift+이동: 2칸(1턴) / Space: 공격\n";
    cout << "  이동 또는 공격 1회 = 1턴. 메뉴 조작은 턴을 소모하지 않습니다.\n";
    cout << "  벽이나 적에 막혀도 방향은 바뀌고 턴이 진행됩니다.\n\n";
    cout << "  오른쪽을 볼 때 공격 범위(X):\n  XX\n  >X\n  XX\n\n";
    cout << "\n  모든 적 처치 -> 중앙 $ 상자 -> 카드 1장 -> 다음 방 룬 선택 -> @ 포탈\n";
    cout << "  클리어 후에는 일반 이동과 Shift 이동을 사용할 수 있습니다.\n";
    cout << "  보상 순환: 불 -> 물 -> 바람 -> 번개 -> 풀 -> 얼음 -> 불\n";
    cout << "  룬은 소모되지 않습니다. 여섯 종류를 모으면 합성 룬이 추가됩니다.\n";
    cout << "  합성 룬으로 보스 방을 열고 보스를 처치하세요!\n\n";
    cout << "  아무 키: 돌아가기\n";
    readInput();
}

int titleMenu() {
    string options[3] = { "시작", "종료", "튜토리얼" };
    int selected = 0;
    while (true) {
        system("cls");
        cout << "\n  ===========================================\n";
        cout << "                  TEXT\n";
        cout << "               R O O M A K E R   2\n";
        cout << "  ===========================================\n\n";
        for (int i = 0; i < 3; i++) {
            if (i == selected) cout << "  > "; else cout << "    ";
            cout << options[i];
            if (i == 0) cout << "                 #########";
            if (i == 1) cout << "                 # > M @ #";
            if (i == 2) cout << "             #########";
            cout << '\n';
        }
        cout << "\n  위/아래: 선택 | Enter: 확인\n";
        int key = readInput().key;
        if (key == 27) return 1;
        if (key == 'w' && selected > 0) selected--;
        if (key == 's' && selected < 2) selected++;
        if (key == 13) return selected;
    }
}
