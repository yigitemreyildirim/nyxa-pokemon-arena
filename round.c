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

static void checkInputEnd(int scanResult) { // girdi biterse sonsuz donguye girmemesi icin
    if (scanResult == EOF) {
        fprintf(stderr, "\nInput ended unexpectedly\n");
        exit(EXIT_FAILURE);
    }
}

static int findNextHealthyPokemon(const Player *player) { // pokemonlardan birinin cani biterse digerine gecsin diye
    for (int step = 1; step < MAX_PARTY_SIZE; step++) {
        int i = (player->currentIndex + step) % MAX_PARTY_SIZE; // siradakinden baslayip basa donuyor
        if (player->Pokemons[i].currentHP > 0) {
            return i;
        }
    }
    return -1;
}

static void readPlayerAction(const Player *player, PlayerChoice *choice) { // once sadece 1-2-3 secimini aliyor
    int action = 0;
    const Pokemon *active = &player->Pokemons[player->currentIndex]; // o anki pokemon

    while (1) {
        printf("\n%s (%s, HP %d/%d)\n  1- Attack\n  2- Change Pokemon\n  3- Move\nPlease select an action: ",player->name, active->name, active->currentHP, active->maxHP);
        int result = scanf("%d", &action);
        checkInputEnd(result);
        flushInputLine();

        if (result == 1 && (action == ACTION_ATTACK || action == ACTION_CHANGE_POKEMON || action == ACTION_MOVE)) { // secenekler disinde birsey secilmemesi icin
            break;
        }
        printf("Invalid choice. Please enter 1, 2, or 3.\n");
    }

    choice->action = (TurnAction)action;
}

