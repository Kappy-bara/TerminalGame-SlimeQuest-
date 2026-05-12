#include "rpg.h"
#include <cstdlib>
#include <ctime>
#include <conio.h>

// --- UTILITY FUNCTIONS ---
void clearScreen() { system("cls"); }
void resetCursor() { cout << "\033[H"; }
void waitForEnter() {
    cout << "\n" << BOLD << "Press any key to continue..." << RESET;
    while (_kbhit()) { _getch(); }
    _getch(); 
}
bool Consumable::use(Player* player) {
    if (player->getHp() >= player->getMaxHp()) {
        cout << RED << "You are already at max health!\n" << RESET;
        return false; 
    }
    player->takeDamage(-healAmount); 
    cout << GREEN << "You drank the " << name << " and recovered " << healAmount << " HP!\n" << RESET;
    return true; 
}

//==========================Player Implementations============================//
void Player::levelUp() {
    level++;
    maxHp += (10 + (level * 2)); 
    hp = maxHp; 
    damage += 2;
    cout << "\n" << YELLOW << BOLD << "✨ *** LEVEL UP! You are now level " << level << " *** ✨" << RESET << "\n";
}

void Player::gainLoot(int xpGained, int goldGained, string materialDrop, float dropChance, int tier) {
    xp += xpGained;
    gold += goldGained;
    cout << GREEN << "You gained " << CYAN << xpGained << " XP" << GREEN << " and " << YELLOW << goldGained << " Gold!" << RESET << "\n";
    
    if (materialDrop != "" && (rand() % 100) < (dropChance * 100)) {
        inv.addItem(new Material(materialDrop), 1);
        cout << MAGENTA << "Looted: 1x " << materialDrop << "!" << RESET << "\n";
    }

    if ((rand() % 100) < 30) { 
        if (tier == 1) { inv.addItem(new Consumable("Potion", 30), 1); cout << GREEN << "Found a Potion!" << RESET << "\n"; }
        else if (tier == 2) { inv.addItem(new Consumable("Large Potion", 70), 1); cout << GREEN << "Found a Large Potion!" << RESET << "\n"; }
        else if (tier == 3) { inv.addItem(new Consumable("Super Potion", 150), 1); cout << GREEN << "Found a Super Potion!" << RESET << "\n"; }
    }
    
    int xpNeeded = level * 100;
    if (xp >= xpNeeded) { xp -= xpNeeded; levelUp(); }
}

void Player::heal(bool full) {
    if(full) {
        cout << GREEN << "Healed for " << maxHp - hp << " HP. You are fully rested!" << RESET << "\n";
        hp = maxHp;
    }
}

void Player::useEquippedConsumable() {
    if (inv.equippedConsumableIndex < 0 || inv.equippedConsumableIndex >= inv.slots.size()) {
        cout << RED << "No consumable equipped!" << RESET << "\n";
        return;
    }
    
    InventorySlot& slot = inv.slots[inv.equippedConsumableIndex];
    
    if (slot.quantity > 0) {
        bool success = slot.item->use(this); 
        if (success) slot.quantity--;
    } else {
        cout << RED << "You are out of " << slot.item->getName() << "s!" << RESET << "\n";
    }
}

