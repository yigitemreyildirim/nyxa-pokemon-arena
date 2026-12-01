#include "game.h"
#include <time.h>

static char *createDynamicString(const char *src) {  //verilen metni dinamik olarak kopyaliyor
    size_t len = strlen(src) + 1;
    char *dst = malloc(len);
    if (dst == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(EXIT_FAILURE);
    }
    memcpy(dst, src, len);
    return dst;
}

static int countLines(FILE *filepointer) { // dosyadaki dolu satirlari sayiyor
    int count = 0;
    int hasContent = 0;
    int c;

    while ((c = fgetc(filepointer)) != EOF) {
        if (c == '\n') {
            if (hasContent) {
                count++;
            }
            hasContent = 0;
        } else if (c != ' ' && c != '\t' && c != '\r') {
            hasContent = 1;
        }
    }
    if (hasContent) { // son satirin sonunda '\n' olmayabilir
        count++;
    }

    return count;
}

void initializeTypes(Type types[POKEMON_TYPE_COUNT]) { //types.txt dosyasindaki 18 tipi ve carpanlari okuyor
    FILE *filepointer = fopen("types.txt", "r");
    if (filepointer == NULL) {
        fprintf(stderr, "Could not open types.txt\n");
        exit(EXIT_FAILURE);
    }

    char typeLine[128];
    for (int i = 0; i < POKEMON_TYPE_COUNT; i++) {
        if (fgets(typeLine, sizeof(typeLine), filepointer) == NULL) {
            fprintf(stderr, "Unexpected EOF in types.txt at block %d\n", i);
            fclose(filepointer);
            exit(EXIT_FAILURE);
        }
        typeLine[strcspn(typeLine, "\r\n")] = '\0'; // ilk \r veya \n karakterini bulup yerine '\0' koyarak satır sonunu temizler
        types[i].name = createDynamicString(typeLine);

        for (int j = 0; j < POKEMON_TYPE_COUNT; j++) {
            float mult = 1.0f;
            char def_type[64];
            if (fscanf(filepointer, "%63s %f", def_type, &mult) != 2) {  // buffer overflow onleyici onlem
                fprintf(stderr, "Invalid effect line in types.txt for %s\n", types[i].name);
                fclose(filepointer);
                exit(EXIT_FAILURE);
            }
            types[i].effects[j].atkName = createDynamicString(types[i].name);
            types[i].effects[j].defName = createDynamicString(def_type);
            types[i].effects[j].multiplier = mult;
        }

        types[i].effects[POKEMON_TYPE_COUNT].atkName = createDynamicString(types[i].name); //yeni type pokemon icin
        types[i].effects[POKEMON_TYPE_COUNT].defName = createDynamicString("None");
        types[i].effects[POKEMON_TYPE_COUNT].multiplier = 1.0f;

        int c;
        while ((c = fgetc(filepointer)) != '\n' && c != EOF) {  // yeni ozelligi satir basina goturuyor ve dosya bittiginde hata onler
        }
    }

    fclose(filepointer);
}

static Type *findTypeByName(Type types[POKEMON_TYPE_COUNT], const char *typeName) { // dizide turu ariyor
    for (int i = 0; i < POKEMON_TYPE_COUNT; i++) {
        if (types[i].name != NULL && strcmp(types[i].name, typeName) == 0) {
            return &types[i];
        }
    }
    return NULL;
}

Move *initializeMoves(Type types[POKEMON_TYPE_COUNT], int *outMoveCount) { 
    FILE *filepointer = fopen("moves.txt", "r");
    if (filepointer == NULL) {
        fprintf(stderr, "Could not open moves.txt\n");
        exit(EXIT_FAILURE);
    }

    int count = countLines(filepointer); // once satir sayisini buluyoruz
    if (count == 0) {
        fprintf(stderr, "moves.txt is empty\n");
        fclose(filepointer);
        exit(EXIT_FAILURE);
    }

    fclose(filepointer); // basa donmek icin dosyayi kapatip tekrar aciyoruz
    filepointer = fopen("moves.txt", "r");
    if (filepointer == NULL) {
        fprintf(stderr, "Could not open moves.txt\n");
        exit(EXIT_FAILURE);
    }

    Move *moves = malloc((size_t)count * sizeof(Move)); // dinamik array icin alan belirleme
    if (moves == NULL) {
        fprintf(stderr, "Memory allocation failed while reading moves.txt\n");
        fclose(filepointer);
        exit(EXIT_FAILURE);
    }

    char moveName[64];
    char typeStr[64];  //kelime kelime dizilere kaydettim
    char catStr[64];
    float powerValue = 0.0f;

    // format: Name Type Category Power (bosluk ile ayrilmis)
    for (int i = 0; i < count; i++) {
        if (fscanf(filepointer, "%63s %63s %63s %f", moveName, typeStr, catStr, &powerValue) != 4) {  // buffer overflow onleyici onlem
            fprintf(stderr, "Invalid move format in moves.txt at line %d\n", i + 1);
            freeMoves(moves, i); // o ana kadar okunanlari temizliyoruz
            fclose(filepointer);
            exit(EXIT_FAILURE);
        }

        Type *matchedType = findTypeByName(types, typeStr);
        if (matchedType == NULL) {
            fprintf(stderr, "Unknown type '%s' for move '%s'\n", typeStr, moveName);
            freeMoves(moves, i);
            fclose(filepointer);
            exit(EXIT_FAILURE);
        }

        AttackType category;
        int range = 0;
        if (strcmp(catStr, "Physical") == 0) { //fizikselse range 2 
            category = PHYSICAL_DAMAGE;
            range = 2;
        } else if (strcmp(catStr, "Special") == 0) { // ozelse range 4
            category = SPECIAL_DAMAGE;
            range = 4;
        } else {
            fprintf(stderr, "Invalid category '%s' for move '%s'\n", catStr, moveName);
            freeMoves(moves, i);
            fclose(filepointer);
            exit(EXIT_FAILURE);
        }

        int power = (int)powerValue;

        moves[i].name = createDynamicString(moveName);
        moves[i].type = matchedType;
        moves[i].category = category;
        moves[i].power = power;
        moves[i].range = range;
    }

    fclose(filepointer);
    *outMoveCount = count;  //kac tane hamle yapildigini bildirmek icin
    return moves;
}

