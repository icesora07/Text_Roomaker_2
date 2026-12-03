#include "clss.h"
#include "RoomLayouts.h"
#include <cstdlib>
using namespace std;

string elementName(int element) {
    string names[7] = { "불", "물", "바람", "번개", "풀", "얼음", "보스" };
    if (element < 0 || element > 6) return "없음";
    return names[element];
}

Room::Room(int type) {
    element = type;
    turn = 0;
    cleared = false;
    rewardTaken = false;

    // 원소와 관계없이 같은 방 구조 4개 중 하나를 뽑는다.
    const int layoutIndex = rand() % 4;
    for (int y = 0; y < HEIGHT; y++) map.push_back(ROOM_MAPS[layoutIndex][y]);

    int count = 4;
    if (element == BOSS) count = 1;
    for (int i = 0; i < count; i++) {
        Monster m;
        // 시작 지점 근처에는 생성하지 않는다. 겹치는 좌표도 다시 뽑는다.
        do {
            m.x = 2 + rand() % 14;
            m.y = 2 + rand() % 7;
        } while (isWall(m.x, m.y) || monsterAt(m.x, m.y) != -1);
        m.maxHp = 18; m.attack = 6;
        if (element == BOSS) { m.maxHp = 150; m.attack = 16; }
        m.hp = m.maxHp;
        monsters.push_back(m);
    }
}

bool Room::isWall(int x, int y) const {
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return true;
    return map[y][x] == '#';
}

int Room::monsterAt(int x, int y) const {
    for (int i = 0; i < static_cast<int>(monsters.size()); i++) {
        if (monsters[i].hp > 0 && monsters[i].x == x && monsters[i].y == y)
            return i;
    }
    return -1;
}

int Room::livingCount() const {
    int count = 0;
    for (int i = 0; i < static_cast<int>(monsters.size()); i++) {
        if (monsters[i].hp > 0) count++;
    }
    return count;
}

void Room::movePlayer(Player& player, int dx, int dy, int steps) {
    player.dx = dx; player.dy = dy;
    int nx = player.x + dx;
    int ny = player.y + dy;

    // 두 칸 이동도 한 칸씩 검사한다. 중간의 벽, 적, 상자, 포탈을 넘지 않는다.
    for (int i = 0; i < steps; i++) {
        if (isWall(nx, ny) || monsterAt(nx, ny) != -1) break;
        player.x = nx;
        player.y = ny;
        if (cleared && nx == 2 && ny == 2) break;
        if (cleared && !rewardTaken && nx == 10 && ny == 6) break;
        nx += dx;
        ny += dy;
    }
}

void Room::moveForKey(Player& player, int key, bool shift) {
    int steps = shift ? 2 : 1;
    if (key == 'w') movePlayer(player, 0, -1, steps);
    if (key == 's') movePlayer(player, 0, 1, steps);
    if (key == 'a') movePlayer(player, -1, 0, steps);
    if (key == 'd') movePlayer(player, 1, 0, steps);
}

bool Room::inAttackRange(const Player& player, int x, int y) const {
    if (isWall(x, y)) return false;
    x -= player.x;
    y -= player.y;
    // 오른쪽 기준: 위/아래 2칸 + 오른쪽 세로 3칸 = 총 5칸
    int front = x * player.dx + y * player.dy;
    int side = x * (-player.dy) + y * player.dx;
    return (front == 1 && side >= -1 && side <= 1)
        || (front == 0 && (side == -1 || side == 1));
}

void Room::playerAttack(Player& player, string& message) {
    int hits = 0;
    for (int i = 0; i < static_cast<int>(monsters.size()); i++) {
        Monster& m = monsters[i];
        if (m.hp <= 0) continue;
        if (!inAttackRange(player, m.x, m.y)) continue;
        m.hp -= player.attack;
        if (m.hp < 0) m.hp = 0;
        player.heal(player.healOnHit);
        hits++;
    }
    message += "공격 명중: " + to_string(hits) + "마리. ";
}

void Room::monsterTurn(Player& player) {
    for (int i = 0; i < static_cast<int>(monsters.size()); i++) {
        Monster& m = monsters[i];
        if (m.hp <= 0 || player.hp <= 0) continue;
        int distance = abs(player.x - m.x) + abs(player.y - m.y);
        if (distance == 1) {
            int damage = m.attack - player.defense;
            if (damage < 1) damage = 1;
            player.takeDamage(damage);
            continue;
        }
        // 가까워지도록 한 칸 이동. 이동한 턴에는 공격하지 않는다.
        int nx = m.x, ny = m.y;
        if (player.x > m.x) nx++;
        else if (player.x < m.x) nx--;
        if (nx == m.x || isWall(nx, ny) || monsterAt(nx, ny) != -1) {
            nx = m.x;
            if (player.y > m.y) ny++;
            else if (player.y < m.y) ny--;
        }
        if (isWall(nx, ny) || monsterAt(nx, ny) != -1) {
            int direction = rand() % 4;
            int stepX[4] = { 1, -1, 0, 0 };
            int stepY[4] = { 0, 0, 1, -1 };
            nx = m.x + stepX[direction];
            ny = m.y + stepY[direction];
        }
        if (!isWall(nx, ny) && monsterAt(nx, ny) == -1
            && !(nx == player.x && ny == player.y)) {
            m.x = nx; m.y = ny;
        }
    }
}

void Room::playTurn(Player& player, int key, string& message, bool shift) {
    if (key != 'w' && key != 's' && key != 'a' && key != 'd' && key != ' ')
        return;
    turn++;
    message = "";
    // 한 번의 입력은 이동과 공격 중 하나만 실행한다.
    if (key == ' ') {
        if (!cleared) playerAttack(player, message);
    } else {
        moveForKey(player, key, shift);
    }

    if (livingCount() == 0) {
        if (!cleared) {
            message += "방 클리어!";
            // 보스를 제외한 원소 방의 클리어 기록
            if (element != BOSS) { player.clearedRooms[element] = true; }
        }
        cleared = true;
        return;
    }
    monsterTurn(player);
}