void Player::openInventoryMenu() {
    bool inInv = true;
    while(inInv) {
        clearScreen();
        cout << CYAN << BOLD << "\n=== 🎒 INVENTORY 🎒 ===\n\n" << RESET;
        
        cout << YELLOW << "Equipped Weapon: " << RESET;
        if (inv.equippedWeaponIndex >= 0 && inv.equippedWeaponIndex < inv.weapons.size()) 
            cout << inv.weapons[inv.equippedWeaponIndex].name << " (+" << inv.weapons[inv.equippedWeaponIndex].damageBonus << " DMG)\n";
        else cout << "None\n";

        cout << MAGENTA << "Equipped Consumable: " << RESET;
        if (inv.equippedConsumableIndex >= 0 && inv.equippedConsumableIndex < inv.slots.size()) 
            cout << inv.slots[inv.equippedConsumableIndex].item->getName() << " (" << inv.slots[inv.equippedConsumableIndex].quantity << " left)\n";
        else cout << "None\n";

        cout << "\n--- Consumables ---\n";
        for (const auto& slot : inv.slots) { 
            if (slot.item->isConsumable() && slot.quantity > 0) cout << "- " << slot.item->getName() << ": " << slot.quantity << "\n"; 
        }

        cout << "\n--- Materials ---\n";
        for (const auto& slot : inv.slots) { 
            if (!slot.item->isConsumable() && slot.quantity > 0) cout << "- " << slot.item->getName() << ": " << slot.quantity << "\n"; 
        }

        cout << "\n--- Weapons ---\n";
        for (size_t i = 0; i < inv.weapons.size(); i++) {
            cout << i+1 << ". " << inv.weapons[i].name << " (Lvl " << inv.weapons[i].levelReq << " | +" << inv.weapons[i].damageBonus << " DMG) [Upg: " << inv.weapons[i].upgradeLevel << "]\n";
        }

        cout << "\nOptions:\n1. Equip Weapon\n2. Equip Consumable\n3. Use Consumable Now\n4. Close Inventory\n> ";
        int choice; cin >> choice; cin.clear(); cin.ignore(10000, '\n');

        if (choice == 1) {
            if (inv.weapons.empty()) { cout << RED << "You have no weapons!\n" << RESET; waitForEnter(); continue; }
            cout << "Enter weapon number to equip (0 to unequip): ";
            int wChoice; cin >> wChoice; cin.clear(); cin.ignore(10000, '\n');
            
            if (wChoice == 0) {
                inv.equippedWeaponIndex = -1;
                cout << GREEN << "Weapon unequipped!\n" << RESET;
            }
            else if (wChoice > 0 && wChoice <= inv.weapons.size()) {
                if (level >= inv.weapons[wChoice-1].levelReq) {
                    inv.equippedWeaponIndex = wChoice - 1;
                    cout << GREEN << "Equipped " << inv.weapons[inv.equippedWeaponIndex].name << "!" << RESET << "\n";
                } else cout << RED << "Level too low! Requires Level " << inv.weapons[wChoice-1].levelReq << RESET << "\n";
            }
            waitForEnter();
        }
        else if (choice == 2) {
            cout << "Enter exact consumable name (or type 'None' to unequip): ";
            string cName; getline(cin, cName);
            
            if (cName == "None" || cName == "none") {
                inv.equippedConsumableIndex = -1;
                cout << GREEN << "Consumable unequipped!\n" << RESET;
            } else {
                bool found = false;
                for (size_t i = 0; i < inv.slots.size(); i++) {
                    if (inv.slots[i].item->getName() == cName && inv.slots[i].item->isConsumable() && inv.slots[i].quantity > 0) {
                        inv.equippedConsumableIndex = i;
                        cout << GREEN << "Equipped " << cName << "!" << RESET << "\n";
                        found = true;
                        break;
                    }
                }
                if (!found) cout << RED << "You don't have that consumable!" << RESET << "\n";
            }
            waitForEnter();
        }
        else if (choice == 3) { useEquippedConsumable(); waitForEnter(); }
        else if (choice == 4) { inInv = false; }
    }
}

void Player::showStats() const {
    cout << BLUE << "===========================================\n" << RESET;
    cout << BOLD << " 👤 " << name << "\033[25G" << CYAN << "🌟 Level: " << level << RESET << "\n";
    cout << BLUE << "-------------------------------------------\n" << RESET;
    
    string cur = GREEN;
    if(float(hp)/maxHp < 0.66) cur = YELLOW;
    if(float(hp)/maxHp < 0.33) cur = RED;

    cout << cur << "  ♥ HP: " << hp << "/" << maxHp << RESET << RED
         << "\033[25G" << BOLD << "⚔️  DMG: " << getDamage();
         // SAFETY NET
         if (inv.equippedWeaponIndex >= 0 && inv.equippedWeaponIndex < inv.weapons.size()) 
             cout << YELLOW << " (" << inv.weapons[inv.equippedWeaponIndex].name << ")" << RESET;
         cout << "\n" << RESET;
         
    cout << YELLOW << " 💰 Gold: " << gold 
         << "\033[25G" << MAGENTA << "🧪 Item: ";
         // SAFETY NET
         if (inv.equippedConsumableIndex >= 0 && inv.equippedConsumableIndex < inv.slots.size()) 
             cout << inv.slots[inv.equippedConsumableIndex].item->getName() << " (" << inv.slots[inv.equippedConsumableIndex].quantity << ")\n";
         else cout << "None\n";
         cout << RESET;
    
    int xpNeeded = level * 100;
    int barWidth = 25;
    float progress = (float)xp / xpNeeded;
    int filledCount = progress * barWidth;

    cout << CYAN << "\n ⭐ XP: ";
    for (int i = 0; i < barWidth; ++i) {
        if (i < filledCount) cout << "█"; 
        else cout << "|";
    }
    cout << " (" << xp << "/" << xpNeeded << ")" << RESET << "\n";
    cout << BLUE << "===========================================\n" << RESET;
}


