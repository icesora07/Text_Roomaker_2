#pragma once
#include <string>
#include <vector>
#include "struct.h"

// 상태와 그 상태를 바꾸는 함수는 같은 클래스에 둔다.
// 원소 번호는 보상 순서와 같게 배치한다.
enum Element { FIRE, WATER, WIND, LIGHTNING, GRASS, ICE, BOSS };

class Player {
public:
    // 처음 배우기 쉽게 데이터는 public으로 두었다.
    int x, y;
    int dx, dy;           // 바라보는 방향: 오른쪽이면 (1, 0)
    int hp, maxHp;
    int attack, defense;
    int healOnHit;        // 몬스터에게 실제 피해를 주었을 때 회복량
    bool runes[6];
    bool combinedRune;
    std::vector<int> runeOrder;     // 룬을 처음 획득한 순서
    bool clearedRooms[6] = {};     // 각 원소 방의 클리어 여부

    Player();
    char getSymbol() const;
    void takeDamage(int damage);
    void heal(int amount);
    void addRune(int element);
    void applyCard(int card);
};

class Monster {
public:
    int x;       // 몬스터의 가로 위치
    int y;       // 몬스터의 세로 위치
    int hp;      // 현재 체력
    int maxHp;   // 최대 체력
    int attack;  // 공격력
};

class Room {
public:
    static const int WIDTH = 21;
    static const int HEIGHT = 13;
    std::vector<std::string> map;
    std::vector<Monster> monsters;
    int element;
    int turn;
    bool cleared;
    bool rewardTaken;

    Room(int type);
    bool isWall(int x, int y) const;
    int monsterAt(int x, int y) const;
    int livingCount() const;
    void movePlayer(Player& player, int dx, int dy, int steps = 1);
    void moveForKey(Player& player, int key, bool shift);
    bool inAttackRange(const Player& player, int x, int y) const;
    void playerAttack(Player& player, std::string& message);
    void monsterTurn(Player& player);
    void playTurn(Player& player, int key, std::string& message, bool shift = false);
};

std::string elementName(int element);
