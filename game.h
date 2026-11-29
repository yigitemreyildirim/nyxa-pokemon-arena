#ifndef NYXA_GAME_H
#define NYXA_GAME_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PARTY_SIZE 6
#define POKEMON_TYPE_COUNT 18
#define TOTAL_TYPE_EFFECTS 19
#define ROUND_SUMMARY_LEN 200  
#define POKEMON_MOVE_LIMIT 4   
#define ARENA_SIZE 10

typedef struct TypeEffect {
    char *atkName;
    char *defName;
    float multiplier;    // hasar carpani
} TypeEffect;

typedef struct Type {
    char *name;
    TypeEffect effects[TOTAL_TYPE_EFFECTS];
} Type;

typedef enum AttackType {
    PHYSICAL_DAMAGE,
    SPECIAL_DAMAGE
} AttackType;

typedef struct Move {
    char *name;
    Type *type;
    AttackType category;
    int power;
    int range;
} Move;

typedef struct Position {
    int x;
    int y;
} Position;

typedef struct Pokemon {
    char *name;
    Type types[2];
    int maxHP;
    int currentHP;
    int attack;
    int defense;
    int spAtk;
    int spDef;
    int speed;
    Move moves[POKEMON_MOVE_LIMIT];
} Pokemon;

typedef struct Player {
    char *name;
    Pokemon Pokemons[MAX_PARTY_SIZE];
    int currentIndex;
    Position position;
} Player;

typedef struct RoundLog {
    int roundNumber;
    char summary[ROUND_SUMMARY_LEN];
} RoundLog;

// verileri yuklemek icin
void initializeTypes(Type types[POKEMON_TYPE_COUNT]);
Move *initializeMoves(Type types[POKEMON_TYPE_COUNT], int *outMoveCount);
Pokemon *initializePokemons(Type types[POKEMON_TYPE_COUNT], Move *moves, int moveCount, int *outPokemonCount);

// tahta ve mesafe fonksiyonlari
int calculateDistance(Position pos1, Position pos2);
void printBoard(const Player *player1, const Player *player2);

// hareket ve savas fonksiyonlari
int isValidMoveTarget(const Player *player, const Player *otherPlayer, Position target);
int applyDamage(Pokemon *attacker, Pokemon *defender, const Move *move,Position attackerPosition, Position defenderPosition);

// oyunu baslatmak icin
void initialize(Type types[POKEMON_TYPE_COUNT],Move **moves, int *outMoveCount,Pokemon **pokemons, int *outPokemonCount,Player *player1, Player *player2);

// tur fonksiyonu
void roundTurn(int roundNumber, Player *player1, Player *player2, RoundLog *log);

void game(Player *player1, Player *player2);
void freeMemory(Type types[POKEMON_TYPE_COUNT], Move *moves, int moveCount, Pokemon *pokemons, int pokemonCount);



// bellek temizleme icin
void freePokemons(Pokemon *pokemons, int pokemonCount);
void freeTypes(Type types[POKEMON_TYPE_COUNT]);
void freeMoves(Move *moves, int moveCount);

#endif