//==========================Save System============================//

bool SaveManager::saveGame(const Player& player, int slot) {
    string filename = "save" + to_string(slot) + ".txt";
    ofstream outFile(filename, ios::binary); 
    
    if (outFile.is_open()) {
        ostringstream ss;
        
        ss << player.getName() << " " << player.getHp() << " " << player.getMaxHp() << " " 
           << player.getBaseDamage() << " " << player.getLevel() << " " << player.getXp() << " " 
           << player.getGold() << " " << player.getHighestDungeon() << " ";
           
        ss << player.inv.equippedWeaponIndex << " " << player.inv.equippedConsumableIndex << " ";
        
        ss << "INV_SLOTS " << player.inv.slots.size() << " ";
        for (const auto& slot : player.inv.slots) {
            ss << encodeSpace(slot.item->getName()) << " " 
               << slot.item->isConsumable() << " "
               << slot.item->getParam() << " " 
               << slot.quantity << " ";
        }
        
        ss << "INV_WEAPS " << player.inv.weapons.size() << " ";
        for (const auto& w : player.inv.weapons) {
            ss << encodeSpace(w.name) << " " 
               << w.damageBonus << " " 
               << w.levelReq << " " 
               << w.upgradeLevel << " " 
               << encodeSpace(w.upgradeMaterial) << " " 
               << w.upgradeMatCost << " " 
               << w.upgradeGoldCost << " ";
        }
        
        string encryptedData = encryptDecrypt(ss.str());
        outFile.write(encryptedData.c_str(), encryptedData.size());
        outFile.close(); 
        return true;     
    }
    return false; 
}

bool SaveManager::loadGame(Player& player, int slot) {
    string filename = "save" + to_string(slot) + ".txt";
    ifstream inFile(filename, ios::binary);
    
    if (inFile.is_open()) {
        ostringstream ss;
        ss << inFile.rdbuf(); 
        string decryptedData = encryptDecrypt(ss.str());
        stringstream parsedData(decryptedData);
        
        string n; int h, mHp, dmg, lvl, x, g, hDung;
        
        if (parsedData >> n >> h >> mHp >> dmg >> lvl >> x >> g >> hDung) {
            player.restoreState(n, h, mHp, dmg, lvl, x, g, hDung);
            
            player.inv.clear();
            
            int eqWep, eqCons;
            parsedData >> eqWep >> eqCons;
            player.inv.equippedWeaponIndex = eqWep;
            player.inv.equippedConsumableIndex = eqCons;
            
            string marker; 
            int count;
            
            if (parsedData >> marker >> count && marker == "INV_SLOTS") {
                for (int i = 0; i < count; i++) {
                    string encName; bool isCons; int param, qty;
                    parsedData >> encName >> isCons >> param >> qty;
                    
                    string decName = decodeSpace(encName);
                    
                    if (isCons) player.inv.addItem(new Consumable(decName, param), qty);
                    else player.inv.addItem(new Material(decName), qty);
                }
            }
            
            if (parsedData >> marker >> count && marker == "INV_WEAPS") {
                for (int i = 0; i < count; i++) {
                    string wName, wMat;
                    int wDmg, wLvl, wUpgLvl, wMatCost, wGoldCost;
                    
                    parsedData >> wName >> wDmg >> wLvl >> wUpgLvl >> wMat >> wMatCost >> wGoldCost;
                    
                    Weapon w(decodeSpace(wName), wDmg, wLvl, decodeSpace(wMat), wMatCost, wGoldCost);
                    w.upgradeLevel = wUpgLvl;
                    player.inv.addWeapon(w);
                }
            }
            
            inFile.close();
            return true;
        }
        inFile.close();
    }
    return false; 
}

