#include "clss.h"
#include "RoomLayouts.h"
#include <cstdlib>
using namespace std;

string elementName(int element) {
    string names[8] = { "불", "물", "바람", "번개", "풀", "얼음", "보스", "일반" };
    if (element < 0 || element > NORMAL) return "없음";
    return names[element];
}

Room::Room(int type) {
    element = type;
    turn = 0;
    cleared = false;
    rewardTaken = false;
    pendingAttack = false;  // 처음에는 예약된 공격이 없음

    // 방 구조 10개 중 하나를 무작위로 선택
    const int layoutIndex = rand() % 10;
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
    int dx = 0;  // 가로 이동 방향
    int dy = 0;  // 세로 이동 방향

    if (key == 'w') dy = -1;
    if (key == 's') dy = 1;
    if (key == 'a') dx = -1;
    if (key == 'd') dx = 1;

    // 이동 키가 아니면 종료
    if (dx == 0 && dy == 0) return;

    // 번개: 전투 중에는 장애물을 만날 때까지 이동
    if (element == LIGHTNING && !cleared) {
        player.dx = dx;
        player.dy = dy;

        while (true) {
            int nx = player.x + dx;  // 다음 가로 위치
            int ny = player.y + dy;  // 다음 세로 위치

            // 벽이면 이동하지 않고 정지
            if (isWall(nx, ny)) break;

            int target = monsterAt(nx, ny);

            player.x = nx;
            player.y = ny;

            // 몬스터가 있으면 처치하고 그 위치에서 정지
            if (target != -1) {
                monsters[target].hp = 0;
                player.heal(player.healOnHit);
                break;
            }
        }

        return;
    }

    // 다른 방 또는 클리어한 방에서는 기존 이동 사용
    int steps = 1;
    if (shift) steps = 2;

    movePlayer(player, dx, dy, steps);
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
    int hits = 0;     // 명중한 몬스터 수
    int avoided = 0;  // 회피한 몬스터 수
    int damage = player.attack;

    // 물: 플레이어가 주는 피해를 2/3로 줄인다.
    if (element == WATER) {
        damage = damage * 2 / 3;
    }

    for (int i = 0; i < static_cast<int>(monsters.size()); i++) {
        Monster& m = monsters[i];

        if (m.hp <= 0) continue;  // 죽은 몬스터는 제외
        if (!inAttackRange(player, m.x, m.y)) continue;

        // 바람: 0~99 중 0~29가 나오면 회피한다.
        if (element == WIND && rand() % 100 < 30) {
            avoided++;
            continue;
        }

        m.hp -= damage;
        if (m.hp < 0) m.hp = 0;

        // 피해를 주었을 때만 명중 회복 적용
        if (damage > 0) {
            player.heal(player.healOnHit);
        }

        hits++;
    }

    message += "공격 명중: " + to_string(hits) + "마리. ";

    if (avoided > 0) {
        message += "회피: " + to_string(avoided) + "마리. ";
    }
}

// 보스와 같은 행 또는 열에 있는지 확인한다.
bool Room::inBossAttackRange(int x, int y) const {
    if (element != BOSS) return false;

    for (int i = 0; i < static_cast<int>(monsters.size()); i++) {
        const Monster& boss = monsters[i];

        if (boss.hp <= 0) continue;

        if (bossHorizontal) {
            return y == boss.y;  // 가로 공격: 세로 좌표가 같음
        }
        else {
            return x == boss.x;  // 세로 공격: 가로 좌표가 같음
        }
    }
    return false;
}

void Room::monsterTurn(Player& player) {
    for (int i = 0; i < static_cast<int>(monsters.size()); i++) {
        Monster& m = monsters[i];
        if (m.hp <= 0 || player.hp <= 0) continue;
        // 보스 전용 패턴
        if (element == BOSS) {
            // 2, 5, 8...턴: 다음 턴 공격을 예고한다.
            if (turn % 3 == 2) {
                bossWarning = true;
                // 예고한 턴에는 이동과 근접 공격을 하지 않는다.
                continue;
            }
            // 3, 6, 9...턴: 예고한 공격을 실행한다.
            if (turn % 3 == 0) {
                if (inBossAttackRange(player.x, player.y)) {
                    int damage = m.attack - player.defense;

                    if (damage < 1) damage = 1;

                    player.takeDamage(damage);
                }
                bossWarning = false;
                // 다음 공격 방향을 반대로 바꾼다.
                bossHorizontal = !bossHorizontal;
                // 패턴 공격을 한 턴에는 추가로 이동·근접 공격하지 않는다.
                continue;
            }
        }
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

void Room::playTurn(Player& player, int key,
    string& message, bool shift) {

    // 이동과 공격 이외의 키는 턴을 진행하지 않는다.
    if (key != 'w' && key != 's' &&
        key != 'a' && key != 'd' && key != ' ') {
        return;
    }

    turn++;
    message = "";

    // 클리어한 방에서는 이동만 처리한다.
    if (cleared) {
        if (key != ' ') {
            moveForKey(player, key, shift);
        }
        return;
    }

    // 이전 턴에 예약한 공격을 따로 기억한다.
    bool attackNow = pendingAttack;
    pendingAttack = false;

    // 이번 입력 처리
    if (key == ' ') {
        if (element == ICE) {
            // 얼음 방에서는 이번 공격을 다음 턴으로 예약
            pendingAttack = true;
            message += "공격 예약. ";
        }
        else {
            playerAttack(player, message);
        }
    }
    else {
        moveForKey(player, key, shift);
    }

    // 얼음: 이동까지 끝난 현재 위치와 방향에서 공격
    if (attackNow) {
        playerAttack(player, message);
    }

    // 불: 전투 중 진행한 한 턴마다 체력 2 감소
    if (element == FIRE) {
        player.takeDamage(2);
        message += "불 피해 2. ";
    }

    // 플레이어가 죽었으면 남은 처리를 하지 않는다.
    if (player.hp <= 0) return;

    // 몬스터를 모두 처치했는지 확인
    if (livingCount() == 0) {
        cleared = true;
        pendingAttack = false;
        bossWarning = false;

        player.heal(5);  // 방 클리어 시 체력 5 회복

        // 수집 대상인 6가지 원소 방만 기록
        if (element >= FIRE && element <= ICE) {
            player.clearedRooms[element] = true;
        }

        message += "방 클리어! 체력 5 회복. ";
        return;
    }

    // 살아 있는 몬스터들이 이동하거나 공격한다.
    monsterTurn(player);

    if (player.hp <= 0) return;

    // 풀: 살아 있는 몬스터의 체력 2 회복
    if (element == GRASS) {
        for (int i = 0; i < static_cast<int>(monsters.size()); i++) {
            Monster& m = monsters[i];

            if (m.hp <= 0) continue;  // 죽은 몬스터는 부활하지 않음

            m.hp += 2;

            if (m.hp > m.maxHp) {
                m.hp = m.maxHp;
            }
        }

        message += "몬스터 체력 2 회복. ";
    }
}