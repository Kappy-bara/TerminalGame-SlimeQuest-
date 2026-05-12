#ifndef RPG_H
#define RPG_H

#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <queue>
#include <utility>
#include <vector>
using namespace std;

//      UTILITY FUNCTIONS
void clearScreen();
void waitForEnter();
void resetCursor();

//      ANSI COLOR CODES
const string RESET   = "\033[0m";
const string RED     = "\033[31m";
const string GREEN   = "\033[32m";
const string YELLOW  = "\033[33m";
const string BLUE    = "\033[34m";
const string MAGENTA = "\033[35m";
const string CYAN    = "\033[36m";
const string BOLD    = "\033[1m";

class Player; 

class Item {
protected:
    string name;
public:
    Item(string n) : name(n) {}
    virtual ~Item() = default;
    
    string getName() const { return name; }

    virtual bool use(Player* player) = 0; 
    virtual bool isConsumable() const = 0; 

    virtual int getParam() const = 0;
};

class Consumable : public Item {
private:
    int healAmount;
public:
    Consumable(string n, int heal) : Item(n), healAmount(heal) {}
    bool isConsumable() const override { return true; }
    bool use(Player* player) override; 
    int getParam() const override { return healAmount; }
};

class Material : public Item {
public:
    Material(string n) : Item(n) {}
    bool isConsumable() const override { return false; }
    
    bool use(Player* player) override {
        cout << RED << "You cannot use raw materials directly!\n" << RESET;
        return false;
    }
    int getParam() const override { return 0; }
};

class Weapon {
public:
    string name;
    int damageBonus;
    int levelReq;
    int upgradeLevel;
    
    string upgradeMaterial;
    int upgradeMatCost;
    int upgradeGoldCost;

    Weapon(string n, int dmg, int req, string mat, int matCost, int goldCost)
        : name(n), damageBonus(dmg), levelReq(req), upgradeLevel(0), 
          upgradeMaterial(mat), upgradeMatCost(matCost), upgradeGoldCost(goldCost) {}
};

//============================== Inventory System ======================//

struct InventorySlot {
    Item* item;
    int quantity;
};

class Inventory {
public:

    Inventory(const Inventory&) = delete;
    Inventory& operator=(const Inventory&) = delete;

    vector<InventorySlot> slots;
    vector<Weapon> weapons;
    
    int equippedWeaponIndex;
    int equippedConsumableIndex; 

    Inventory() : equippedWeaponIndex(-1), equippedConsumableIndex(-1) {}

    ~Inventory() {
        clear();
    }
    void clear() {
        for (auto& slot : slots) { delete slot.item; }
        slots.clear();
        weapons.clear();
        equippedWeaponIndex = -1;
        equippedConsumableIndex = -1;
    }
    
    void addWeapon(Weapon w) { weapons.push_back(w); }
    bool hasWeapon(string wName) const {
        for (const auto& w : weapons) {
            if (w.name == wName) return true;
        }
        return false;
    }
    void addItem(Item* newItem, int amount) {
        for (auto& slot : slots) {
            if (slot.item->getName() == newItem->getName()) {
                slot.quantity += amount;
                delete newItem; 
                return;
            }
        }
        slots.push_back({newItem, amount});
    }

    bool hasMaterial(string name, int amount) {
        for (auto& slot : slots) {
            if (slot.item->getName() == name && slot.quantity >= amount) return true;
        }
        return false;
    }

    void consumeMaterial(string name, int amount) {
        for (auto& slot : slots) {
            if (slot.item->getName() == name) {
                slot.quantity -= amount;
                return;
            }
        }
    }
};

//============================== ENTITIES ======================//

class Entity {
protected:
    std::string name;
    int hp;
    int maxHp;
    int damage;
    int critChance;
    int dodgeChance;

public:
    Entity(string n, int health, int dmg)
        : name(n), hp(health), maxHp(health), damage(dmg), critChance(10), dodgeChance(10) {}
    virtual ~Entity() {}

    string getName() const { return name; }
    int getHp() const { return hp; }
    int getMaxHp() const { return maxHp; }
    bool isAlive() const { return hp > 0; }
    
    void takeDamage(int dmg) { 
        hp -= dmg; 
        if (hp < 0) hp = 0; 
        if (hp > maxHp) hp = maxHp; // Prevents overhealing from potions!
    }

    virtual int getDamage() const { return damage; }
    int getCritChance() const { return critChance; }
    int getDodgeChance() const { return dodgeChance; }
};