string SaveManager::previewSaveSlot(int slot) {
    string filename = "save" + to_string(slot) + ".txt";
    ifstream inFile(filename, ios::binary);
    
    if (inFile.is_open()) {
        ostringstream ss;
        ss << inFile.rdbuf();
        string encryptedData = ss.str();
        
        string decryptedData = encryptDecrypt(encryptedData);
        stringstream parsedData(decryptedData);
        
        string savedName; int savedHp, savedMaxHp, savedDmg, savedLevel;
        if (parsedData >> savedName >> savedHp >> savedMaxHp >> savedDmg >> savedLevel) {
            inFile.close();
            return savedName + " (Level " + to_string(savedLevel) + ")";
        }
        inFile.close();
        return " [ Corrupted Slot ] "; 
    }
    return " [ Empty Slot ] ";
}

//========================== Game Controller ============================//

Game::Game() : isRunning(true) { srand(time(0)); }

void Game::visitBase() {
    bool inBase = true;
    while (inBase) {
        clearScreen();
        player.showStats();
        cout << YELLOW << BOLD << "\n--- ⛺ BASE CAMP ---\n" << RESET;
        cout << "1. Rest (Full Heal - Free)\n";
        cout << "2. Merchant " << GREEN << "(Buy Consumables)\n" << RESET;
        cout << "3. Blacksmith " << CYAN << "(Craft & Upgrade Weapons)\n" << RESET;
        cout << "4. Open Inventory " << MAGENTA << "(Equip Items)\n" << RESET;
        cout << "\n5. Leave Base\n";
        cout << BOLD << "Choice: " << RESET;
        
        int choice; cin >> choice; cin.clear(); cin.ignore(10000, '\n');
        
        if (choice == 1) { cout << "\nYou rest at the base...\n"; player.heal(true); waitForEnter(); } 
        else if (choice == 2) { runMerchant(); } 
        else if (choice == 3) { runBlacksmith(); }  
        else if (choice == 4) { player.openInventoryMenu(); } 
        else if (choice == 5) { inBase = false; }
    }
}

//============================== Merchant Statemachine======================//

void Game::runMerchant() {
    bool inStore = true;
    while(inStore) {
        clearScreen();
        cout << GREEN << BOLD << "\n=== 💰 MERCHANT 💰 ===\n" << RESET;
        cout << "Gold: " << YELLOW << player.getGold() << RESET << "\n\n";
        cout << "1. Potion (Heals 30 HP) - 20g\n";
        
        if (player.getHighestDungeon() >= 2) cout << "2. Large Potion (Heals 70 HP) - 50g\n";
        else cout << "2. " << RED << "[Locked] Reach Tier 2 to unlock\n" << RESET;
        
        if (player.getHighestDungeon() >= 3) cout << "3. Super Potion (Heals 150 HP) - 100g\n";
        else cout << "3. " << RED << "[Locked] Reach Tier 3 to unlock\n" << RESET;
        
        cout << "\n4. Leave Store\n> ";
        int sChoice; cin >> sChoice; cin.clear(); cin.ignore(10000, '\n');
        
        if (sChoice == 1 && player.getGold() >= 20) { player.spendGold(20); player.inv.addItem(new Consumable("Potion", 30), 1); cout << GREEN << "Bought Potion!\n" << RESET; }
        else if (sChoice == 2 && player.getHighestDungeon() >= 2 && player.getGold() >= 50) { player.spendGold(50); player.inv.addItem(new Consumable("Large Potion", 70), 1); cout << GREEN << "Bought Large Potion!\n" << RESET; }
        else if (sChoice == 3 && player.getHighestDungeon() >= 3 && player.getGold() >= 100) { player.spendGold(100); player.inv.addItem(new Consumable("Super Potion", 150), 1); cout << GREEN << "Bought Super Potion!\n" << RESET; }
        else if (sChoice == 4) { inStore = false; }
        else { cout << RED << "Cannot buy this!\n" << RESET; }
        
        if(sChoice != 4) waitForEnter();
    }
}

//============================== BlackSmith Statemachine======================//

