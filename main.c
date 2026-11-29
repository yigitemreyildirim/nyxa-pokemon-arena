#include "game.h"
#include <time.h>

static int hasHealthyPokemon(const Player *player) { // pokemonlarin can kontrolu
    for (int i = 0; i < MAX_PARTY_SIZE; i++) {
        if (player->Pokemons[i].currentHP > 0) {
            return 1;
        }
    }
    return 0;
}

void game(Player *player1, Player *player2) {
    if (player1 == NULL || player2 == NULL) {
        return;
    }

    int roundNumber = 1;
    RoundLog *logs = NULL;

    while (hasHealthyPokemon(player1) && hasHealthyPokemon(player2)) {
        RoundLog *resized = realloc(logs, (size_t)roundNumber * sizeof(RoundLog)); // her turdan once 1 eleman buyutuyoruz
        if (resized == NULL) {
            fprintf(stderr, "Memory allocation failed for battle history\n");
            free(logs);
            return;
        }
        logs = resized;

        roundTurn(roundNumber, player1, player2, &logs[roundNumber - 1]);
        roundNumber++;
    }

    int p1Alive = hasHealthyPokemon(player1);
    int p2Alive = hasHealthyPokemon(player2);

    printf("\n=== BATTLE OVER ===\n"); //kazanani yazdirmak icin
    if (p1Alive && !p2Alive) {
        printf("Winner: %s\n", player1->name);
    } else if (p2Alive && !p1Alive) {
        printf("Winner: %s\n", player2->name);
    } else {
        printf("Match ended in a draw.\n");
    }

    printf("\n=== ROUND LOGS ===\n");
    for (int i = 0; i < roundNumber - 1; i++) {
        printf("Round %d: %s\n", logs[i].roundNumber, logs[i].summary);
    }

    free(logs); // bellek sizintisi icin
}

void freeMemory(Type types[POKEMON_TYPE_COUNT], Move *moves, int moveCount, Pokemon *pokemons, int pokemonCount) {
    freePokemons(pokemons, pokemonCount);
    freeMoves(moves, moveCount);
    freeTypes(types);
}

int main(void) {
    srand((unsigned int)time(NULL)); // rand fonksiyonunun gercekten farkli sayi uretmesi icin

    Type types[POKEMON_TYPE_COUNT];
    Move *moves = NULL;
    int moveCount = 0;
    Pokemon *pokemons = NULL;
    int pokemonCount = 0;

    Player player1 = {0};
    Player player2 = {0};

    initialize(types, &moves, &moveCount, &pokemons, &pokemonCount, &player1, &player2);
    game(&player1, &player2);
    freeMemory(types, moves, moveCount, pokemons, pokemonCount);

    return 0;
}