class Player : public Entity {
private:
    int level;
    int xp;
    int gold;
    int highestDungeon;
    void levelUp();

public:
    Inventory inv;

    Player() : Entity("Hero", 50, 5) {
        level = 1; xp = 0; gold = 0; highestDungeon = 1;
        inv.addItem(new Consumable("Potion", 30), 3);
        inv.equippedConsumableIndex = 0; 
    }

    void setName(string newName) { name = newName; }
    int getLevel() const { return level; }
    int getXp() const { return xp; }
    int getGold() const { return gold; }
    void spendGold(int amount) { gold -= amount; }
    void addGold(int amount) { gold += amount; }
    int getHighestDungeon() const { return highestDungeon; }
    void unlockDungeon(int tier) { if (highestDungeon == tier && highestDungeon < 3) highestDungeon++; }

    int getBaseDamage() const { return damage; }
    int getDamage() const override {
        int totalDamage = damage;
        if (inv.equippedWeaponIndex != -1) totalDamage += inv.weapons[inv.equippedWeaponIndex].damageBonus;
        return totalDamage;
    }

    void restoreState(string n, int h, int mHp, int dmg, int lvl, int x, int g, int hDung) {
        name = n; hp = h; maxHp = mHp; damage = dmg; 
        level = lvl; xp = x; gold = g; highestDungeon = hDung;
    }

    void gainLoot(int xpGained, int goldGained, string materialDrop, float dropChance, int tier);
    void heal(bool full = false);
    void useEquippedConsumable();
    void openInventoryMenu();
    void showStats() const;

    void reset() {
        name = "Hero"; hp = 50; maxHp = 50; damage = 5; 
        level = 1; xp = 0; gold = 0; 
        highestDungeon = 1;

        inv.clear(); 
        
        inv.addItem(new Consumable("Potion", 30), 3);
        inv.equippedConsumableIndex = 0;
    }
};

//============================== Save Manager ======================//
class SaveManager {
    static string encryptDecrypt(string data) {
        string key = "SLIME_ENGINE_KEY";
        string output = data;
        for (int i = 0; i < data.size(); i++) {
            output[i] = data[i] ^ key[i % key.length()];
        }
        return output;
    }

    static string encodeSpace(string str) {
        for (char& c : str) if (c == ' ') c = '_';
        return str;
    }

    static string decodeSpace(string str) {
        for (char& c : str) if (c == '_') c = ' ';
        return str;
    }
public:
    static bool saveGame(const Player& player, int slot);
    static bool loadGame(Player& player, int slot);
    static string previewSaveSlot(int slot);
};

//============================== Enemies ======================//

class Enemy : public Entity {
protected:
    int xpReward;
    int goldReward;
public:
    string materialDrop;
    float dropChance;

    Enemy(string n, int h, int d, int xp, int g, string mat, float drop) 
        : Entity(n, h, d), xpReward(xp), goldReward(g), materialDrop(mat), dropChance(drop) {}
    
    int getXpReward() const { return xpReward; }
    int getGoldReward() const { return goldReward; }
    virtual string getSprite() const { return ""; }
};

// --- TIER 1 ---
class GreenSlime : public Enemy {
public:
    GreenSlime() : Enemy("Green Slime", 20, 5, 12, 8, "Slime Extract", 0.4f) { critChance = 5; dodgeChance = 5; }
    string getSprite() const override { return GREEN + R"(
       ____
      /o  o\
     |  __  |
      \____/
        )" + RESET; }
};
class RedSlime : public Enemy {
public:
    RedSlime() : Enemy("Red Slime", 35, 8, 20, 15, "Slime Extract", 0.6f) { critChance = 10; dodgeChance = 10; }
    string getSprite() const override { return RED + R"(
       ____
      />  <\
     |  --  |
      \____/
        )" + RESET; }
};
class KingSlime : public Enemy {
public:
    KingSlime() : Enemy("King Slime", 150, 12, 75, 50, "Crown Fragment", 1.0f) { critChance = 20; dodgeChance = 20; }
    string getSprite() const override { return YELLOW + "      👑👑👑\n" + CYAN + R"(
       ____
      /-  -\
     |  __  |
      \____/
        )" + RESET; }
};