void Game::runBlacksmith() {
    bool inBlacksmith = true;
    while (inBlacksmith) {
        clearScreen();
        cout << CYAN << BOLD << "\n=== ⚒️ THE BLACKSMITH ⚒️ ===\n\n" << RESET;
        
        if (player.inv.hasWeapon("Slime Sword")) cout << "1. Craft: Slime Sword " << RED << "[Already Crafted]\n" << RESET;
        else cout << "1. Craft: Slime Sword " << GREEN << "(Req: Lvl 1 | +15 DMG | Cost: 50g, 3x Slime Extract, 1x Crown Fragment)\n" << RESET;
        
        if (player.inv.hasWeapon("Bone Crusher")) cout << "2. Craft: Bone Crusher " << RED << "[Already Crafted]\n" << RESET;
        else cout << "2. Craft: Bone Crusher " << YELLOW << "(Req: Lvl 5 | +30 DMG | Cost: 150g, 5x Bones, 1x Scyth Fragment)\n" << RESET;
        
        if (player.inv.hasWeapon("Void Blade")) cout << "3. Craft: Void Blade " << RED << "[Already Crafted]\n" << RESET;
        else cout << "3. Craft: Void Blade " << MAGENTA << "(Req: Lvl 10 | +60 DMG | Cost: 300g, 5x Dark Fragment, 1x Broken Staff)\n" << RESET;

        cout << "\n4. Upgrade Equipped Weapon ";
        if (player.inv.equippedWeaponIndex >= 0 && player.inv.equippedWeaponIndex < player.inv.weapons.size()) {
            Weapon& eq = player.inv.weapons[player.inv.equippedWeaponIndex];
            cout << BLUE << "(Cost: " << eq.upgradeGoldCost << "g, " << eq.upgradeMatCost << "x " << eq.upgradeMaterial << ")\n" << RESET;
        } else {
            cout << RED << "[None Equipped]\n" << RESET;
        }
        
        cout << "5. Open Inventory " << BLUE << "(Check Materials)\n" << RESET;
        cout << "\n6. Leave\n> ";
        
        int bChoice; cin >> bChoice; cin.clear(); cin.ignore(10000, '\n');
        
        if (bChoice == 1) {
            if (player.inv.hasWeapon("Slime Sword")) {
                cout << RED << "You have already crafted this weapon!\n" << RESET;
            } else if (player.getGold() >= 50 && player.inv.hasMaterial("Slime Extract", 3) && player.inv.hasMaterial("Crown Fragment", 1)) {
                player.spendGold(50); player.inv.consumeMaterial("Slime Extract", 3); player.inv.consumeMaterial("Crown Fragment", 1);
                player.inv.addWeapon(Weapon("Slime Sword", 15, 1, "Slime Extract", 2, 25));
                cout << GREEN << "Crafted the Slime Sword!\n" << RESET;
            } else cout << RED << "Not enough gold or materials!\n" << RESET;
            waitForEnter();
        }
        else if (bChoice == 2) {
            if (player.inv.hasWeapon("Bone Crusher")) {
                cout << RED << "You have already crafted this weapon!\n" << RESET;
            } else if (player.getGold() >= 150 && player.inv.hasMaterial("Bones", 5) && player.inv.hasMaterial("Scyth Fragment", 1)) {
                player.spendGold(150); player.inv.consumeMaterial("Bones", 5); player.inv.consumeMaterial("Scyth Fragment", 1);
                player.inv.addWeapon(Weapon("Bone Crusher", 30, 5, "Bones", 3, 50));
                cout << GREEN << "Crafted the Bone Crusher!\n" << RESET;
            } else cout << RED << "Not enough gold or materials!\n" << RESET;
            waitForEnter();
        }
        else if (bChoice == 3) {
            if (player.inv.hasWeapon("Void Blade")) {
                cout << RED << "You have already crafted this weapon!\n" << RESET;
            } else if (player.getGold() >= 300 && player.inv.hasMaterial("Dark Fragment", 5) && player.inv.hasMaterial("Broken Staff", 1)) {
                player.spendGold(300); player.inv.consumeMaterial("Dark Fragment", 5); player.inv.consumeMaterial("Broken Staff", 1);
                player.inv.addWeapon(Weapon("Void Blade", 60, 10, "Dark Fragment", 3, 100));
                cout << GREEN << "Crafted the Void Blade!\n" << RESET;
            } else cout << RED << "Not enough gold or materials!\n" << RESET;
            waitForEnter();
        }

        else if (bChoice == 4) {
            if (player.inv.equippedWeaponIndex >= 0 && player.inv.equippedWeaponIndex < player.inv.weapons.size()) {
                Weapon& eq = player.inv.weapons[player.inv.equippedWeaponIndex];
                
                if (player.getGold() >= eq.upgradeGoldCost && player.inv.hasMaterial(eq.upgradeMaterial, eq.upgradeMatCost)) {
                    player.spendGold(eq.upgradeGoldCost);
                    player.inv.consumeMaterial(eq.upgradeMaterial, eq.upgradeMatCost);
                    
                    eq.damageBonus += 5;
                    eq.upgradeLevel++;
                    
                    eq.upgradeGoldCost += 20; 
                    eq.upgradeMatCost += 1; 
                    
                    cout << GREEN << "Weapon Upgraded! Damage is now +" << eq.damageBonus << "!\n" << RESET;
                } else cout << RED << "Not enough gold or materials to upgrade!\n" << RESET;
            } else cout << RED << "Equip a weapon first!\n" << RESET;
            waitForEnter();
        }
        else if (bChoice == 5) {
            player.openInventoryMenu();
        }
        else if (bChoice == 6) {
            inBlacksmith = false;
        }
    }
}

