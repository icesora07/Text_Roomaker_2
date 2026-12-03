#include "clss.h"

Player::Player() {
    x = 18; y = 10;
    dx = -1; dy = 0;
    maxHp = 120; hp = maxHp;
    attack = 12; defense = 2;
    healOnHit = 0;
    combinedRune = false;
    for (int i = 0; i < 6; i++) runes[i] = false;
}

char Player::getSymbol() const {
    if (dx == 1) return '>';
    if (dx == -1) return '<';
    if (dy == -1) return '^';
    return 'v';
}

void Player::takeDamage(int damage) {
    if (damage > 0) hp -= damage;
    if (hp < 0) hp = 0;
}

void Player::heal(int amount) {
    hp += amount;
    if (hp > maxHp) hp = maxHp;
}

void Player::addRune(int element) {
    if (element < 0 || element >= 6) return;

    // 처음 획득한 룬만 순서에 추가한다.
    if (!runes[element]) {
        runeOrder.push_back(element);
    }
    runes[element] = true;

    // 모든 룬을 모았는지 확인한다.
    combinedRune = true;
    for (int i = 0; i < 6; i++) {
        if (!runes[i]) combinedRune = false;
    }
}

void Player::applyCard(int card) {
    if (card == 0) attack += 4;
    if (card == 1) healOnHit += 2;
    if (card == 2) { maxHp += 20; heal(20); }
    if (card == 3) defense += 2;
}
