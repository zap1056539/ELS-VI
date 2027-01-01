// gcc -std=c11 -Wall -Wextra -Werror lab/test_favorites.c -lm -o salida/test_favorites
#define LL_TEST
#define main engine_main
#include "test_engine.c"
#undef main
#include "favorites.h"

int main(void){
    uint64_t second=modelId+1;
    CHECK(favoriteRead(0)==RESPONSE && favoriteRead(modelId)==RESPONSE);
    CHECK(!favoriteSave(0,TRAFFIC) && !favoriteSave(modelId,PRESET_NONE));
    CHECK(!favoriteSave(modelId,-1) && !favoriteSave(modelId,BOOST+1));
    CHECK(simulatedFavorites[0].model==0);
    static const char legacy[]="LeonidaLuces/Perfil/1 FA11000098765432 2\r\n";
    CHECK(sizeof legacy==sizeof simulatedLegacyFavorite);
    strcpy(simulatedLegacyFavorite,legacy);
    CHECK(favoriteRead(modelId)==TRAFFIC && favoriteRead(second)==RESPONSE);
    CHECK(!simulatedFavorites[0].model && !favoriteParse(legacy,sizeof legacy-1,modelId));
    CHECK(!legacyFavoriteParse(legacy,FAV_BYTES,modelId));
    CHECK(favoriteSave(modelId,SCENE) && favoriteRead(modelId)==SCENE);
    CHECK(!strcmp(simulatedFavorites[0].line,"ELSVI/Perfil/1 FA11000098765432 3\r\n"));
    CHECK(!strcmp(simulatedLegacyFavorite,legacy));
    simulatedLegacyFavorite[0]='?';CHECK(!legacyFavoriteRead(modelId));
    CHECK(favoriteRead(second)==RESPONSE && favoriteSave(second,BOOST));
    CHECK(favoriteSave(UINT64_MAX,TRAFFIC) && favoriteRead(UINT64_MAX)==TRAFFIC);
    for(int i=RESPONSE;i<=BOOST;i++){
        CHECK(favoriteSave(modelId,i) && favoriteSave(modelId,i));
        CHECK(favoriteRead(modelId)==i && favoriteRead(second)==BOOST);
        CHECK(favoriteRead(UINT64_MAX)==TRAFFIC);
    }
    char *line=simulatedFavorites[0].line;
    for(size_t i=0;i<FAV_BYTES;i++){
        line[i]='?';
        CHECK(favoriteRead(modelId)==RESPONSE && line[i]=='?'); // Leer no repara ni cambia el archivo.
        CHECK(favoriteSave(modelId,TRAFFIC) && favoriteRead(modelId)==TRAFFIC);
        CHECK(simulatedDamaged[i]=='?'); // El contenido anterior se conserva aparte.
    }
    CHECK(!favoriteParse(line,FAV_BYTES,second) && !favoriteParse(line,FAV_BYTES,0));
    line[FAV_DIGIT]='0';CHECK(favoriteSave(modelId,SCENE) && simulatedDamaged[FAV_DIGIT]=='0');
    line[FAV_DIGIT]='5';CHECK(favoriteSave(modelId,SCENE) && simulatedDamaged[FAV_DIGIT]=='5');
    for(size_t n=0;n<=FAV_BYTES+1;n++)if(n!=FAV_BYTES){
        simulatedFavorites[0].len=n;
        CHECK(favoriteRead(modelId)==RESPONSE && simulatedFavorites[0].len==n);
        CHECK(favoriteSave(modelId,BOOST) && simulatedFavorites[0].len==FAV_BYTES);
    }
    CHECK(favoriteRead(modelId)==BOOST && favoriteRead(second)==BOOST);
    puts("OK. Perfil favorito por modelo, datos inválidos, lecturas sin escritura y simulación en memoria.");
    return 0;
}