//============================== Dungeon Menu Statemachine ======================//

void Game::dungeonMenu() {
    bool inMenu = true;
    while (inMenu) {
        clearScreen();
        cout << MAGENTA << BOLD << "\n=== 🗺️ DUNGEON SELECTOR 🗺️ ===\n\n" << RESET;
        cout << "1. The Slime Forest " << GREEN << "[8x16] " << RESET << "(Tier 1)\n";
        
        if (player.getHighestDungeon() >= 2) cout << "2. The Graveyard    " << YELLOW << "[12x25] " << RESET << "(Tier 2)\n";
        else cout << "2. " << RED << "??? [LOCKED]\n" << RESET;
        
        if (player.getHighestDungeon() >= 3) cout << "3. The OtherSide    " << RED << "[16x32] " << RESET << "(Tier 3)\n";
        else cout << "3. " << RED << "??? [LOCKED]\n" << RESET;
        
        cout << "\n4. Return to Base\nChoice: " << BOLD;
        int choice; cin >> choice; cin.clear(); cin.ignore(10000, '\n'); cout << RESET;
        
        if (choice == 1) { exploreGridDungeon(1); inMenu = false; }
        else if (choice == 2 && player.getHighestDungeon() >= 2) { exploreGridDungeon(2); inMenu = false; }
        else if (choice == 3 && player.getHighestDungeon() >= 3) { exploreGridDungeon(3); inMenu = false; }
        else if (choice == 4) inMenu = false;
    }
}

//============================== Dungeon Logic ======================//

void Game::exploreGridDungeon(int tier) {
    DungeonMap map(tier); int px = 0, py = 0; bool inDungeon = true;
    string dTitle, wallColor, floorIcon = " .  ", wallIcon, bossIcon;
    
    if (tier == 1) { dTitle = "🌳 THE SLIME FOREST 🌳"; wallColor = GREEN; wallIcon = " 🌳 "; bossIcon = " 👑 "; } 
    else if (tier == 2) { dTitle = "🪦 THE GRAVEYARD 🪦"; wallColor = YELLOW; wallIcon = " 🪦 "; bossIcon = " ⚰️  "; } 
    else if (tier == 3) { dTitle = "🔮 THE OTHERSIDE 🔮"; wallColor = MAGENTA; wallIcon = " ⬛ ";bossIcon = " 👁️  "; }
    
    clearScreen();
    while (inDungeon && player.isAlive()) {
        resetCursor();
        cout << wallColor << BOLD << "\n       --- " << dTitle << " ---\n\n" << RESET;

        for (int y = 0; y < map.sizeY; y++) {
            cout << "\t"; 
            for (int x = 0; x < map.sizeX; x++) {
                if (x == px && y == py) cout << CYAN << BOLD << " 👤 " << RESET;
                else if (map.grid[y][x] == '#') cout << wallColor << wallIcon << RESET; 
                else if (map.grid[y][x] == 'E') cout << RED << " 👿 " << RESET; 
                else if (map.grid[y][x] == 'T') cout << YELLOW << " 🎁 " << RESET; 
                else if (map.grid[y][x] == 'X') cout << RED << BOLD << bossIcon << RESET; 
                else cout << floorIcon; 
            }
            cout << "\n\n";
        }

        cout << "\nControls: [W A S D] Move | " << MAGENTA << BOLD << "[E] Open Inventory" << RESET << "\n";
        
        while (_kbhit()) { _getch(); } 
        char move = toupper(_getch()); 

        if (move == 'E') { player.openInventoryMenu(); clearScreen(); continue; }

        int nextX = px, nextY = py;
        if (move == 'W') nextY--; else if (move == 'S') nextY++; else if (move == 'A') nextX--; else if (move == 'D') nextX++; 

        if (nextX >= 0 && nextX < map.sizeX && nextY >= 0 && nextY < map.sizeY && map.grid[nextY][nextX] != '#') {
            px = nextX; py = nextY;
            char cell = map.grid[py][px];
            
            if (cell == 'E') {
                int spawnRoll = rand() % 100; 
                if (tier == 1) { 
                    if (spawnRoll < 30) { RedSlime e; combatLoop(&e, false, tier); } else { GreenSlime e; combatLoop(&e, false, tier); }
                } else if (tier == 2) { 
                    if (spawnRoll < 30) { Necromancer e; combatLoop(&e, false, tier); } else { SkeletonWarrior e; combatLoop(&e, false, tier); }
                } else if (tier == 3) { 
                    if (spawnRoll < 30) { FallenPaladin e; combatLoop(&e, false, tier); } else { AbyssalKnight e; combatLoop(&e, false, tier); }
                }
                if (player.isAlive()) map.grid[py][px] = '.'; 
                clearScreen();
            } 
            else if (cell == 'T') {
                cout << YELLOW << "\nYou opened a Treasure Chest!\n" << RESET;
                player.gainLoot(tier * 15, tier * 10, "", 0.0f, tier); 
                map.grid[py][px] = '.'; 
                waitForEnter(); clearScreen();
            } 
            else if (cell == 'X') {
                cout << RED << BOLD << "\nYou step into the boss's lair...\n" << RESET; waitForEnter();
                
                if (tier == 1) { KingSlime b; combatLoop(&b, true, tier); }
                else if (tier == 2) { GrimReaper b; combatLoop(&b, true, tier); }
                else if (tier == 3) { VoidCommander b; combatLoop(&b, true, tier); }
                
                if (player.isAlive()) {
                    cout << YELLOW << BOLD << "\n🏆 DUNGEON CONQUERED! 🏆\n" << RESET;
                    player.unlockDungeon(tier); waitForEnter(); inDungeon = false; 
                }
            }
        }
    }
}

