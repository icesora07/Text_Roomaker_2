#pragma once  // 이 헤더 파일이 하나의 cpp에서 중복으로 포함되는 것을 방지
#include <string>  // 문자열 자료형인 std::string을 사용하기 위해 포함
#include <vector>  // 크기가 변하는 배열인 std::vector를 사용하기 위해 포함

enum Element { FIRE, WATER, WIND, LIGHTNING, GRASS, ICE, BOSS, NORMAL };

class Player {  // 플레이어의 정보와 기능을 묶는 클래스 정의 시작
public:  // 아래 변수와 함수에 클래스 외부에서도 접근할 수 있도록 설정
    int x, y;  // 플레이어의 현재 위치: x는 가로, y는 세로
    int dx, dy;  // 바라보는 방향: 오른쪽(1,0), 왼쪽(-1,0), 위(0,-1), 아래(0,1)
    int hp, maxHp;  // hp는 현재 체력, maxHp는 최대 체력
    int attack, defense;  // attack은 공격력, defense는 방어력
    int healOnHit;  // 공격이 명중했을 때 회복할 체력의 양
    bool runes[6];  // 원소별 룬 보유 여부 6개 저장: true는 보유, false는 미보유
    bool combinedRune;  // 합성 룬 보유 여부 저장
    std::vector<int> runeOrder;  // 처음 얻은 룬의 원소 번호를 획득 순서대로 저장
    bool clearedRooms[6] = {};  // 원소별 방 클리어 여부 저장, 처음에는 모두 false

    Player();  // 생성자 선언: Player 객체가 만들어질 때 초기 상태를 설정
    char getSymbol() const;  // 바라보는 방향의 문자를 반환하며, 객체의 상태를 변경하지 않음
    void takeDamage(int damage);  // damage만큼 피해를 받는 함수 선언, 반환값 없음
    void heal(int amount);  // amount만큼 체력을 회복하는 함수 선언, 반환값 없음
    void addRune(int element);  // element 원소 번호에 해당하는 룬을 획득하는 함수 선언
    void applyCard(int card);  // card 번호에 해당하는 카드 효과를 적용하는 함수 선언
};  // Player 클래스 정의 끝, 클래스 정의 뒤에는 세미콜론이 필요

class Monster {  // 몬스터의 정보를 묶는 클래스 정의 시작
public:  // 아래 변수에 클래스 외부에서도 접근할 수 있도록 설정
    int x;  // 몬스터의 가로 위치
    int y;  // 몬스터의 세로 위치
    int hp;  // 몬스터의 현재 체력
    int maxHp;  // 몬스터의 최대 체력
    int attack;  // 몬스터의 공격력
};  // Monster 클래스 정의 끝

class Room {  // 방의 정보와 게임 진행 기능을 묶는 클래스 정의 시작
public:  // 아래 변수와 함수에 클래스 외부에서도 접근할 수 있도록 설정
    static const int WIDTH = 21;  // 모든 Room 객체가 공유하는 가로 크기 상수: 21칸
    static const int HEIGHT = 13;  // 모든 Room 객체가 공유하는 세로 크기 상수: 13칸
    std::vector<std::string> map;  // 맵의 각 행을 문자열로 저장하는 벡터, map[y][x]로 한 칸에 접근
    std::vector<Monster> monsters;  // 이 방에 있는 Monster 객체들을 저장하는 벡터
    int element;  // 현재 방의 원소 번호 저장
    int turn;  // 현재 방에서 진행된 턴 수 저장
    bool cleared;  // 현재 방의 클리어 여부 저장
    bool rewardTaken;  // 현재 방의 보상을 이미 받았는지 저장
    bool pendingAttack;  // 얼음 방에서 다음 턴에 실행할 공격이 있는지
    bool bossWarning = false;     // 보스 공격을 예고하고 있는지
    bool bossHorizontal = true;   // true: 가로 공격, false: 세로 공격

    Room(int type);  // 생성자 선언: type으로 받은 원소 번호를 사용해 방을 생성
    bool isWall(int x, int y) const;  // 해당 좌표가 벽이거나 맵 밖이면 true 반환, 방 상태는 변경하지 않음
    int monsterAt(int x, int y) const;  // 해당 좌표의 살아 있는 몬스터 인덱스 반환, 없으면 -1
    int livingCount() const;  // 현재 살아 있는 몬스터 수 반환, 방 상태는 변경하지 않음
    void movePlayer(Player& player, int dx, int dy, int steps = 1);  // 실제 플레이어를 지정 방향으로 이동, steps 생략 시 1칸
    void moveForKey(Player& player, int key, bool shift);  // 입력 키와 Shift 여부를 바탕으로 이동 방향과 칸 수 결정
    bool inAttackRange(const Player& player, int x, int y) const;  // 해당 좌표가 공격 범위인지 반환, 플레이어와 방 상태는 변경하지 않음
    void playerAttack(Player& player, std::string& message);  // 플레이어 공격 처리, 실제 플레이어와 전달받은 메시지를 변경할 수 있음
    void monsterTurn(Player& player);  // 몬스터들의 이동·공격 처리, 공격 시 실제 플레이어의 체력을 변경할 수 있음
    void playTurn(Player& player, int key, std::string& message, bool shift = false);  // 입력에 따라 한 턴 진행, shift 생략 시 false
    bool inBossAttackRange(int x, int y) const;  // 보스의 직선 공격 범위인지 확인
};  // Room 클래스 정의 끝

std::string elementName(int element);  // 원소 번호를 받아 원소 이름 문자열을 반환하는 일반 함수 선언