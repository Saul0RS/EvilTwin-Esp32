#include "cofre.h"
#include <Preferences.h>

static Preferences prefs;

static const char* COFRE_NAMESPACE = "cofre";
static const char* CHAVE_TOKEN     = "device_token";

bool cofreIniciar() {
    // false = leitura/escrita (nao somente leitura)
    return prefs.begin(COFRE_NAMESPACE, false);
}

String cofreLerToken() {
    return prefs.getString(CHAVE_TOKEN, "");
}

bool cofreGravarToken(const String& token) {
    return prefs.putString(CHAVE_TOKEN, token) > 0;
}