//============================== Combat calculations ======================//

void Game::combatLoop(Enemy* enemy, bool isBoss, int tier) {
    clearScreen();
    cout << RED << BOLD << "\n⚠️  A wild " << enemy->getName() << " appears! ⚠️\n" << RESET; waitForEnter();

    while (player.isAlive() && enemy->isAlive()) {
        clearScreen(); player.showStats();
        cout << RED << BOLD << "\n--- ⚔️ COMBAT ⚔️ --- \n" << RESET;
        cout << "Enemy: " << RED << enemy->getName() << RESET << " | HP: " << RED << enemy->getHp() << RESET << "\n\n";
        cout << enemy->getSprite() << "\n\n";
        
        cout << "1. Attack\n2. Use Equipped Consumable (";
        if (player.inv.equippedConsumableIndex >= 0 && player.inv.equippedConsumableIndex < player.inv.slots.size()) 
            cout << player.inv.slots[player.inv.equippedConsumableIndex].item->getName(); 
        else cout << "None";
        cout << ")\nChoice: " << BOLD;
        
        int choice; cin >> choice; cin.clear(); cin.ignore(10000, '\n'); cout << RESET << "\n";

        if (choice == 1) {
            if (rand() % 100 < enemy->getDodgeChance()) cout << CYAN << BOLD << "\n💨 SWISH! The " << enemy->getName() << " DODGED your attack!\n" << RESET;
            else {
                int dmg = player.getDamage();
                if (rand() % 100 < player.getCritChance()) { dmg *= 2; cout << YELLOW << BOLD << "\n💥 CRITICAL HIT!\n" << RESET; }
                enemy->takeDamage(dmg); cout << "You hit the " << enemy->getName() << " for " << dmg << " damage!\n";
            }
        } else if (choice == 2) { player.useEquippedConsumable(); }

        if (enemy->isAlive()) {
            cout << "\nThe " << enemy->getName() << " attacks you!\n";
            if (rand() % 100 < player.getDodgeChance()) cout << CYAN << BOLD << "💨 SWISH! You DODGED the attack!\n" << RESET;
            else {
                int dmg = enemy->getDamage();
                if (rand() % 100 < enemy->getCritChance()) { dmg *= 2; cout << RED << BOLD << "💥 CRITICAL HIT! You were struck in a vital spot!\n" << RESET; }
                player.takeDamage(dmg); cout << "You took " << RED << dmg << RESET << " damage!\n";
            }
        }
        waitForEnter();
    }

    clearScreen();
    if (!player.isAlive()) cout << RED << BOLD << "\n☠️ *** YOU DIED *** ☠️\n" << RESET;
    else {
        cout << YELLOW << BOLD << "\nYou defeated the " << enemy->getName() << "!\n" << RESET;
        player.gainLoot(enemy->getXpReward(), enemy->getGoldReward(), enemy->materialDrop, enemy->dropChance, tier);        
    }
    waitForEnter();
}