static void fillTypeEntry(Type *dest, Type types[POKEMON_TYPE_COUNT], const char *typeName) { //tip adina gore default deger atar
    if (strcmp(typeName, "None") == 0 || strcmp(typeName, "-") == 0) {
        dest->name = createDynamicString("None");
        for (int i = 0; i < TOTAL_TYPE_EFFECTS; i++) {
            dest->effects[i].atkName = createDynamicString("None");
            dest->effects[i].defName = createDynamicString("None");
            dest->effects[i].multiplier = 1.0f;
        }
        return;
    }

    Type *found = findTypeByName(types, typeName);
    if (found == NULL) {
        fprintf(stderr, "Unknown type '%s' in pokemons.txt\n", typeName);
        exit(EXIT_FAILURE);
    }

    dest->name = createDynamicString(found->name);
    for (int i = 0; i < TOTAL_TYPE_EFFECTS; i++) { // pokemonun tipini bulup dinamik kopyalayıp hedef pokemonun tipine kaydediyor
        dest->effects[i].atkName = createDynamicString(found->effects[i].atkName);
        dest->effects[i].defName = createDynamicString(found->effects[i].defName);
        dest->effects[i].multiplier = found->effects[i].multiplier;
    }
}

Pokemon *initializePokemons(Type types[POKEMON_TYPE_COUNT], Move *moves, int moveCount, int *outPokemonCount) {
    const char *fileName = "pokemon.txt"; // belgede gecen dosya adi
    FILE *filepointer = fopen(fileName, "r");
    if (filepointer == NULL) {
        fileName = "pokemons.txt"; // diger isimle de deniyoruz
        filepointer = fopen(fileName, "r");
    }
    if (filepointer == NULL) {
        fprintf(stderr, "Could not open pokemon.txt\n");
        exit(EXIT_FAILURE);
    }

    if (moveCount < POKEMON_MOVE_LIMIT) {
        fprintf(stderr, "Not enough moves in moves.txt to assign %d moves\n", POKEMON_MOVE_LIMIT);
        fclose(filepointer);
        exit(EXIT_FAILURE);
    }

    int count = countLines(filepointer); // once satir sayisini buluyoruz
    if (count == 0) {
        fprintf(stderr, "Pokemon file is empty\n");
        fclose(filepointer);
        exit(EXIT_FAILURE);
    }

    fclose(filepointer); // basa donmek icin dosyayi kapatip tekrar aciyoruz
    filepointer = fopen(fileName, "r");
    if (filepointer == NULL) {
        fprintf(stderr, "Could not open %s\n", fileName);
        exit(EXIT_FAILURE);
    }

    Pokemon *pokemons = malloc((size_t)count * sizeof(Pokemon)); // tam satir sayisi kadar alan
    if (pokemons == NULL) {
        fprintf(stderr, "Memory allocation failed while reading pokemon file\n");
        fclose(filepointer);
        exit(EXIT_FAILURE);
    }

    char pokeName[64];
    char type1Str[64];
    char type2Str[64];
    int hpValue, atkValue, defValue, spAtkValue, spDefValue, spdValue;

    // Format: Name Type1 Type2 MaxHP Attack Defense SpAtk SpDef Speed  2. tip yoksa -
    for (int i = 0; i < count; i++) {
        if (fscanf(filepointer, "%63s %63s %63s %d %d %d %d %d %d", pokeName, type1Str, type2Str,&hpValue, &atkValue, &defValue, &spAtkValue, &spDefValue, &spdValue) != 9) {
            fprintf(stderr, "Invalid pokemon format in pokemon file at line %d\n", i + 1);  //ozelliklerin eksiklik kontrolleri
            freePokemons(pokemons, i);
            fclose(filepointer);
            exit(EXIT_FAILURE);
        }

        Pokemon *current = &pokemons[i];
        memset(current, 0, sizeof(Pokemon)); // yanlis verilerle karsilasmamak icin verileri temizledim

        current->name = createDynamicString(pokeName);
        fillTypeEntry(&current->types[0], types, type1Str); // ana tipi
        fillTypeEntry(&current->types[1], types, type2Str); // yna ozelligi

        current->maxHP = hpValue;  //stringleri sayiya cevirme
        current->currentHP = current->maxHP;
        current->attack = atkValue;
        current->defense = defValue;
        current->spAtk = spAtkValue;
        current->spDef = spDefValue;
        current->speed = spdValue;

        // benzersiz 4 hamle sec
        int chosenMoves[POKEMON_MOVE_LIMIT] = {0};
        for (int m = 0; m < POKEMON_MOVE_LIMIT; m++) {
            int moveIdxRand, duplicateMove;
            do {
                moveIdxRand = rand() % moveCount;
                duplicateMove = 0;
                for (int k = 0; k < m; k++) {
                    if (chosenMoves[k] == moveIdxRand) {
                        duplicateMove = 1;
                    }
                }
            } while (duplicateMove);

            chosenMoves[m] = moveIdxRand;
            current->moves[m] = moves[moveIdxRand];
            current->moves[m].name = createDynamicString(moves[moveIdxRand].name);
        }
    }

    fclose(filepointer);
    *outPokemonCount = count;
    return pokemons;
}

