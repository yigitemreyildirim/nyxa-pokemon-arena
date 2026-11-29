#include "game.h"

typedef enum TurnAction {
    ACTION_ATTACK = 1,
    ACTION_CHANGE_POKEMON = 2,
    ACTION_MOVE = 3
} TurnAction;

typedef struct PlayerChoice { // playerin tek turluk verilerini tutuyor
    TurnAction action;
    int moveIndex;
    int partyIndex;
    Position targetPosition;
} PlayerChoice;

static void flushInputLine(void) { // fazla girdileri baska tura kaymasini onlemek icin
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
    }
}

static int findNextHealthyPokemon(const Player *player) { // pokemonlardan birinin cani biterse digerine gecsin diye
    for (int i = 0; i < MAX_PARTY_SIZE; i++) {
        if (player->Pokemons[i].currentHP > 0) {
            return i;
        }
    }
    return -1;
}

static void readPlayerChoice(const Player *player, const Player *opponent, PlayerChoice *choice) { // oyuncunun secimini isliyor
    int action = 0;
    const Pokemon *active = &player->Pokemons[player->currentIndex]; // o anki pokemon

    while (1) {
        printf("\n%s (%s, HP %d/%d) - 1: Attack, 2: Change Pokemon, 3: Move: ",player->name, active->name, active->currentHP, active->maxHP);
        if (scanf("%d", &action) != 1) {
            flushInputLine();
            printf("Invalid choice. Please enter 1, 2, or 3.\n");
            continue;
        }
        flushInputLine();

        if (action == ACTION_ATTACK || action == ACTION_CHANGE_POKEMON || action == ACTION_MOVE) { // secenekler disinde birsey secilmemesi icin
            break;
        }
        printf("Invalid choice. Please enter 1, 2, or 3.\n");
    }

    choice->action = (TurnAction)action;
    choice->moveIndex = 0;
    choice->partyIndex = player->currentIndex;
    choice->targetPosition = player->position;

    if (choice->action == ACTION_ATTACK) { // yaptigi secime gore guncel veriyi ekrana basiyor
        while (1) {
            for (int i = 0; i < POKEMON_MOVE_LIMIT; i++) {
                if (active->moves[i].name != NULL) {
                    printf("[%d] %s (Pwr: %d, Rng: %d)  ", i, active->moves[i].name, active->moves[i].power, active->moves[i].range);
                }
            }
            printf("\nMove index: ");
            if (scanf("%d", &choice->moveIndex) != 1) {
                flushInputLine();
                printf("Invalid move index. Try again.\n");
                continue;
            }
            flushInputLine();

            if (choice->moveIndex >= 0 && choice->moveIndex < POKEMON_MOVE_LIMIT && active->moves[choice->moveIndex].name != NULL) {
                break;
            }
            printf("Invalid move index. Try again.\n");
        }
    } else if (choice->action == ACTION_CHANGE_POKEMON) {
        while (1) {
            for (int i = 0; i < MAX_PARTY_SIZE; i++) {
                printf("[%d] %s (%d/%d)  ", i, player->Pokemons[i].name, player->Pokemons[i].currentHP, player->Pokemons[i].maxHP);
            }
            printf("\nParty index: ");
            if (scanf("%d", &choice->partyIndex) != 1) {
                flushInputLine();
                printf("Invalid party index. Try again.\n");
                continue;
            }
            flushInputLine();

            if (choice->partyIndex >= 0 && choice->partyIndex < MAX_PARTY_SIZE && player->Pokemons[choice->partyIndex].currentHP > 0) {
                break;
            }
            printf("Invalid or fainted Pokemon. Try again.\n");
        }
    } else if (choice->action == ACTION_MOVE) {
        while (1) {
            printf("Target x y: ");
            if (scanf("%d %d", &choice->targetPosition.x, &choice->targetPosition.y) != 2) {
                flushInputLine();
                printf("Invalid coordinates. Try again.\n");
                continue;
            }
            flushInputLine();

            if (isValidMoveTarget(player, opponent, choice->targetPosition)) {
                break;
            }
            printf("Invalid move target (%d,%d). Try again.\n",choice->targetPosition.x, choice->targetPosition.y);
        }
    }
}

static void orderBySpeed(Player *p1, PlayerChoice *c1, Player *p2, PlayerChoice *c2, Player **firstP, PlayerChoice **firstC, Player **secondP, PlayerChoice **secondC) {
    if (p2->Pokemons[p2->currentIndex].speed > p1->Pokemons[p1->currentIndex].speed) { // Aktif Pokemon hizina gore hem hareket hem saldiri sirasini belirler
        *firstP = p2;
        *firstC = c2;
        *secondP = p1;
        *secondC = c1;
    } else {
        *firstP = p1;
        *firstC = c1;
        *secondP = p2;
        *secondC = c2;
    }
}