void Game::saveMenu() { 
    clearScreen(); cout << CYAN << BOLD << "\n=== 💾 SAVE GAME 💾 ===\n\n" << RESET;
    for (int i = 1; i <= 3; i++) cout << i << ". Slot " << i << ": " << SaveManager::previewSaveSlot(i) << "\n";
    cout << "4. Cancel\nSave to which slot? " << BOLD;
    int choice; cin >> choice; cin.clear(); cin.ignore(10000, '\n'); cout << RESET;
    if (choice >= 1 && choice <= 3) {
        if (SaveManager::saveGame(player, choice)) cout << GREEN << "\nGame Saved to Slot " << choice << "!\n" << RESET;
        else cout << RED << "\nError saving game!\n" << RESET;
        waitForEnter();
    }
}

bool Game::loadMenu() {
    clearScreen(); cout << MAGENTA << BOLD << "\n=== 📂 LOAD GAME 📂 ===\n\n" << RESET;
    for (int i = 1; i <= 3; i++) cout << i << ". Slot " << i << ": " << SaveManager::previewSaveSlot(i) << "\n";
    cout << "4. Cancel\nLoad which slot? " << BOLD;
    int choice; cin >> choice; cin.clear(); cin.ignore(10000, '\n'); cout << RESET;
    if (choice >= 1 && choice <= 3) {
        if (SaveManager::loadGame(player, choice)) {
            cout << GREEN << "\nGame Loaded Successfully!\n" << RESET; waitForEnter(); return true;
        } else { cout << RED << "\nError: That slot is empty!\n" << RESET; waitForEnter(); }
    }
    return false;
}

void Game::gameLoop() {
    bool inGame = true;
    while (inGame) {
        if (!player.isAlive()) {
            clearScreen(); cout << RED << BOLD << "\n🏥 You wake up groggy back at the Base Camp... 🏥\n" << RESET;
            cout << YELLOW << "The monsters looted your pockets while you were unconscious!\nYou lost all your Gold!\n\n" << RESET;
            player.spendGold(player.getGold()); player.heal(true); waitForEnter();
        }
        clearScreen(); player.showStats();
        cout << BOLD << "\n--- 🗺️  WHERE TO GO? ---\n" << RESET;
        cout << "1. Base " << YELLOW << "(Merchant, Blacksmith & Rest)\n" << RESET;
        cout << "2. Enter the Dungeons " << MAGENTA << "(Progression)\n" << RESET;
        cout << CYAN << "\n3. Save Game\n" << RESET << RED << "4. Return to Main Menu\n" << RESET << BOLD << "Choice: " << RESET;
        
        int choice; cin >> choice; cin.clear(); cin.ignore(10000, '\n');
        if (choice == 1) visitBase(); else if (choice == 2) dungeonMenu(); else if (choice == 3) saveMenu(); else if (choice == 4) inGame = false; 
    }
}

void Game::mainMenu() {
    while (isRunning) {
        clearScreen();
        cout << GREEN << BOLD << "=================================\n        🟩 SLIME QUEST 🟩        \n=================================\n" << RESET;
        cout << "\n1. New Game\n2. Load Game\n3. Quit Game\n\nChoice: " << BOLD;
        int choice; cin >> choice; cin.clear(); cin.ignore(10000, '\n'); cout << RESET;
        if (choice == 1) {
            clearScreen(); player.reset();
            cout << "\nBrave adventurer, what is your name? \n> ";
            string inputName; cin >> inputName; cin.clear(); cin.ignore(10000, '\n'); player.setName(inputName);
            cout << "\nWelcome to the base camp, " << CYAN << BOLD << player.getName() << RESET << "!\n"; waitForEnter(); gameLoop(); 
        } 
        else if (choice == 2) { if (loadMenu()) gameLoop(); } else if (choice == 3) isRunning = false; 
    }
}

void Game::run() { mainMenu(); }
int main() {
    #ifdef _WIN32
        system("chcp 65001 > nul");
    #endif
    Game game; game.run(); return 0;
}