// --- TIER 2 ---
class SkeletonWarrior : public Enemy {
public:
    SkeletonWarrior() : Enemy("Skeleton Warrior", 60, 15, 30, 20, "Bones", 0.5f) { critChance = 15; dodgeChance = 10; }
    string getSprite() const override { return YELLOW + R"(
        💀
       /||\_🗡️
        ||
       /  \
        )" + RESET; }
};
class Necromancer : public Enemy {
public:
    Necromancer() : Enemy("Necromancer", 90, 20, 50, 35, "Bones", 0.7f) { critChance = 10; dodgeChance = 25; }
    string getSprite() const override { return MAGENTA + R"(
        🧟
     🪄/||\
        ||
       /  \
        )" + RESET; }
};
class GrimReaper : public Enemy {
public:
    GrimReaper() : Enemy("Grim Reaper", 350, 30, 200, 100, "Scyth Fragment", 1.0f) { critChance = 25; dodgeChance = 20; }
    string getSprite() const override { return RED + R"(
         💀
      ⛏️/||\
          ||
      ☁️☁️☁️☁️
        )" + RESET; }
};

// --- TIER 3 ---
class AbyssalKnight : public Enemy {
public:
    AbyssalKnight() : Enemy("Abyssal Knight", 120, 25, 65, 50, "Dark Fragment", 0.3f) { critChance = 15; dodgeChance = 5; }
    string getSprite() const override { return BLUE + BOLD + R"(
        🦇
     🛡️/||\_⚔️
        ||
       /  \
        )" + RESET; }
};
class FallenPaladin : public Enemy {
public:
    FallenPaladin() : Enemy("Fallen Paladin", 180, 35, 100, 75, "Dark Fragment", 0.7f) { critChance = 20; dodgeChance = 10; }
    string getSprite() const override { return YELLOW + BOLD + R"(
        👼
     🩸/||\_🗡️
        ||
       /  \
        )" + RESET; }
};
class VoidCommander : public Enemy {
public:
    VoidCommander() : Enemy("Void Commander", 1000, 65, 500, 350, "Broken Staff", 1.0f) { critChance = 50; dodgeChance = 25; }
    string getSprite() const override { return MAGENTA + BOLD + R"(
        👁️‍🗨️👁️‍🗨️
      🌑/||\🌑
       / || \
    ☁️ ☁️ ☁️ ☁️ ☁️
        )" + RESET; }
};

//========================== GAME CONTROLLER & MAP =====================//
class Game {
private:
    Player player;
    bool isRunning;

    void visitBase();
    void runMerchant();     
    void runBlacksmith();
    void dungeonMenu();
    void combatLoop(Enemy* enemy, bool isBoss, int tier);
    void exploreGridDungeon(int tier);

    void mainMenu();
    void gameLoop();
    void saveMenu();
    bool loadMenu();

public:
    Game();
    void run();
};

class DungeonMap {
public:
    int sizeX;
    int sizeY;
    char grid[20][40];

   DungeonMap(int tier) {
        if (tier == 1) { sizeY = 8; sizeX = 16; }
        else if (tier == 2) { sizeY = 12; sizeX = 25; }
        else if (tier == 3) { sizeY = 16; sizeX = 32; }

        bool isSolvable = false;
        do {
            for (int y = 0; y < sizeY; y++) {
                for (int x = 0; x < sizeX; x++) {
                    int roll = rand() % 100;
                    if (roll < 35) grid[y][x] = '#';
                    else if (roll < 45) grid[y][x] = 'E';
                    else if (roll < 55) grid[y][x] = 'T';
                    else grid[y][x] = '.';
                }
            }
            grid[0][0] = '.'; grid[0][1] = '.'; grid[1][0] = '.';
            grid[sizeY-1][sizeX-1] = 'X';
            isSolvable = checkPath();
        } while (!isSolvable);
    }
private:
    bool checkPath() {
        bool visited[20][40] = {false};
        std::queue<std::pair<int, int>> q;
        q.push({0, 0}); visited[0][0] = true;
        int dx[] = {0, 0, -1, 1}; int dy[] = {-1, 1, 0, 0};

        while (!q.empty()) {
            int cx = q.front().first; int cy = q.front().second;
            q.pop();
            if (cx == sizeX - 1 && cy == sizeY - 1) return true;

            for (int i = 0; i < 4; i++) {
                int nx = cx + dx[i]; int ny = cy + dy[i];
                if (nx >= 0 && nx < sizeX && ny >= 0 && ny < sizeY) {
                    if (!visited[ny][nx] && grid[ny][nx] != '#') {
                        visited[ny][nx] = true; q.push({nx, ny});
                    }
                }
            }
        }
        return false;
    }
};
#endif