void roundTurn(int roundNumber, Player *player1, Player *player2, RoundLog *log) {
    if (player1 == NULL || player2 == NULL) {
        return;
    } // oyuncu kontrolu

    PlayerChoice c1, c2;
    char summary[ROUND_SUMMARY_LEN] = ""; // 200 harfe kadar log tutuyor

    printBoard(player1, player2);
    readPlayerChoice(player1, player2, &c1); // birinci oyuncunun guncel durumunu yaziyor ve secimi aliyor
    readPlayerChoice(player2, player1, &c2);

    // Pokemon degistirme
    if (c1.action == ACTION_CHANGE_POKEMON) {
        if (c1.partyIndex >= 0 && c1.partyIndex < MAX_PARTY_SIZE && player1->Pokemons[c1.partyIndex].currentHP > 0) {
            player1->currentIndex = c1.partyIndex;
            snprintf(summary + strlen(summary), sizeof(summary) - strlen(summary), "P1->%s ", player1->Pokemons[player1->currentIndex].name);
        } else {
            printf("Invalid or fainted Pokemon for %s. Keeping active Pokemon.\n", player1->name);
        }
    }

    if (c2.action == ACTION_CHANGE_POKEMON) {
        if (c2.partyIndex >= 0 && c2.partyIndex < MAX_PARTY_SIZE && player2->Pokemons[c2.partyIndex].currentHP > 0) {
            player2->currentIndex = c2.partyIndex;
            snprintf(summary + strlen(summary), sizeof(summary) - strlen(summary), "P2->%s ", player2->Pokemons[player2->currentIndex].name);
        } else {
            printf("Invalid or fainted Pokemon for %s. Keeping active Pokemon.\n", player2->name);
        }
    }

    // hiz sirasina gore
    Player *firstP, *secondP;
    PlayerChoice *firstC, *secondC;
    orderBySpeed(player1, &c1, player2, &c2, &firstP, &firstC, &secondP, &secondC); // hangisinin once saldiricagi belirlendi

    if (firstC->action == ACTION_MOVE) {
        if (isValidMoveTarget(firstP, secondP, firstC->targetPosition)) {
            firstP->position = firstC->targetPosition;
            snprintf(summary + strlen(summary), sizeof(summary) - strlen(summary), "%s move(%d,%d) ", firstP->name, firstP->position.x, firstP->position.y);
        } else {
            printf("Invalid move target (%d,%d) for %s.\n",
                   firstC->targetPosition.x, firstC->targetPosition.y, firstP->name); //hamle gecersizse nedenini gostermesi icin
        }
    }

    if (secondC->action == ACTION_MOVE) {
        if (isValidMoveTarget(secondP, firstP, secondC->targetPosition) && // hareketler gecerli mi
            !(secondC->targetPosition.x == firstP->position.x && secondC->targetPosition.y == firstP->position.y)) {
            secondP->position = secondC->targetPosition;
            snprintf(summary + strlen(summary), sizeof(summary) - strlen(summary), "%s move(%d,%d) ", secondP->name, secondP->position.x, secondP->position.y);
        } else {
            printf("Invalid move target (%d,%d) for %s.\n",
                   secondC->targetPosition.x, secondC->targetPosition.y, secondP->name);
        }
    }

    // Saldirilar baslamadan once sahadaki asil saldirganlari kaydediyoruz
    Pokemon *initialAtk1 = &firstP->Pokemons[firstP->currentIndex];
    Pokemon *initialAtk2 = &secondP->Pokemons[secondP->currentIndex];

    // 1. Oyuncunun Saldirisi
    if (firstC->action == ACTION_ATTACK && firstC->moveIndex >= 0 && firstC->moveIndex < POKEMON_MOVE_LIMIT) {
        Pokemon *def1 = &secondP->Pokemons[secondP->currentIndex];
        if (initialAtk1->currentHP > 0 && def1->currentHP > 0) {
            int dmg1 = applyDamage(initialAtk1, def1, &initialAtk1->moves[firstC->moveIndex], firstP->position, secondP->position);
            if (dmg1 > 0) {
                snprintf(summary + strlen(summary), sizeof(summary) - strlen(summary), "%s-%d ", initialAtk1->name, dmg1);
            } else {
                snprintf(summary + strlen(summary), sizeof(summary) - strlen(summary), "%s-miss ", initialAtk1->name);
            }

            if (def1->currentHP == 0) {
                int nextIndex = findNextHealthyPokemon(secondP); //yeni pokemonu ortaya cikariyor digeri olduyse
                if (nextIndex != -1) {
                    secondP->currentIndex = nextIndex;
                }
            }
        }
    }

    // 2. Oyuncunun Saldirisi 
    if (secondC->action == ACTION_ATTACK && secondC->moveIndex >= 0 && secondC->moveIndex < POKEMON_MOVE_LIMIT) { //sadece bastaki Pokemon hala hayattaysa saldirabilir
        Pokemon *def2 = &firstP->Pokemons[firstP->currentIndex];
        if (initialAtk2->currentHP > 0 && def2->currentHP > 0) {
            int dmg2 = applyDamage(initialAtk2, def2, &initialAtk2->moves[secondC->moveIndex], secondP->position, firstP->position);
            if (dmg2 > 0) {
                snprintf(summary + strlen(summary), sizeof(summary) - strlen(summary), "%s-%d ", initialAtk2->name, dmg2);
            } else {
                snprintf(summary + strlen(summary), sizeof(summary) - strlen(summary), "%s-miss ", initialAtk2->name);
            }

            if (def2->currentHP == 0) {
                int nextIndex = findNextHealthyPokemon(firstP);
                if (nextIndex != -1) {
                    firstP->currentIndex = nextIndex;
                }
            }
        }
    }

    if (log != NULL) {
        log->roundNumber = roundNumber;
        snprintf(log->summary, ROUND_SUMMARY_LEN, "%s", summary); // logu yazdirma
    }
}