static void readPlayerChoice(const Player *player, const Player *opponent, PlayerChoice *choice) { // oyuncunun secimini isliyor
    const Pokemon *active = &player->Pokemons[player->currentIndex]; // o anki pokemon

    choice->moveIndex = 0;
    choice->partyIndex = player->currentIndex;
    choice->targetPosition = player->position;

    printf("\n%s (%s):\n", player->name, active->name);

    if (choice->action == ACTION_ATTACK) { // yaptigi secime gore guncel veriyi ekrana basiyor
        while (1) {
            for (int i = 0; i < POKEMON_MOVE_LIMIT; i++) {
                printf("%d- %s (range %d)    ", i + 1, active->moves[i].name, active->moves[i].range);
                if (i % 2 == 1) { // her satirda 2 hamle
                    printf("\n");
                }
            }
            printf("Please select a move: ");
            int selected = 0;
            int result = scanf("%d", &selected);
            checkInputEnd(result);
            flushInputLine();

            if (result == 1 && selected >= 1 && selected <= POKEMON_MOVE_LIMIT) {
                choice->moveIndex = selected - 1; // dizi 0'dan basladigi icin 1 cikariyoruz
                break;
            }
            printf("Invalid move. Try again.\n");
        }
    } else if (choice->action == ACTION_CHANGE_POKEMON) {
        while (1) {
            for (int i = 0; i < MAX_PARTY_SIZE; i++) {
                if (player->Pokemons[i].currentHP > 0) { // sadece cani olanlar listeleniyor
                    printf("%d- %s (HP %d/%d)\n", i + 1, player->Pokemons[i].name, player->Pokemons[i].currentHP, player->Pokemons[i].maxHP);
                }
            }
            printf("Please select a Pokemon to switch: ");
            int selected = 0;
            int result = scanf("%d", &selected);
            checkInputEnd(result);
            flushInputLine();

            if (result == 1 && selected >= 1 && selected <= MAX_PARTY_SIZE && player->Pokemons[selected - 1].currentHP > 0) {
                choice->partyIndex = selected - 1;
                break;
            }
            printf("Invalid or fainted Pokemon. Try again.\n");
        }
    } else if (choice->action == ACTION_MOVE) {
        while (1) {
            printf("Please enter target x and y: ");
            int result = scanf("%d %d", &choice->targetPosition.x, &choice->targetPosition.y);
            checkInputEnd(result);
            flushInputLine();

            if (result != 2) {
                printf("Invalid coordinates. Try again.\n");
                continue;
            }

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
    readPlayerAction(player1, &c1); // once iki oyuncudan da eylem turu aliniyor
    readPlayerAction(player2, &c2);
    readPlayerChoice(player1, player2, &c1); // birinci oyuncunun guncel durumunu yaziyor ve secimi aliyor
    readPlayerChoice(player2, player1, &c2);

    // Pokemon degistirme
    if (c1.action == ACTION_CHANGE_POKEMON) {
        if (c1.partyIndex >= 0 && c1.partyIndex < MAX_PARTY_SIZE && player1->Pokemons[c1.partyIndex].currentHP > 0) {
            player1->currentIndex = c1.partyIndex;
            snprintf(summary + strlen(summary), sizeof(summary) - strlen(summary), "%s switched to %s; ", player1->name, player1->Pokemons[player1->currentIndex].name);
        } else {
            printf("Invalid or fainted Pokemon for %s. Keeping active Pokemon.\n", player1->name);
        }
    }

    if (c2.action == ACTION_CHANGE_POKEMON) {
        if (c2.partyIndex >= 0 && c2.partyIndex < MAX_PARTY_SIZE && player2->Pokemons[c2.partyIndex].currentHP > 0) {
            player2->currentIndex = c2.partyIndex;
            snprintf(summary + strlen(summary), sizeof(summary) - strlen(summary), "%s switched to %s; ", player2->name, player2->Pokemons[player2->currentIndex].name);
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
            snprintf(summary + strlen(summary), sizeof(summary) - strlen(summary), "%s moved to (%d,%d); ", firstP->Pokemons[firstP->currentIndex].name, firstP->position.x, firstP->position.y);
        } else {
            printf("Movement to (%d,%d) cancelled for %s.\n",
                   firstC->targetPosition.x, firstC->targetPosition.y, firstP->name); //hamle gecersizse nedenini gostermesi icin
            snprintf(summary + strlen(summary), sizeof(summary) - strlen(summary), "%s move cancelled; ", firstP->Pokemons[firstP->currentIndex].name);
        }
    }

    if (secondC->action == ACTION_MOVE) {
        if (isValidMoveTarget(secondP, firstP, secondC->targetPosition) && // hareketler gecerli mi
            !(secondC->targetPosition.x == firstP->position.x && secondC->targetPosition.y == firstP->position.y)) {
            secondP->position = secondC->targetPosition;
            snprintf(summary + strlen(summary), sizeof(summary) - strlen(summary), "%s moved to (%d,%d); ", secondP->Pokemons[secondP->currentIndex].name, secondP->position.x, secondP->position.y);
        } else {
            printf("Movement to (%d,%d) cancelled for %s.\n",
                   secondC->targetPosition.x, secondC->targetPosition.y, secondP->name);
            snprintf(summary + strlen(summary), sizeof(summary) - strlen(summary), "%s move cancelled; ", secondP->Pokemons[secondP->currentIndex].name);
        }
    }

    // Saldirilar baslamadan once sahadaki asil saldirganlari kaydediyoruz
    Pokemon *initialAtk1 = &firstP->Pokemons[firstP->currentIndex];
    Pokemon *initialAtk2 = &secondP->Pokemons[secondP->currentIndex];

    // 1. oyuncunun saldirisi
    if (firstC->action == ACTION_ATTACK && firstC->moveIndex >= 0 && firstC->moveIndex < POKEMON_MOVE_LIMIT) {
        Pokemon *def1 = &secondP->Pokemons[secondP->currentIndex];
        if (initialAtk1->currentHP > 0 && def1->currentHP > 0) {
            const Move *move1 = &initialAtk1->moves[firstC->moveIndex];
            int dmg1 = applyDamage(initialAtk1, def1, move1, firstP->position, secondP->position);
            if (calculateDistance(firstP->position, secondP->position) > move1->range) { // menzil disindaysa iskaladi
                snprintf(summary + strlen(summary), sizeof(summary) - strlen(summary), "%s used %s (missed); ", initialAtk1->name, move1->name);
            } else {
                snprintf(summary + strlen(summary), sizeof(summary) - strlen(summary), "%s used %s (%d damage); ", initialAtk1->name, move1->name, dmg1);
            }

            if (def1->currentHP == 0) {
                printf("%s fainted!\n", def1->name);
                snprintf(summary + strlen(summary), sizeof(summary) - strlen(summary), "%s fainted; ", def1->name);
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
            const Move *move2 = &initialAtk2->moves[secondC->moveIndex];
            int dmg2 = applyDamage(initialAtk2, def2, move2, secondP->position, firstP->position);
            if (calculateDistance(secondP->position, firstP->position) > move2->range) { // menzil disindaysa iskaladi
                snprintf(summary + strlen(summary), sizeof(summary) - strlen(summary), "%s used %s (missed); ", initialAtk2->name, move2->name);
            } else {
                snprintf(summary + strlen(summary), sizeof(summary) - strlen(summary), "%s used %s (%d damage); ", initialAtk2->name, move2->name, dmg2);
            }

            if (def2->currentHP == 0) {
                printf("%s fainted!\n", def2->name);
                snprintf(summary + strlen(summary), sizeof(summary) - strlen(summary), "%s fainted; ", def2->name);
                int nextIndex = findNextHealthyPokemon(firstP); //yeni pokemonu ortaya cikariyor digeri olduyse
                if (nextIndex != -1) {
                    firstP->currentIndex = nextIndex;
                }
            }
        }
    }

    size_t summaryLen = strlen(summary);
    if (summaryLen >= 2 && strcmp(summary + summaryLen - 2, "; ") == 0) { // sondaki ayirici siliniyor
        summary[summaryLen - 2] = '\0';
    }

    if (log != NULL) {
        log->roundNumber = roundNumber;
        snprintf(log->summary, ROUND_SUMMARY_LEN, "%s", summary); // logu yazdirma
    }
}