void freePokemons(Pokemon *pokemons, int pokemonCount) { //pokemonlarla isimiz bittiginde bellegi geri teslim icin
    if (pokemons == NULL) {
        return;
    }

    for (int i = 0; i < pokemonCount; i++) {
        free(pokemons[i].name);

        for (int t = 0; t < 2; t++) {
            free(pokemons[i].types[t].name);
            for (int j = 0; j < TOTAL_TYPE_EFFECTS; j++) {
                free(pokemons[i].types[t].effects[j].atkName);
                free(pokemons[i].types[t].effects[j].defName);
            }
        }

        for (int m = 0; m < POKEMON_MOVE_LIMIT; m++) {
            free(pokemons[i].moves[m].name);
        }
    }

    free(pokemons);
}

void freeTypes(Type types[POKEMON_TYPE_COUNT]) {// bir turun diger ture dayanikliligi icin kullandigimiz type'i isimiz bittiginde bellegi geri teslim icin
    if (types == NULL) {
        return;
    }

    for (int i = 0; i < POKEMON_TYPE_COUNT; i++) {
        free(types[i].name);

        for (int j = 0; j < TOTAL_TYPE_EFFECTS; j++) {
            free(types[i].effects[j].atkName);
            free(types[i].effects[j].defName);
        }
    }
}

void freeMoves(Move *moves, int moveCount) { // salddiri turlerini isimiz bittiginde bellege teslim
    if (moves == NULL) {
        return;
    }

    for (int i = 0; i < moveCount; i++) {
        free(moves[i].name);
    }

    free(moves);
}

void initialize(Type types[POKEMON_TYPE_COUNT], Move **moves, int *outMoveCount, Pokemon **pokemons, int *outPokemonCount, Player *player1, Player *player2) {
    srand((unsigned int)time(NULL)); // rand fonksiyonunun gercekten farkli sayi uretmesi icin

    initializeTypes(types);
    *moves = initializeMoves(types, outMoveCount);
    *pokemons = initializePokemons(types, *moves, *outMoveCount, outPokemonCount);

    if (*outPokemonCount < MAX_PARTY_SIZE) {
        fprintf(stderr, "Not enough pokemons in file to form a party of %d (found %d)\n", MAX_PARTY_SIZE, *outPokemonCount);
        exit(EXIT_FAILURE);
    }

    player1->name = "Player 1";
    player2->name = "Player 2";

    int chosen1[MAX_PARTY_SIZE] = {0};
    int chosen2[MAX_PARTY_SIZE] = {0};

    for (int i = 0; i < MAX_PARTY_SIZE; i++) {
        int index1, duplicate1;  // duplicate degiskeni ayni pokemonu bir daha secemesin diye index1 sectigi pokemon
        do {
            index1 = rand() % (*outPokemonCount);  // pokemon sayisi ile 0 arasi bir sayi uretir
            duplicate1 = 0;
            for (int j = 0; j < i; j++) {
                if (chosen1[j] == index1) duplicate1 = 1;
            }
        } while (duplicate1);
        chosen1[i] = index1;
        player1->Pokemons[i] = (*pokemons)[index1];

        int index2, duplicate2;
        do {
            index2 = rand() % (*outPokemonCount); //pokemon sayisi kadar random sayi ureticek
            duplicate2 = 0;
            for (int j = 0; j < i; j++) {
                if (chosen2[j] == index2) duplicate2 = 1;
            }
        } while (duplicate2);
        chosen2[i] = index2;
        player2->Pokemons[i] = (*pokemons)[index2];
    }

    player1->currentIndex = 1;
    player2->currentIndex = 1;

    player1->position.x = 0;
    player1->position.y = 4;

    player2->position.x = 9;
    player2->position.y = 4;
}