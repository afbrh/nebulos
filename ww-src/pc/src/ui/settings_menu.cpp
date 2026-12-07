// In-game settings menu (see pc/include/pc/settings_menu.h).
//
// Dear ImGui comes with Aurora (it starts each ImGui frame in aurora_begin_frame and draws it over
// the picture in aurora_end_frame); this file only builds the window. The values shown are read from
// the three ini files, and a change is written straight back to its file: the key's line is updated
// in place (the player's other lines and comments stay), or added at the end when missing.
// display.ini is then read again by pc_display_reload (which applies it and rewrites the file with
// every key); controls.ini and gameplay.ini are reloaded by their own modules when the file changes
// (pc_controls_poll / pc_gameplay_poll, within a second).
//
// Test runs: WWPC_UI_OPEN=1 opens the menu at start, WWPC_UI_TAB=0..3 picks the tab.
#include "pc/settings_menu.h"
#include "pc/controls.h"
#include "pc/display.h"
#include "pc/snapshots.h"

#include <aurora/imgui.h>

#include <dolphin/vi.h>
#include <imgui.h>
#include <SDL3/SDL_gamepad.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <map>
#include <string>
#include <vector>

namespace {

enum IniId { INI_DISPLAY, INI_CONTROLS, INI_GAMEPLAY, INI_COUNT };
enum Kind { K_SECTION, K_BOOL, K_FLOAT, K_CHOICE, K_KEY };
enum Tab { TAB_DISPLAY, TAB_EFFECTS, TAB_CONTROLS, TAB_GAME, TAB_COUNT };

const char* const kTabNames[TAB_COUNT] = {"Affichage", "Effets HD", "Commandes", "Jeu"};
const char* const kIniNames[INI_COUNT] = {"display.ini", "controls.ini", "gameplay.ini"};

struct Choice {
    const char* value;
    const char* label;
};

struct Item {
    int tab = 0;
    Kind kind = K_SECTION;
    IniId ini = INI_DISPLAY;
    const char* key = "";    // as written in the file (lower case)
    const char* label = "";
    const char* desc = nullptr;
    const char* def = "0";   // the module's default, when the file doesn't have the key
    float min = 0.0f, max = 1.0f;
    const char* fmt = "%.2f";  // slider display
    int decimals = 2;          // written value
    std::vector<Choice> choices;
    const char* parent = nullptr;  // a K_BOOL key of the same file that must be on
    bool restart = false;          // applies at the next start
};

std::vector<Item> g_items;

Item& add(int tab, Kind kind, IniId ini, const char* key, const char* label, const char* desc, const char* def) {
    Item it;
    it.tab = tab;
    it.kind = kind;
    it.ini = ini;
    it.key = key;
    it.label = label;
    it.desc = desc;
    it.def = def;
    g_items.push_back(it);
    return g_items.back();
}

void section(int tab, const char* title) {
    add(tab, K_SECTION, INI_DISPLAY, "", title, nullptr, "");
}

Item& add_bool(int tab, IniId ini, const char* key, const char* label, const char* desc, bool def) {
    return add(tab, K_BOOL, ini, key, label, desc, def ? "1" : "0");
}

Item& add_float(int tab, IniId ini, const char* key, const char* label, const char* desc, const char* def,
                float min, float max, const char* fmt = "%.2f", int decimals = 2) {
    Item& it = add(tab, K_FLOAT, ini, key, label, desc, def);
    it.min = min;
    it.max = max;
    it.fmt = fmt;
    it.decimals = decimals;
    return it;
}

Item& add_choice(int tab, IniId ini, const char* key, const char* label, const char* desc, const char* def,
                 std::vector<Choice> choices) {
    Item& it = add(tab, K_CHOICE, ini, key, label, desc, def);
    it.choices = std::move(choices);
    return it;
}

// A keyboard/mouse input of controls.ini (key_*): its default comes from keyboard_mouse.cpp.
Item& add_key(const char* key, const char* label) {
    Item& it = add(TAB_CONTROLS, K_KEY, INI_CONTROLS, key, label, nullptr, "");
    it.parent = "keyboard";
    return it;
}

// The defaults below are the ones of display.cpp, controls.cpp, keyboard_mouse.cpp and gameplay.cpp.
void build_items() {
    const std::vector<Choice> quality = {{"0", "Basse"}, {"1", "Moyenne"}, {"2", "Haute"}, {"3", "Ultra"}};

    // ---- Affichage ----
    section(TAB_DISPLAY, "Fenêtre");
    add_bool(TAB_DISPLAY, INI_DISPLAY, "fullscreen", "Plein écran",
             "Le jeu occupe tout l'écran. Raccourcis : F11 ou Alt+Entrée, Échap pour en sortir.", false);
    add_bool(TAB_DISPLAY, INI_DISPLAY, "vsync", "Synchronisation verticale",
             "Évite les déchirures de l'image en suivant la fréquence de l'écran.", true);
    add_bool(TAB_DISPLAY, INI_DISPLAY, "widescreen", "Écran large (16:9)",
             "Utilise toute la largeur des écrans larges. Désactivé : image 4:3 d'origine avec des bandes noires.",
             true);
    add_bool(TAB_DISPLAY, INI_DISPLAY, "skip_logos", "Passer les logos au démarrage",
             "Arrive directement sur l'écran titre (sans les logos Nintendo et Dolby).", true);
    section(TAB_DISPLAY, "Qualité de l'image");
    add_choice(TAB_DISPLAY, INI_DISPLAY, "msaa", "Anticrénelage (MSAA)",
               "Lisse les bords des objets. Plus d'échantillons = plus beau mais plus lourd.", "4",
               {{"1", "Désactivé"}, {"2", "2x"}, {"4", "4x"}, {"8", "8x"}})
        .restart = true;
    add_bool(TAB_DISPLAY, INI_DISPLAY, "alpha_to_coverage", "Lissage du feuillage",
             "Lisse aussi les bords des textures découpées (feuillage, écume, grillages) avec le MSAA.", true)
        .restart = true;
    add_choice(TAB_DISPLAY, INI_DISPLAY, "anisotropy", "Filtrage anisotrope",
               "Garde les textures nettes quand on les regarde de biais (sol, murs au loin).", "16",
               {{"1", "Désactivé"}, {"2", "2x"}, {"4", "4x"}, {"8", "8x"}, {"16", "16x"}})
        .restart = true;
    add_bool(TAB_DISPLAY, INI_DISPLAY, "texture_mipmaps", "Textures lointaines adoucies",
             "Évite le scintillement des textures au loin (écume, sol).", true)
        .restart = true;
    add_choice(TAB_DISPLAY, INI_DISPLAY, "render_scale", "Résolution de rendu (suréchantillonnage)",
               "Calcule l'image en plus haute résolution puis la réduit : contours plus fins, mais beaucoup plus "
               "lourd (2x = 4 fois plus de pixels).",
               "1.00", {{"1.00", "100 % (normal)"}, {"1.25", "125 %"}, {"1.50", "150 %"}, {"1.75", "175 %"}, {"2.00", "200 %"}});

    // ---- Effets HD ----
    section(TAB_EFFECTS, "Lumière et ombres");
    add_bool(TAB_EFFECTS, INI_DISPLAY, "ambient_occlusion", "Occlusion ambiante",
             "Assombrit doucement les coins et les endroits où les objets se touchent.", true);
    add_float(TAB_EFFECTS, INI_DISPLAY, "ao_intensity", "Intensité", nullptr, "0.6", 0.0f, 1.0f).parent =
        "ambient_occlusion";
    add_float(TAB_EFFECTS, INI_DISPLAY, "ao_radius", "Rayon", "Distance sur laquelle l'ombrage s'étend.", "100",
              20.0f, 400.0f, "%.0f", 0)
        .parent = "ambient_occlusion";
    add_choice(TAB_EFFECTS, INI_DISPLAY, "ao_quality", "Qualité", nullptr, "2", quality).parent =
        "ambient_occlusion";
    add_bool(TAB_EFFECTS, INI_DISPLAY, "dynamic_shadows", "Ombres dynamiques",
             "Ombres en temps réel du soleil et de la lune, en plus des ombres du jeu.", true);
    add_choice(TAB_EFFECTS, INI_DISPLAY, "shadow_quality", "Qualité", "Netteté des ombres.", "2", quality).parent =
        "dynamic_shadows";
    add_float(TAB_EFFECTS, INI_DISPLAY, "shadow_strength", "Force", "Noirceur des ombres.", "0.4", 0.0f, 1.0f)
        .parent = "dynamic_shadows";
    add_bool(TAB_EFFECTS, INI_DISPLAY, "contact_shadows", "Ombres de contact",
             "Petites ombres là où les objets touchent le sol.", false)
        .parent = "dynamic_shadows";
    add_bool(TAB_EFFECTS, INI_DISPLAY, "shadows_indoors", "Ombres en intérieur",
             "Aussi dans les maisons et les donjons (depuis la lumière de la pièce).", false)
        .parent = "dynamic_shadows";
    add_bool(TAB_EFFECTS, INI_DISPLAY, "game_shadows", "Garder les ombres d'origine",
             "Garde les ombres rondes des personnages sous les ombres dynamiques.", false)
        .parent = "dynamic_shadows";
    add_bool(TAB_EFFECTS, INI_DISPLAY, "sun_rays", "Rayons de soleil",
             "Rais de lumière du soleil à travers les nuages, les arbres et les bâtiments.", true);
    add_float(TAB_EFFECTS, INI_DISPLAY, "sun_rays_intensity", "Intensité", nullptr, "1.0", 0.0f, 2.0f).parent =
        "sun_rays";
    add_bool(TAB_EFFECTS, INI_DISPLAY, "light_halos", "Halos de lumière",
             "Halos lumineux autour des torches, des lampes et des feux.", true);
    add_float(TAB_EFFECTS, INI_DISPLAY, "light_halos_intensity", "Intensité", nullptr, "1.0", 0.0f, 2.0f).parent =
        "light_halos";
    add_bool(TAB_EFFECTS, INI_DISPLAY, "dynamic_lights", "Éclairage des torches",
             "Les torches, lampes et feux éclairent les murs et le sol autour d'eux, avec des ombres.", true);
    add_float(TAB_EFFECTS, INI_DISPLAY, "dynamic_lights_intensity", "Intensité", nullptr, "1.0", 0.0f, 2.0f).parent =
        "dynamic_lights";
    add_bool(TAB_EFFECTS, INI_DISPLAY, "indirect_light", "Lumière indirecte",
             "La lumière rebondit sur les surfaces : un tapis rouge teinte les murs, un sol éclairé adoucit "
             "les recoins.",
             true);
    add_float(TAB_EFFECTS, INI_DISPLAY, "indirect_light_intensity", "Intensité", nullptr, "0.6", 0.0f, 2.0f).parent =
        "indirect_light";
    add_bool(TAB_EFFECTS, INI_DISPLAY, "water_reflections", "Reflets sur l'eau",
             "La mer, les bassins et les flaques reflètent le ciel, les îles, les bateaux et le décor.", true);
    add_float(TAB_EFFECTS, INI_DISPLAY, "water_reflections_strength", "Force", nullptr, "0.4", 0.0f, 1.0f).parent =
        "water_reflections";
    add_bool(TAB_EFFECTS, INI_DISPLAY, "sand_detail", "Détail du sable",
             "De près, le sable montre des rides de vent et un grain fin au lieu d'une texture floue.", true);
    add_float(TAB_EFFECTS, INI_DISPLAY, "sand_detail_strength", "Force", nullptr, "1.0", 0.0f, 2.0f).parent =
        "sand_detail";
    add_bool(TAB_EFFECTS, INI_DISPLAY, "shore_foam", "Écume du rivage",
             "De l'écume blanche borde les plages et les rochers, et des vagues d'écume arrivent vers la côte.",
             true);
    add_bool(TAB_EFFECTS, INI_DISPLAY, "rock_detail", "Détail des falaises",
             "De près, les falaises et les rochers montrent un grain minéral et de fines fissures.", true);
    add_float(TAB_EFFECTS, INI_DISPLAY, "particle_density", "Densité des particules",
              "Lucioles, neige, pluie et brume autour du joueur : 1 = comme l'original, 2 = deux fois plus.",
              "2.0", 1.0f, 3.0f);
    add_float(TAB_EFFECTS, INI_DISPLAY, "effects_density", "Densité des effets",
              "Feu, fumée, éclaboussures, poussière et étincelles : 1 = comme l'original, 2 = deux fois plus.",
              "2.0", 1.0f, 3.0f);
    add_bool(TAB_EFFECTS, INI_DISPLAY, "arrow_effects", "Effets des flèches",
             "Flèches de feu et de glace : petite flamme nette en visée (sans voile orange), traînée plus "
             "fournie, éclair de lumière et braises ou givre qui restent à l'impact.",
             true);
    add_bool(TAB_EFFECTS, INI_DISPLAY, "spin_effects", "Effets de l'attaque tourbillon",
             "L'épée s'illumine pendant la charge, puis éclair de lumière, gerbes d'étincelles et traînée plus "
             "large à l'attaque tourbillon et à l'attaque cyclone.",
             true);
    section(TAB_EFFECTS, "Profondeur");
    add_bool(TAB_EFFECTS, INI_DISPLAY, "depth_of_field", "Profondeur de champ",
             "Comme dans Wind Waker HD : le décor lointain devient doux, Link et les alentours restent nets. "
             "Désactivée en visée, en vue subjective et à la longue-vue.",
             true);
    add_float(TAB_EFFECTS, INI_DISPLAY, "dof_strength", "Intensité", "Douceur du flou au loin.", "1.0", 0.0f, 2.0f)
        .parent = "depth_of_field";
    add_bool(TAB_EFFECTS, INI_DISPLAY, "distance_haze", "Brume lointaine",
             "Les îles à l'horizon se fondent doucement dans la couleur du ciel (perspective atmosphérique).", true);
    add_float(TAB_EFFECTS, INI_DISPLAY, "haze_strength", "Intensité", nullptr, "1.0", 0.0f, 2.0f).parent =
        "distance_haze";
    add_bool(TAB_EFFECTS, INI_DISPLAY, "sea_glint", "Reflets du soleil sur la mer",
             "Scintillements et traînée lumineuse sur l'océan vers le soleil, comme dans Wind Waker HD.", true);
    section(TAB_EFFECTS, "Couleurs");
    add_bool(TAB_EFFECTS, INI_DISPLAY, "bloom", "Bloom",
             "Lueur douce autour des zones lumineuses (soleil, ciel, reflets).", true);
    add_float(TAB_EFFECTS, INI_DISPLAY, "bloom_intensity", "Intensité", nullptr, "0.25", 0.0f, 1.0f).parent =
        "bloom";
    add_float(TAB_EFFECTS, INI_DISPLAY, "bloom_threshold", "Seuil",
              "Luminosité à partir de laquelle la lueur apparaît (plus bas = plus de lueur).", "0.8", 0.0f, 0.95f)
        .parent = "bloom";
    add_bool(TAB_EFFECTS, INI_DISPLAY, "color_grading", "Étalonnage des couleurs",
             "Couleurs plus vives et léger contraste.", true);
    add_float(TAB_EFFECTS, INI_DISPLAY, "vibrance", "Vibrance", "Ravive les couleurs ternes.", "0.15", -0.5f, 1.0f)
        .parent = "color_grading";
    add_float(TAB_EFFECTS, INI_DISPLAY, "contrast", "Contraste", nullptr, "0.1", -0.5f, 1.0f).parent =
        "color_grading";
    section(TAB_EFFECTS, "Netteté");
    add_bool(TAB_EFFECTS, INI_DISPLAY, "fxaa", "FXAA",
             "Lissage supplémentaire des contours (feuillage, cheveux), en plus du MSAA.", true);
    add_bool(TAB_EFFECTS, INI_DISPLAY, "sharpen", "Netteté renforcée", "Rend l'image un peu plus nette.", true);
    add_float(TAB_EFFECTS, INI_DISPLAY, "sharpness", "Force", nullptr, "0.35", 0.0f, 1.0f).parent = "sharpen";

    // ---- Commandes ----
    section(TAB_CONTROLS, "Manette");
    add_bool(TAB_CONTROLS, INI_CONTROLS, "invert_camera_x", "Inverser la caméra (horizontal)",
             "Le stick droit tourne la caméra dans l'autre sens.", false);
    add_bool(TAB_CONTROLS, INI_CONTROLS, "invert_camera_y", "Inverser la caméra (vertical)",
             "Le stick droit monte et descend la caméra dans l'autre sens.", false);
    add_bool(TAB_CONTROLS, INI_CONTROLS, "invert_aim_y", "Visée : pousser vers le haut regarde en haut",
             "En vue subjective (arc, grappin, longue-vue...). Décoché : comme sur GameCube (pousser vers le "
             "haut regarde en bas).",
             true);
    add_choice(TAB_CONTROLS, INI_CONTROLS, "button_icons", "Icônes des boutons",
               "Les boutons affichés à l'écran.", "xbox", {{"xbox", "Xbox"}, {"gamecube", "GameCube"}});
    add_choice(TAB_CONTROLS, INI_CONTROLS, "layout", "Disposition des boutons",
               "Par nom : B Xbox = B GameCube (épée). Par position : le bouton de gauche = B, comme sur la "
               "manette GameCube.",
               "name", {{"name", "Par nom (Xbox)"}, {"position", "Par position (GameCube)"}});
    section(TAB_CONTROLS, "Clavier et souris");
    add_bool(TAB_CONTROLS, INI_CONTROLS, "keyboard", "Jouer au clavier et à la souris",
             "En même temps que la manette. Les touches se changent plus bas, dans « Touches du clavier ».",
             true);
    add_bool(TAB_CONTROLS, INI_CONTROLS, "mouse_camera", "Caméra à la souris",
             "Cliquer dans la fenêtre capture la souris, Échap la libère.", true)
        .parent = "keyboard";
    add_float(TAB_CONTROLS, INI_CONTROLS, "mouse_sensitivity", "Sensibilité de la caméra", nullptr, "1.0", 0.1f,
              5.0f)
        .parent = "keyboard";
    add_bool(TAB_CONTROLS, INI_CONTROLS, "mouse_aim", "Visée à la souris",
             "En visant (arc, grappin, longue-vue...), la souris déplace le viseur.", true)
        .parent = "keyboard";
    add_float(TAB_CONTROLS, INI_CONTROLS, "mouse_aim_sensitivity", "Sensibilité de la visée", nullptr, "1.0", 0.1f,
              5.0f)
        .parent = "keyboard";
    add_bool(TAB_CONTROLS, INI_CONTROLS, "invert_mouse_y", "Inverser la souris (vertical)",
             "Monter la souris fait regarder vers le bas.", false)
        .parent = "keyboard";
    add_bool(TAB_CONTROLS, INI_CONTROLS, "click_fires", "Le clic gauche tire",
             "En visant, le clic gauche utilise l'objet visé (au lieu de B).", true)
        .parent = "keyboard";
    add_bool(TAB_CONTROLS, INI_CONTROLS, "key_prompts", "Afficher les touches à l'écran",
             "Quand on joue au clavier, les boutons à l'écran et dans les textes montrent les touches ; ils "
             "redeviennent ceux de la manette dès qu'on s'en sert.",
             true)
        .parent = "keyboard";
    section(TAB_CONTROLS, "Touches du clavier");
    add_key("key_stick_up", "Avancer");
    add_key("key_stick_down", "Reculer");
    add_key("key_stick_left", "Aller à gauche");
    add_key("key_stick_right", "Aller à droite");
    add_key("key_walk", "Marcher lentement (maintenir)");
    add_key("key_a", "Action (A) : parler, rouler, ouvrir, sauter");
    add_key("key_b", "Épée (B)");
    add_key("key_x", "Objet X");
    add_key("key_y", "Objet Y");
    add_key("key_z", "Objet Z");
    add_key("key_l", "Viser / cibler (L)");
    add_key("key_r", "Bouclier, s'accroupir, saisir (R)");
    add_key("key_start", "Menu des objets (Start)");
    add_key("key_dpad_up", "Croix : haut");
    add_key("key_dpad_down", "Croix : bas");
    add_key("key_dpad_left", "Croix : gauche");
    add_key("key_dpad_right", "Croix : droite");
    add_key("key_cstick_up", "Caméra : haut (vue subjective)");
    add_key("key_cstick_down", "Caméra : bas");
    add_key("key_cstick_left", "Caméra : gauche");
    add_key("key_cstick_right", "Caméra : droite");
    section(TAB_CONTROLS, "Gyroscope");
    add_bool(TAB_CONTROLS, INI_CONTROLS, "gyro_aim", "Visée au gyroscope",
             "Manettes avec gyroscope (DualSense, DualShock 4, Switch Pro) : incliner la manette déplace le "
             "viseur.",
             false);
    add_float(TAB_CONTROLS, INI_CONTROLS, "gyro_sensitivity", "Sensibilité", nullptr, "1.0", 0.1f, 5.0f).parent =
        "gyro_aim";

    // ---- Jeu ----
    section(TAB_GAME, "Navigation");
    add_bool(TAB_GAME, INI_GAMEPLAY, "swift_sail", "Voile rapide",
             "Comme dans Wind Waker HD : voile hissée, le vent souffle toujours dans la direction du bateau, "
             "qui va plus vite.",
             true);
    add_float(TAB_GAME, INI_GAMEPLAY, "swift_sail_speed", "Vitesse", "Multiple de la vitesse normale (HD : 2).",
              "2.0", 1.0f, 3.0f, "x %.1f", 1)
        .parent = "swift_sail";
    section(TAB_GAME, "Confort");
    add_choice(TAB_GAME, INI_GAMEPLAY, "fast_text", "Vitesse du texte",
               "Les dialogues attendent toujours que vous appuyiez sur A.", "1",
               {{"0", "Normale (d'origine)"}, {"1", "Rapide"}, {"2", "Instantanée"}});
    add_bool(TAB_GAME, INI_GAMEPLAY, "rumble", "Vibrations",
             "Vibrations de la manette (il faut aussi Vibreur : Oui dans les options du jeu).", true);
    add_float(TAB_GAME, INI_GAMEPLAY, "rumble_strength", "Force des vibrations", nullptr, "100", 10.0f, 100.0f,
              "%.0f %%", 0)
        .parent = "rumble";
    add_bool(TAB_GAME, INI_GAMEPLAY, "autosave", "Sauvegarde automatique",
             "En passant une porte ou en arrivant sur une île, un instantané automatique (menu Select). "
             "Après un Game Over, on peut reprendre à cette dernière porte. La carte mémoire n'est pas touchée.",
             true);
    add_float(TAB_GAME, INI_GAMEPLAY, "autosave_interval", "Intervalle minimum",
              "Temps de jeu minimum entre deux sauvegardes automatiques.", "5", 1.0f, 30.0f, "%.0f min", 0)
        .parent = "autosave";
}

// ---- ini files ----

std::string g_paths[INI_COUNT];
std::map<std::string, std::string> g_values[INI_COUNT];       // KEY (upper case) -> value as written
std::map<std::string, std::string> g_pending[INI_COUNT];      // changes not written yet
double g_lastWrite[INI_COUNT] = {};
std::map<std::string, std::string> g_startValues;             // "ini:KEY" at start (restart items)

std::string trim(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && std::isspace((unsigned char)s[b])) b++;
    while (e > b && std::isspace((unsigned char)s[e - 1])) e--;
    return s.substr(b, e - b);
}

std::string upper(std::string s) {
    for (char& c : s) c = (char)std::toupper((unsigned char)c);
    return s;
}

std::string lower(std::string s) {
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

double now_seconds() {
    return (double)SDL_GetTicksNS() * 1e-9;
}

const std::string& ini_path(IniId id) {
    if (id == INI_DISPLAY) {
        g_paths[INI_DISPLAY] = pc_display_ini_path();
    }
    return g_paths[id];
}

bool read_file(const std::string& path, std::string* out) {
    out->clear();
    FILE* f = std::fopen(path.c_str(), "rb");
    if (f == nullptr) {
        return false;
    }
    char buf[4096];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) {
        out->append(buf, n);
    }
    std::fclose(f);
    return true;
}

void load_values(IniId id) {
    g_values[id].clear();
    std::string text;
    if (ini_path(id).empty() || !read_file(ini_path(id), &text)) {
        return;
    }
    size_t pos = 0;
    while (pos < text.size()) {
        size_t end = text.find('\n', pos);
        if (end == std::string::npos) end = text.size();
        const std::string line = trim(text.substr(pos, end - pos));
        pos = end + 1;
        if (line.empty() || line[0] == ';' || line[0] == '#') continue;
        const size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        g_values[id][upper(trim(line.substr(0, eq)))] = trim(line.substr(eq + 1));  // (the last one wins)
    }
}

// Sets `key = value` lines in the file: each existing line of the key is updated in place (its
// indentation and spelling kept), a missing key is added at the end. Everything else is untouched.
bool update_file(const std::string& path, const std::map<std::string, std::string>& changes) {
    std::string text;
    const bool existed = read_file(path, &text);
#ifdef _WIN32
    bool crlf = !existed || text.find("\r\n") != std::string::npos;
#else
    bool crlf = text.find("\r\n") != std::string::npos;
#endif
    std::vector<std::string> lines;
    size_t pos = 0;
    while (pos < text.size()) {
        size_t end = text.find('\n', pos);
        if (end == std::string::npos) end = text.size();
        lines.push_back(text.substr(pos, end - pos));
        pos = end + 1;
    }
    for (const auto& [key, value] : changes) {
        bool found = false;
        for (std::string& raw : lines) {
            const bool cr = !raw.empty() && raw.back() == '\r';
            const std::string body = cr ? raw.substr(0, raw.size() - 1) : raw;
            const std::string t = trim(body);
            if (t.empty() || t[0] == ';' || t[0] == '#') continue;
            const size_t eq = t.find('=');
            if (eq == std::string::npos || upper(trim(t.substr(0, eq))) != key) continue;
            const size_t indent = body.find_first_not_of(" \t");
            raw = body.substr(0, indent == std::string::npos ? 0 : indent) + trim(t.substr(0, eq)) + " = " + value +
                  (cr ? "\r" : "");
            found = true;
        }
        if (!found) {
            lines.push_back(lower(key) + " = " + value + (crlf ? "\r" : ""));
        }
    }
    std::string out;
    for (const std::string& l : lines) {
        out += l;
        out += '\n';
    }
    FILE* f = std::fopen(path.c_str(), "wb");
    if (f == nullptr) {
        std::fprintf(stderr, "[pc] settings menu: can't write %s\n", path.c_str());
        return false;
    }
    std::fwrite(out.data(), 1, out.size(), f);
    std::fclose(f);
    return true;
}

// Writes the pending changes of each file (at most every 150 ms while a slider is dragged).
void flush(bool force) {
    const double t = now_seconds();
    for (int i = 0; i < INI_COUNT; i++) {
        if (g_pending[i].empty() || (!force && t - g_lastWrite[i] < 0.15)) continue;
        const IniId id = (IniId)i;
        if (!ini_path(id).empty() && update_file(ini_path(id), g_pending[i])) {
            if (id == INI_DISPLAY) {
                pc_display_reload();  // applies it now, and rewrites the file with every key
            }
            // (controls.ini and gameplay.ini: their modules reload the file when it changes.)
        }
        g_pending[i].clear();
        g_lastWrite[i] = t;
    }
}

// ---- values ----

std::string default_of(const Item& it) {
    return it.kind == K_KEY ? pc_kbm_default_keys(it.key) : std::string(it.def);
}

std::string value_of(const Item& it) {
    const auto& m = g_values[it.ini];
    const auto found = m.find(upper(it.key));
    return found != m.end() ? found->second : default_of(it);
}

bool as_bool(const std::string& v) {
    const std::string u = upper(v);
    return u == "1" || u == "YES" || u == "ON" || u == "TRUE";
}

bool same_value(const std::string& a, const std::string& b) {
    if (upper(trim(a)) == upper(trim(b))) return true;
    char* ea;
    char* eb;
    const double x = std::strtod(a.c_str(), &ea), y = std::strtod(b.c_str(), &eb);
    return ea != a.c_str() && eb != b.c_str() && *ea == '\0' && *eb == '\0' && x == y;
}

void set_value(const Item& it, const std::string& v) {
    const std::string key = upper(it.key);
    g_values[it.ini][key] = v;
    g_pending[it.ini][key] = v;
}

const Item* find_item(IniId ini, const char* key) {
    for (const Item& it : g_items) {
        if (it.kind != K_SECTION && it.ini == ini && std::strcmp(it.key, key) == 0) return &it;
    }
    return nullptr;
}

bool parent_on(const Item& it) {
    if (it.parent == nullptr) return true;
    const Item* p = find_item(it.ini, it.parent);
    return p == nullptr || as_bool(value_of(*p));
}

void reload_all() {
    for (int i = 0; i < INI_COUNT; i++) {
        if (g_pending[i].empty()) load_values((IniId)i);
    }
}

// ---- state ----

bool g_initialized = false;
bool g_open = false;
bool g_focusNext = false;
int g_tab = TAB_DISPLAY;
bool g_selectTab = false;
bool g_guard = false;       // closed, but buttons/keys still held: input still blocked
double g_guardUntil = 0.0;
bool g_comboHeld = false;   // Back + Start currently held
double g_comboStart = 0.0;
bool g_comboFired = false;
bool g_backHeld = false;
bool g_armed = false;       // gamepad: B/Start/Back released since the menu opened
bool g_prevB = false, g_prevStart = false;
float g_scale = 0.0f;
ImGuiStyle g_baseStyle;
bool g_styled = false;
ImFont* g_titleFont = nullptr;
constexpr float kFontPixels = 36.0f;  // the atlas size; drawn smaller with FontGlobalScale
int g_refreshFrames = 0;

// Key capture: a K_KEY row's button was pressed, the next key or mouse button goes to that slot.
const Item* g_capItem = nullptr;
int g_capSlot = 0;    // where the key goes in the row's list
int g_capButton = 0;  // the button that was pressed (shows "...")
double g_capStart = 0.0;
bool g_capOpenPopup = false;
double g_capDoneAt = 0.0;  // (Space / Return just assigned must not press the row's button again)

std::vector<std::string> split_keys(const std::string& v) {
    std::vector<std::string> out;
    size_t pos = 0;
    while (pos <= v.size()) {
        size_t comma = v.find(',', pos);
        if (comma == std::string::npos) comma = v.size();
        const std::string k = trim(v.substr(pos, comma - pos));
        pos = comma + 1;
        if (!k.empty() && upper(k) != "NONE") out.push_back(k);
    }
    return out;
}

std::string join_keys(const std::vector<std::string>& keys) {
    std::string out;
    for (const std::string& k : keys) {
        out += (out.empty() ? "" : ", ") + k;
    }
    return out.empty() ? "NONE" : out;
}

// How a controls.ini key name is shown: French names for the usual special keys.
std::string key_label(const std::string& name) {
    static const struct {
        const char* name;
        const char* label;
    } kLabels[] = {
        {"SPACE", "Espace"},           {"RETURN", "Entrée"},           {"BACKSPACE", "Retour arrière"},
        {"LEFT SHIFT", "Maj gauche"},  {"RIGHT SHIFT", "Maj droite"},  {"LEFT CTRL", "Ctrl gauche"},
        {"RIGHT CTRL", "Ctrl droite"}, {"LEFT ALT", "Alt"},            {"RIGHT ALT", "Alt Gr"},
        {"CAPSLOCK", "Verr. maj"},     {"DELETE", "Suppr"},            {"INSERT", "Inser"},
        {"UP", "Flèche haut"},         {"DOWN", "Flèche bas"},         {"LEFT", "Flèche gauche"},
        {"RIGHT", "Flèche droite"},    {"PAGEUP", "Page préc."},       {"PAGEDOWN", "Page suiv."},
        {"MOUSE_LEFT", "Clic gauche"}, {"MOUSE_RIGHT", "Clic droit"},  {"MOUSE_MIDDLE", "Clic molette"},
        {"MOUSE_X1", "Souris 4"},      {"MOUSE_X2", "Souris 5"},
    };
    const std::string up = upper(name);
    for (const auto& l : kLabels) {
        if (up == l.name) return l.label;
    }
    if (up.rfind("KEYPAD ", 0) == 0) return "Pavé num. " + name.substr(7);
    return name;
}

// Puts `name` in slot `slot` of the row (an empty name clears the slot) and takes it off every
// other key row, so one key never does two things.
void assign_key(const Item& it, int slot, const std::string& name) {
    if (!name.empty()) {
        for (const Item& other : g_items) {
            if (other.kind != K_KEY || &other == &it) continue;
            std::vector<std::string> keys = split_keys(value_of(other));
            const size_t before = keys.size();
            keys.erase(std::remove_if(keys.begin(), keys.end(),
                                      [&](const std::string& k) { return upper(k) == upper(name); }),
                       keys.end());
            if (keys.size() != before) set_value(other, join_keys(keys));
        }
    }
    std::vector<std::string> keys = split_keys(value_of(it));
    if (slot >= (int)keys.size()) {
        keys.push_back(name);
        slot = (int)keys.size() - 1;
    } else {
        keys[slot] = name;
    }
    for (int i = 0; i < (int)keys.size(); i++) {
        if (i != slot && upper(keys[i]) == upper(name)) keys[i].clear();
    }
    keys.erase(std::remove_if(keys.begin(), keys.end(), [](const std::string& k) { return k.empty(); }), keys.end());
    set_value(it, join_keys(keys));
}

void end_capture() {
    g_capItem = nullptr;
    g_capDoneAt = now_seconds();
}

void set_imgui_inputs(bool open) {
    if (ImGui::GetCurrentContext() == nullptr) return;
    ImGuiIO& io = ImGui::GetIO();
    if (open) {
        io.ConfigFlags &= ~(ImGuiConfigFlags_NoMouse | ImGuiConfigFlags_NoMouseCursorChange);
    } else {
        // Closed: ImGui leaves the mouse and the cursor (relative mouse mode) alone.
        io.ConfigFlags |= ImGuiConfigFlags_NoMouse | ImGuiConfigFlags_NoMouseCursorChange;
    }
}

void open_menu() {
    if (g_open) return;
    g_open = true;
    g_focusNext = true;
    g_armed = false;
    g_guard = false;
    reload_all();
    set_imgui_inputs(true);
}

void close_menu() {
    if (!g_open) return;
    g_open = false;
    g_capItem = nullptr;
    flush(true);
    g_guard = true;
    g_guardUntil = now_seconds() + 3.0;
    set_imgui_inputs(false);
}

void toggle_menu() {
    if (g_open) {
        close_menu();
    } else {
        open_menu();
    }
}

bool any_popup_open() {
    return ImGui::GetCurrentContext() != nullptr &&
           ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
}

// Buttons of every connected gamepad, OR-ed.
void read_gamepads(bool* back, bool* start, bool* east, bool* anyButton, bool* triggers) {
    *back = *start = *east = *anyButton = *triggers = false;
    int count = 0;
    SDL_JoystickID* ids = SDL_GetGamepads(&count);
    if (ids == nullptr) return;
    for (int i = 0; i < count; i++) {
        SDL_Gamepad* pad = SDL_GetGamepadFromID(ids[i]);
        if (pad == nullptr) continue;
        *back |= SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_BACK);
        *start |= SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_START);
        *east |= SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_EAST);
        for (int b = 0; b < SDL_GAMEPAD_BUTTON_COUNT; b++) {
            *anyButton |= SDL_GetGamepadButton(pad, (SDL_GamepadButton)b);
        }
        *triggers |= SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 8000 ||
                     SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 8000;
    }
    SDL_free(ids);
}

bool anything_held() {
    int numKeys = 0;
    const bool* keys = SDL_GetKeyboardState(&numKeys);
    for (int i = 0; keys != nullptr && i < numKeys; i++) {
        if (keys[i]) return true;
    }
    if (SDL_GetMouseState(nullptr, nullptr) != 0) return true;
    bool back, start, east, anyButton, triggers;
    read_gamepads(&back, &start, &east, &anyButton, &triggers);
    return anyButton || triggers;
}

// ---- drawing ----

ImVec4 rgb(int r, int g, int b, float a = 1.0f) {
    return ImVec4(r / 255.0f, g / 255.0f, b / 255.0f, a);
}

void apply_style() {
    ImGui::StyleColorsDark();
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding = 10.0f;
    s.ChildRounding = 6.0f;
    s.FrameRounding = 6.0f;
    s.PopupRounding = 6.0f;
    s.GrabRounding = 6.0f;
    s.TabRounding = 6.0f;
    s.WindowPadding = ImVec2(18, 14);
    s.FramePadding = ImVec2(10, 6);
    s.ItemSpacing = ImVec2(10, 8);
    s.CellPadding = ImVec2(8, 6);
    s.GrabMinSize = 14.0f;
    s.WindowBorderSize = 1.0f;
    s.WindowTitleAlign = ImVec2(0.5f, 0.5f);
    ImVec4* c = s.Colors;
    c[ImGuiCol_WindowBg] = rgb(14, 30, 48, 0.96f);
    c[ImGuiCol_ChildBg] = rgb(0, 0, 0, 0.0f);
    c[ImGuiCol_PopupBg] = rgb(18, 38, 60, 0.98f);
    c[ImGuiCol_Border] = rgb(90, 160, 200, 0.45f);
    c[ImGuiCol_TitleBg] = rgb(20, 60, 96);
    c[ImGuiCol_TitleBgActive] = rgb(24, 78, 122);
    c[ImGuiCol_FrameBg] = rgb(30, 62, 92);
    c[ImGuiCol_FrameBgHovered] = rgb(40, 86, 124);
    c[ImGuiCol_FrameBgActive] = rgb(48, 104, 148);
    c[ImGuiCol_CheckMark] = rgb(250, 214, 90);
    c[ImGuiCol_SliderGrab] = rgb(250, 214, 90);
    c[ImGuiCol_SliderGrabActive] = rgb(255, 232, 140);
    c[ImGuiCol_Button] = rgb(32, 92, 140);
    c[ImGuiCol_ButtonHovered] = rgb(44, 116, 172);
    c[ImGuiCol_ButtonActive] = rgb(56, 136, 196);
    c[ImGuiCol_Header] = rgb(32, 92, 140);
    c[ImGuiCol_HeaderHovered] = rgb(44, 116, 172);
    c[ImGuiCol_HeaderActive] = rgb(56, 136, 196);
    c[ImGuiCol_Tab] = rgb(22, 56, 88);
    c[ImGuiCol_TabHovered] = rgb(44, 116, 172);
    c[ImGuiCol_TabSelected] = rgb(36, 104, 158);
    c[ImGuiCol_TabSelectedOverline] = rgb(250, 214, 90);
    c[ImGuiCol_Separator] = rgb(90, 160, 200, 0.35f);
    c[ImGuiCol_Text] = rgb(240, 244, 248);
    c[ImGuiCol_TextDisabled] = rgb(150, 172, 190);
    c[ImGuiCol_NavCursor] = rgb(250, 214, 90);
    c[ImGuiCol_ModalWindowDimBg] = rgb(0, 0, 0, 0.45f);
    g_baseStyle = s;
    g_styled = true;
}

void update_scale() {
    const ImGuiIO& io = ImGui::GetIO();
    const float s = std::clamp(io.DisplaySize.y / 900.0f, 0.6f, 3.0f);
    if (std::fabs(s - g_scale) < 0.01f) return;
    g_scale = s;
    ImGuiStyle& style = ImGui::GetStyle();
    style = g_baseStyle;
    style.ScaleAllSizes(s);
    ImGui::GetIO().FontGlobalScale = (20.0f * s) / kFontPixels;
}

std::string format_value(const Item& it, float v) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.*f", it.decimals, v);
    return buf;
}

bool restart_changed(const Item& it) {
    const auto found = g_startValues.find(std::to_string(it.ini) + ":" + upper(it.key));
    return found != g_startValues.end() && !same_value(found->second, value_of(it));
}

void draw_row(const Item& it) {
    const float s = g_scale;
    const bool enabled = parent_on(it);
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    ImGui::BeginDisabled(!enabled);
    const float indent = it.parent != nullptr ? 26.0f * s : 0.0f;
    if (indent > 0.0f) ImGui::Indent(indent);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(it.label);
    if (it.restart) {
        ImGui::SameLine();
        ImGui::TextColored(restart_changed(it) ? rgb(255, 170, 80) : rgb(150, 172, 190), "(au redémarrage)");
    }
    if (it.desc != nullptr) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        ImGui::PushTextWrapPos(0.0f);
        ImGui::SetWindowFontScale(0.85f);
        ImGui::TextUnformatted(it.desc);
        ImGui::SetWindowFontScale(1.0f);
        ImGui::PopTextWrapPos();
        ImGui::PopStyleColor();
    }
    if (indent > 0.0f) ImGui::Unindent(indent);

    ImGui::TableSetColumnIndex(1);
    ImGui::PushID(it.key);
    ImGui::PushID((int)it.ini);
    ImGui::SetNextItemWidth(-FLT_MIN);
    const std::string current = value_of(it);
    switch (it.kind) {
    case K_BOOL: {
        // Fullscreen: the window's real state (the desktop shortcut starts with --fullscreen whatever
        // display.ini says), applied at once (display.ini only applies a change of its own value).
        const bool isFullscreen = it.ini == INI_DISPLAY && std::strcmp(it.key, "fullscreen") == 0 &&
                                  std::getenv("WWPC_WINDOWED") == nullptr;
        bool v = isFullscreen ? VIGetWindowFullscreen() != 0 : as_bool(current);
        const char* text = v ? "Activé###v" : "Désactivé###v";
        if (ImGui::Checkbox(text, &v)) {
            if (isFullscreen) VISetWindowFullscreen(v);
            set_value(it, v ? "1" : "0");
        }
        break;
    }
    case K_FLOAT: {
        float v = (float)std::atof(current.c_str());
        if (ImGui::SliderFloat("##v", &v, it.min, it.max, it.fmt, ImGuiSliderFlags_AlwaysClamp)) {
            set_value(it, format_value(it, v));
        }
        break;
    }
    case K_CHOICE: {
        int index = -1;
        for (int i = 0; i < (int)it.choices.size(); i++) {
            if (same_value(it.choices[i].value, current)) index = i;
        }
        const char* preview = index >= 0 ? it.choices[index].label : current.c_str();
        if (ImGui::BeginCombo("##v", preview)) {
            for (int i = 0; i < (int)it.choices.size(); i++) {
                const bool selected = i == index;
                if (ImGui::Selectable(it.choices[i].label, selected)) {
                    set_value(it, it.choices[i].value);
                }
                if (selected) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        break;
    }
    case K_KEY: {
        // Two slots: click one, then press the new key (or mouse button).
        const std::vector<std::string> keys = split_keys(current);
        const float w = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
        for (int slot = 0; slot < 2; slot++) {
            if (slot > 0) ImGui::SameLine();
            ImGui::PushID(slot);
            const bool waiting = g_capItem == &it && g_capButton == slot;
            std::string text = waiting                   ? std::string("...")
                               : slot < (int)keys.size() ? key_label(keys[slot])
                                                         : std::string("—");
            text += "###k";
            if (ImGui::Button(text.c_str(), ImVec2(w, 0)) && now_seconds() - g_capDoneAt > 0.3) {
                g_capItem = &it;
                g_capSlot = std::min(slot, (int)keys.size());
                g_capButton = slot;
                g_capStart = now_seconds();
                g_capOpenPopup = true;
            }
            ImGui::PopID();
        }
        break;
    }
    default:
        break;
    }
    ImGui::PopID();
    ImGui::PopID();
    ImGui::EndDisabled();
}

void draw_tab(int tab) {
    const float s = g_scale;
    bool inTable = false;
    int sectionNo = 0;
    // (One table per section, named by its number: BeginTable pushes its own ID scope, which must
    // not be closed by a PopID.)
    auto begin_table = [&]() {
        char name[16];
        std::snprintf(name, sizeof(name), "rows%d", sectionNo);
        inTable = ImGui::BeginTable(name, 2, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_PadOuterX);
        if (inTable) {
            ImGui::TableSetupColumn("label", ImGuiTableColumnFlags_WidthStretch, 1.0f);
            ImGui::TableSetupColumn("value", ImGuiTableColumnFlags_WidthFixed, 300.0f * s);
        }
    };
    for (size_t i = 0; i < g_items.size(); i++) {
        const Item& it = g_items[i];
        if (it.tab != tab) continue;
        if (it.kind == K_SECTION) {
            if (inTable) ImGui::EndTable();
            inTable = false;
            if (sectionNo > 0) ImGui::Spacing();
            sectionNo++;
            ImGui::PushID(sectionNo);
            ImGui::PushStyleColor(ImGuiCol_Text, rgb(250, 214, 90));
            ImGui::SeparatorText(it.label);
            ImGui::PopStyleColor();
            ImGui::PopID();
            begin_table();
            continue;
        }
        if (!inTable) begin_table();
        if (inTable) draw_row(it);
        // After the last key row: back to the default keys only (the tab's reset also resets the
        // controller settings).
        if (inTable && it.kind == K_KEY && (i + 1 == g_items.size() || g_items[i + 1].kind != K_KEY)) {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(1);
            ImGui::BeginDisabled(!parent_on(it));
            if (ImGui::Button("Touches d'origine###keys_reset", ImVec2(-FLT_MIN, 0))) {
                for (const Item& k : g_items) {
                    if (k.kind == K_KEY && !same_value(value_of(k), default_of(k))) set_value(k, default_of(k));
                }
            }
            ImGui::EndDisabled();
        }
    }
    if (inTable) ImGui::EndTable();
}

void reset_tab(int tab) {
    for (const Item& it : g_items) {
        if (it.tab == tab && it.kind != K_SECTION && !same_value(value_of(it), default_of(it))) {
            set_value(it, default_of(it));
        }
    }
    flush(true);
}

void draw_window() {
    ImGuiIO& io = ImGui::GetIO();
    if (io.DisplaySize.x <= 0.0f || io.DisplaySize.y <= 0.0f) return;
    update_scale();
    const float s = g_scale;

    // Dim the paused game behind the window.
    ImGui::GetBackgroundDrawList()->AddRectFilled(ImVec2(0, 0), io.DisplaySize, IM_COL32(0, 8, 16, 120));

    const ImVec2 size(std::min(io.DisplaySize.x - 32.0f, 1000.0f * s), std::min(io.DisplaySize.y - 32.0f, 820.0f * s));
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always,
                            ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(size, ImGuiCond_Always);
    if (g_focusNext) {
        ImGui::SetNextWindowFocus();
    }
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                                   ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoTitleBar;
    if (!ImGui::Begin("Options###pc_settings", nullptr, flags)) {
        ImGui::End();
        return;
    }
    // Title.
    if (g_titleFont != nullptr) ImGui::PushFont(g_titleFont);
    ImGui::SetWindowFontScale(1.25f);
    ImGui::TextColored(rgb(250, 214, 90), "Options");
    ImGui::SetWindowFontScale(1.0f);
    if (g_titleFont != nullptr) ImGui::PopFont();
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("  Les changements sont enregistrés et appliqués tout de suite.");

    // LB / RB: previous / next tab.
    if (ImGui::IsKeyPressed(ImGuiKey_GamepadL1, false)) {
        g_tab = (g_tab + TAB_COUNT - 1) % TAB_COUNT;
        g_selectTab = true;
    } else if (ImGui::IsKeyPressed(ImGuiKey_GamepadR1, false)) {
        g_tab = (g_tab + 1) % TAB_COUNT;
        g_selectTab = true;
    }

    const float footer = ImGui::GetFrameHeightWithSpacing() * 2.0f + ImGui::GetStyle().ItemSpacing.y * 2.0f;
    if (ImGui::BeginTabBar("tabs", ImGuiTabBarFlags_FittingPolicyResizeDown)) {
        for (int t = 0; t < TAB_COUNT; t++) {
            const ImGuiTabItemFlags tf = g_selectTab && g_tab == t ? ImGuiTabItemFlags_SetSelected : 0;
            if (ImGui::BeginTabItem(kTabNames[t], nullptr, tf)) {
                if (!g_selectTab) g_tab = t;
                ImGui::BeginChild("content", ImVec2(0, -footer), ImGuiChildFlags_NavFlattened);
                draw_tab(t);
                ImGui::EndChild();
                ImGui::EndTabItem();
            }
        }
        g_selectTab = false;
        ImGui::EndTabBar();
    }

    // Footer: restart notice, help, buttons.
    ImGui::Separator();
    std::string restartList;
    for (const Item& it : g_items) {
        if (it.restart && restart_changed(it)) {
            restartList += restartList.empty() ? "" : ", ";
            restartList += it.label;
        }
    }
    if (!restartList.empty()) {
        ImGui::TextColored(rgb(255, 170, 80), "Redémarrez le jeu pour appliquer : %s", restartList.c_str());
    } else {
        ImGui::TextDisabled("F1 ou Échap : fermer.   Manette : B ou Start pour fermer, LB / RB pour changer d'onglet.");
    }
    if (ImGui::Button("Valeurs par défaut")) {
        ImGui::OpenPopup("reset");
    }
    ImGui::SameLine();
    const float closeWidth = 160.0f * s;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - closeWidth);
    const bool closeClicked = ImGui::Button("Fermer", ImVec2(closeWidth, 0));
    if (ImGui::BeginPopupModal("reset", nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar |
                                   ImGuiWindowFlags_NoSavedSettings)) {
        ImGui::Text("Remettre les réglages de l'onglet « %s » à leurs valeurs d'origine ?", kTabNames[g_tab]);
        ImGui::Spacing();
        if (ImGui::Button("Oui", ImVec2(140.0f * s, 0))) {
            reset_tab(g_tab);
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Non", ImVec2(140.0f * s, 0)) || ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
    if (g_capOpenPopup) {
        ImGui::OpenPopup("capture");
        g_capOpenPopup = false;
    }
    if (ImGui::BeginPopupModal("capture", nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar |
                                   ImGuiWindowFlags_NoSavedSettings)) {
        if (g_capItem == nullptr) {
            ImGui::CloseCurrentPopup();
        } else {
            ImGui::TextColored(rgb(250, 214, 90), "%s", g_capItem->label);
            ImGui::Spacing();
            ImGui::TextUnformatted("Appuyez sur la nouvelle touche, ou sur un bouton de la souris.");
            ImGui::Spacing();
            ImGui::TextDisabled("Échap : annuler     Retour arrière : aucune touche     Manette : B pour annuler");
        }
        ImGui::EndPopup();
    }
    ImGui::End();
    g_focusNext = false;
    if (closeClicked) {
        close_menu();
    }
}

// ---- snapshots (Back on a controller, F2; see pc/include/pc/snapshots.h) ----

bool g_snapOpen = false;
bool g_snapFocus = false;
bool g_snapArmed = false;        // Back and B released since it opened
int g_snapSel = 0;
int g_snapAction = -1;           // the slot whose action list is open
bool g_snapBackDown = false;
bool g_snapBackSpoiled = false;  // Start was pressed during this Back press (the settings combo)
bool g_snapPrevBack = false, g_snapPrevB = false;
ImTextureID g_snapTex[PC_SNAPSHOT_ALL_SLOTS] = {};
int g_snapTexRev[PC_SNAPSHOT_ALL_SLOTS] = {};
std::string g_toast;
double g_toastUntil = 0.0;
double g_autoSavedAt = -100.0;  // when the last automatic snapshot was taken (the small notice)

void toast(const std::string& text) {
    g_toast = text;
    g_toastUntil = now_seconds() + 2.5;
}

void open_snapshots() {
    if (g_snapOpen || g_open) return;
    std::fprintf(stderr, "[pc] snapshots menu: open\n");
    const char* why = nullptr;
    if (!pc_snapshots_can_load(&why)) {
        toast(why != nullptr ? why : "Indisponible.");
        return;
    }
    pc_snapshots_grab_picture();  // the game's picture, before the menu is drawn over it
    g_snapOpen = true;
    g_snapFocus = true;
    g_snapArmed = false;
    g_snapAction = -1;
    g_guard = false;
    set_imgui_inputs(true);
}

void close_snapshots() {
    if (!g_snapOpen) return;
    std::fprintf(stderr, "[pc] snapshots menu: close\n");
    g_snapOpen = false;
    g_snapAction = -1;
    g_guard = true;
    g_guardUntil = now_seconds() + 3.0;
    set_imgui_inputs(false);
}

std::string format_saved_at(std::time_t t) {
    static const char* const kDays[] = {"dim.", "lun.", "mar.", "mer.", "jeu.", "ven.", "sam."};
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s %02d/%02d à %02dh%02d", kDays[tm.tm_wday % 7], tm.tm_mday, tm.tm_mon + 1,
                  tm.tm_hour, tm.tm_min);
    return buf;
}

std::string format_game_time(float degrees) {
    const int minutes = ((int)(degrees / 15.0f * 60.0f) % (24 * 60) + 24 * 60) % (24 * 60);
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%dh%02d", minutes / 60, minutes % 60);
    return buf;
}

std::string format_hearts(int life, int maxLife) {
    char buf[48];
    const int full = life / 4, quarters = life % 4;
    if (quarters != 0) {
        std::snprintf(buf, sizeof(buf), "%d %d/4 sur %d", full, quarters, maxLife / 4);
    } else {
        std::snprintf(buf, sizeof(buf), "%d sur %d", full, maxLife / 4);
    }
    return buf;
}

void draw_snapshot_card(int i, ImVec2 size) {
    const PcSnapshotSlot& slot = pc_snapshots_slot(i);
    if (slot.used && !slot.thumb.empty() && g_snapTexRev[i] != slot.revision) {
        g_snapTex[i] = aurora_imgui_add_texture(slot.thumbWidth, slot.thumbHeight, slot.thumb.data());
        g_snapTexRev[i] = slot.revision;
    }
    const float s = g_scale;
    ImGui::PushID(i);
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    if (g_snapFocus && i == g_snapSel) ImGui::SetKeyboardFocusHere();
    const bool pressed = ImGui::Selectable("##card", g_snapSel == i, ImGuiSelectableFlags_None, size);
    if (ImGui::IsItemFocused() || ImGui::IsItemHovered()) g_snapSel = i;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const bool selected = g_snapSel == i;
    dl->AddRect(pos, ImVec2(pos.x + size.x, pos.y + size.y),
                selected ? IM_COL32(250, 214, 90, 255) : IM_COL32(90, 160, 200, 110), 8.0f * s, 0,
                (selected ? 3.0f : 1.0f) * s);
    const float pad = 8.0f * s;
    const float lh = ImGui::GetTextLineHeightWithSpacing();
    const float picH = size.y - lh * 3.0f - pad * 2.0f;
    const ImVec2 picMin(pos.x + pad, pos.y + pad), picMax(pos.x + size.x - pad, pos.y + pad + picH);
    if (slot.used && g_snapTex[i] != ImTextureID{}) {
        // Fill the frame, cropping the picture's sides if it is wider.
        const float frameAspect = (picMax.x - picMin.x) / std::max(1.0f, picMax.y - picMin.y);
        const float picAspect = (float)slot.thumbWidth / (float)std::max(1, slot.thumbHeight);
        float u0 = 0.0f, u1 = 1.0f;
        if (picAspect > frameAspect) {
            u0 = (1.0f - frameAspect / picAspect) * 0.5f;
            u1 = 1.0f - u0;
        }
        dl->AddImageRounded(g_snapTex[i], picMin, picMax, ImVec2(u0, 0), ImVec2(u1, 1), IM_COL32_WHITE, 6.0f * s);
    } else {
        dl->AddRectFilled(picMin, picMax, IM_COL32(8, 20, 34, 200), 6.0f * s);
        const char* empty = slot.used ? "(pas d'image)" : "Vide";
        const ImVec2 ts = ImGui::CalcTextSize(empty);
        dl->AddText(ImVec2((picMin.x + picMax.x - ts.x) * 0.5f, (picMin.y + picMax.y - ts.y) * 0.5f),
                    IM_COL32(150, 172, 190, 255), empty);
    }
    // The slot's number.
    const bool isAuto = pc_snapshots_is_auto(i);
    char num[16];
    if (isAuto) {
        std::snprintf(num, sizeof(num), "Auto");
    } else {
        std::snprintf(num, sizeof(num), "%d", i + 1);
    }
    const ImVec2 ns = ImGui::CalcTextSize(num);
    const ImVec2 b0(picMin.x + 6.0f * s, picMin.y + 6.0f * s);
    dl->AddRectFilled(b0, ImVec2(b0.x + ns.x + 14.0f * s, b0.y + ns.y + 4.0f * s), IM_COL32(14, 30, 48, 220), 6.0f * s);
    dl->AddText(ImVec2(b0.x + 7.0f * s, b0.y + 2.0f * s), IM_COL32(250, 214, 90, 255), num);
    const float y = picMax.y + pad * 0.6f;
    if (slot.used) {
        dl->AddText(ImVec2(picMin.x, y), IM_COL32(250, 214, 90, 255), slot.place.c_str());
        const std::string when = format_saved_at(slot.savedAt);
        dl->AddText(ImVec2(picMin.x, y + lh), IM_COL32(240, 244, 248, 255), when.c_str());
        const std::string info =
            format_game_time(slot.gameTime) + " dans le jeu,  cœurs : " + format_hearts(slot.life, slot.maxLife);
        dl->AddText(ImVec2(picMin.x, y + lh * 2.0f), IM_COL32(150, 172, 190, 255), info.c_str());
    } else {
        dl->AddText(ImVec2(picMin.x, y), IM_COL32(150, 172, 190, 255),
                    isAuto ? "Pas encore de sauvegarde" : "Emplacement libre");
    }
    if (pressed && (!isAuto || slot.used)) {
        g_snapSel = i;
        g_snapAction = i;
        ImGui::OpenPopup("action");
    }
    if (g_snapAction == i && ImGui::BeginPopup("action")) {
        const char* whySave = nullptr;
        const bool canSave = pc_snapshots_can_save(&whySave);
        if (isAuto) {
            ImGui::TextColored(rgb(250, 214, 90), "Sauvegarde automatique");
        } else {
            ImGui::TextColored(rgb(250, 214, 90), "Instantané %d", i + 1);
        }
        ImGui::Separator();
        const float bw = 380.0f * s;
        if (slot.used && ImGui::Button("Reprendre ce moment", ImVec2(bw, 0))) {
            ImGui::CloseCurrentPopup();
            if (pc_snapshots_load(i)) {
                close_snapshots();
                toast(isAuto ? std::string("Retour à la sauvegarde automatique...")
                             : "Retour à l'instantané " + std::to_string(i + 1) + "...");
            }
        }
        ImGui::BeginDisabled(!canSave || isAuto);
        if (ImGui::Button(slot.used ? "Remplacer par le moment actuel" : "Enregistrer le moment actuel",
                          ImVec2(bw, 0))) {
            ImGui::CloseCurrentPopup();
            if (pc_snapshots_save(i)) {
                toast("Instantané " + std::to_string(i + 1) + " enregistré.");
                close_snapshots();
            } else {
                toast("L'instantané n'a pas pu être enregistré.");
            }
        }
        ImGui::EndDisabled();
        if (isAuto) {
            ImGui::TextDisabled("Remplacée toute seule à une prochaine porte.");
        } else if (!canSave && whySave != nullptr) {
            ImGui::TextDisabled("%s", whySave);
        }
        if (ImGui::Button("Annuler", ImVec2(bw, 0))) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    } else if (g_snapAction == i && !ImGui::IsPopupOpen("action")) {
        g_snapAction = -1;
    }
    ImGui::PopID();
}

void draw_snapshots() {
    ImGuiIO& io = ImGui::GetIO();
    if (io.DisplaySize.x <= 0.0f || io.DisplaySize.y <= 0.0f) return;
    update_scale();
    const float s = g_scale;
    ImGui::GetBackgroundDrawList()->AddRectFilled(ImVec2(0, 0), io.DisplaySize, IM_COL32(0, 8, 16, 120));
    const ImVec2 size(std::min(io.DisplaySize.x - 32.0f, 1240.0f * s), std::min(io.DisplaySize.y - 32.0f, 940.0f * s));
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always,
                            ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(size, ImGuiCond_Always);
    if (g_snapFocus) ImGui::SetNextWindowFocus();
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                                   ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoTitleBar |
                                   ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
    if (ImGui::Begin("Instantanés###pc_snapshots", nullptr, flags)) {
        if (g_titleFont != nullptr) ImGui::PushFont(g_titleFont);
        ImGui::SetWindowFontScale(1.25f);
        ImGui::TextColored(rgb(250, 214, 90), "Instantanés");
        ImGui::SetWindowFontScale(1.0f);
        if (g_titleFont != nullptr) ImGui::PopFont();
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("  Enregistrez le moment présent et revenez-y quand vous voulez.");
        ImGui::Spacing();
        const int cols = 3;
        const float gap = ImGui::GetStyle().ItemSpacing.x;
        const float footer = ImGui::GetTextLineHeightWithSpacing() * 1.6f;
        const float cw = (ImGui::GetContentRegionAvail().x - gap * (cols - 1)) / cols;
        const float heading = ImGui::GetTextLineHeightWithSpacing() + ImGui::GetStyle().ItemSpacing.y;
        const float rows = ImGui::GetContentRegionAvail().y - footer - heading - ImGui::GetStyle().ItemSpacing.y * 3.0f;
        const float ch = rows * 0.36f, cha = rows - ch * 2.0f;
        for (int i = 0; i < PC_SNAPSHOT_SLOTS; i++) {
            if (i % cols != 0) ImGui::SameLine();
            draw_snapshot_card(i, ImVec2(cw, ch));
        }
        ImGui::TextColored(rgb(130, 200, 235), "Sauvegardes automatiques");
        ImGui::SameLine();
        ImGui::TextDisabled(" aux portes, au plus toutes les quelques minutes de jeu (les 3 dernières).");
        for (int i = PC_SNAPSHOT_SLOTS; i < PC_SNAPSHOT_ALL_SLOTS; i++) {
            if (i != PC_SNAPSHOT_SLOTS) ImGui::SameLine();
            draw_snapshot_card(i, ImVec2(cw, cha));
        }
        ImGui::Separator();
        ImGui::TextDisabled("A : choisir    B ou Select : fermer    Clavier : F2 ou Échap.    Les sauvegardes de la "
                            "carte mémoire ne sont pas touchées.");
    }
    ImGui::End();
    g_snapFocus = false;
}

std::string minutes_ago(std::time_t t) {
    const long long m = std::max<long long>(0, ((long long)std::time(nullptr) - (long long)t) / 60);
    if (m < 1) return "à l'instant";
    if (m < 60) return "il y a " + std::to_string(m) + " min";
    return "il y a " + std::to_string(m / 60) + " h " + std::to_string(m % 60);
}

// Text with a dark outline, the way the game writes on its signs.
void outlined_text(ImDrawList* dl, ImFont* font, float size, ImVec2 pos, ImU32 color, ImU32 outline, float width,
                   const char* text) {
    static const float kDirs[8][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-0.7f, -0.7f}, {0.7f, -0.7f}, {-0.7f, 0.7f}, {0.7f, 0.7f}};
    for (const auto& d : kDirs) {
        dl->AddText(font, size, ImVec2(pos.x + d[0] * width, pos.y + d[1] * width), outline, text);
    }
    dl->AddText(font, size, pos, color, text);
}

// The controller's Select (View) button, round like the button icons of the HUD.
void draw_select_icon(ImDrawList* dl, ImVec2 c, float r, float alpha) {
    const int a = (int)(255 * alpha);
    dl->AddCircleFilled(ImVec2(c.x + r * 0.08f, c.y + r * 0.12f), r, IM_COL32(20, 10, 4, a / 2), 32);
    dl->AddCircleFilled(c, r, IM_COL32(52, 56, 62, a), 32);
    dl->AddCircle(c, r, IM_COL32(205, 212, 220, a), 32, r * 0.12f);
    // Two overlapping windows.
    const float w = r * 0.62f, h = r * 0.46f, o = r * 0.16f;
    dl->AddRect(ImVec2(c.x - w * 0.5f - o, c.y - h * 0.5f - o), ImVec2(c.x + w * 0.5f - o, c.y + h * 0.5f - o),
                IM_COL32(240, 244, 248, a), r * 0.08f, 0, r * 0.11f);
    dl->AddRectFilled(ImVec2(c.x - w * 0.5f + o, c.y - h * 0.5f + o), ImVec2(c.x + w * 0.5f + o, c.y + h * 0.5f + o),
                      IM_COL32(240, 244, 248, a), r * 0.08f);
}

// A wooden sign like the game's save menu title ("SAUVEGARDER"): two planks, a rim, nails. A green
// frame when chosen.
void draw_wood_board(ImDrawList* dl, ImVec2 p0, ImVec2 p1, float s, bool chosen, float alpha) {
    const float r = 12.0f * s;
    auto A = [alpha](int a) { return (int)(a * alpha); };
    // Shadow, dark rim, the board.
    dl->AddRectFilled(ImVec2(p0.x + 5 * s, p0.y + 7 * s), ImVec2(p1.x + 5 * s, p1.y + 7 * s), IM_COL32(10, 5, 0, A(110)), r);
    dl->AddRectFilled(p0, p1, IM_COL32(58, 32, 14, A(245)), r);
    const float rim = 4.0f * s;
    const ImVec2 b0(p0.x + rim, p0.y + rim), b1(p1.x - rim, p1.y - rim);
    dl->AddRectFilled(b0, b1, IM_COL32(150, 92, 44, A(250)), r - rim);
    // Two planks: a lighter top, a seam, the grain.
    dl->PushClipRect(b0, b1, true);
    const float mid = std::floor((b0.y + b1.y) * 0.5f);
    dl->AddRectFilledMultiColor(b0, ImVec2(b1.x, mid), IM_COL32(176, 112, 56, A(255)), IM_COL32(176, 112, 56, A(255)),
                                IM_COL32(150, 92, 44, A(255)), IM_COL32(150, 92, 44, A(255)));
    dl->AddRectFilledMultiColor(ImVec2(b0.x, mid), b1, IM_COL32(160, 100, 48, A(255)), IM_COL32(160, 100, 48, A(255)),
                                IM_COL32(132, 80, 38, A(255)), IM_COL32(132, 80, 38, A(255)));
    dl->AddLine(ImVec2(b0.x, mid), ImVec2(b1.x, mid), IM_COL32(84, 48, 20, A(200)), 2.0f * s);
    unsigned seed = 12345u;
    for (int i = 0; i < 14; i++) {
        seed = seed * 1103515245u + 12345u;
        const float y = b0.y + 4 * s + (float)((seed >> 8) % 1000) / 1000.0f * (b1.y - b0.y - 8 * s);
        seed = seed * 1103515245u + 12345u;
        const float x = b0.x + (float)((seed >> 8) % 1000) / 1000.0f * (b1.x - b0.x) * 0.7f;
        const float len = (b1.x - b0.x) * (0.18f + (float)((seed >> 4) % 100) / 400.0f);
        dl->AddBezierQuadratic(ImVec2(x, y), ImVec2(x + len * 0.5f, y + 2.5f * s * ((i & 1) ? 1 : -1)),
                               ImVec2(x + len, y), IM_COL32(96, 56, 24, A(70)), 1.2f * s, 12);
    }
    dl->AddLine(ImVec2(b0.x + r, b0.y + 1.5f * s), ImVec2(b1.x - r, b0.y + 1.5f * s), IM_COL32(222, 170, 104, A(150)),
                1.5f * s);
    dl->PopClipRect();
    // Chosen: a green frame, like the selected button of the game's menu.
    if (chosen) dl->AddRect(p0, p1, IM_COL32(120, 214, 90, A(255)), r, 0, 3.0f * s);
    // Nails in the corners.
    const float nail = 3.6f * s;
    const ImVec2 nails[4] = {ImVec2(b0.x + 9 * s, b0.y + 9 * s), ImVec2(b1.x - 9 * s, b0.y + 9 * s),
                             ImVec2(b0.x + 9 * s, b1.y - 9 * s), ImVec2(b1.x - 9 * s, b1.y - 9 * s)};
    for (const ImVec2& n : nails) {
        dl->AddCircleFilled(ImVec2(n.x + 0.8f * s, n.y + 1.0f * s), nail, IM_COL32(50, 26, 10, A(200)), 12);
        dl->AddCircleFilled(n, nail, IM_COL32(172, 168, 160, A(255)), 12);
        dl->AddCircleFilled(ImVec2(n.x - nail * 0.3f, n.y - nail * 0.3f), nail * 0.4f, IM_COL32(236, 234, 228, A(255)), 8);
    }

}

// A small sign at the bottom (between the map and the rupees) for a second or two.
void draw_autosave_notice() {
    const double age = now_seconds() - g_autoSavedAt;
    if (age < 0.0 || age > 2.4) return;
    ImGuiIO& io = ImGui::GetIO();
    update_scale();
    const float s = g_scale;
    const float alpha = (float)std::clamp(std::min(age / 0.25, (2.4 - age) / 0.5), 0.0, 1.0);
    ImFont* bold = g_titleFont != nullptr ? g_titleFont : ImGui::GetFont();
    const float size = ImGui::GetFontSize() * 1.05f;
    const char* text = "Sauvegarde automatique";
    const ImVec2 ts = bold->CalcTextSizeA(size, FLT_MAX, 0.0f, text);
    const float ring = size * 0.42f;
    const float w = ts.x + ring * 2.0f + 56.0f * s;
    const ImVec2 p0(std::floor(io.DisplaySize.x * 0.5f - w * 0.5f), io.DisplaySize.y - ts.y - 56.0f * s);
    const ImVec2 p1(p0.x + w, io.DisplaySize.y - 30.0f * s);
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    draw_wood_board(dl, p0, p1, s, false, alpha);
    // A turning ring, the usual "saving" sign.
    const ImVec2 c(p0.x + 24.0f * s + ring, (p0.y + p1.y) * 0.5f);
    const float a0 = (float)age * 6.0f;
    dl->PathArcTo(c, ring, a0, a0 + 4.2f, 20);
    dl->PathStroke(IM_COL32(48, 22, 6, (int)(255 * alpha)), 0, 5.0f * s);
    dl->PathArcTo(c, ring, a0, a0 + 4.2f, 20);
    dl->PathStroke(IM_COL32(255, 228, 60, (int)(255 * alpha)), 0, 2.6f * s);
    outlined_text(dl, bold, size, ImVec2(c.x + ring + 12.0f * s, (p0.y + p1.y) * 0.5f - ts.y * 0.5f),
                  IM_COL32(255, 228, 60, (int)(255 * alpha)), IM_COL32(48, 22, 6, (int)(255 * alpha)), 2.0f * s, text);
}

// On the Game Over screen, with an automatic snapshot: Select chooses to continue from it. Drawn as
// a wooden sign like the game's save menu ("SAUVEGARDER"): planks, nails, yellow outlined letters.
void draw_gameover_choice() {
    if (!pc_snapshots_gameover_shown()) return;
    const int slot = pc_snapshots_latest_auto();
    if (slot < 0) return;
    ImGuiIO& io = ImGui::GetIO();
    update_scale();
    const float s = g_scale;
    const PcSnapshotSlot& info = pc_snapshots_slot(slot);
    const bool chosen = pc_snapshots_continue_at_door();
    ImFont* bold = g_titleFont != nullptr ? g_titleFont : ImGui::GetFont();
    ImFont* body = ImGui::GetFont();
    const float titleSize = ImGui::GetFontSize() * 1.4f, bodySize = ImGui::GetFontSize() * 1.05f;
    const char* title = chosen ? "Reprise à la dernière porte" : "Reprendre à la dernière porte ?";
    const std::string where = info.place + ", " + minutes_ago(info.savedAt);
    const char* hint = chosen ? "Choisissez Continuer.   Select : annuler"
                              : "Avec les objets et les cœurs de ce moment-là";
    const ImVec2 tt = bold->CalcTextSizeA(titleSize, FLT_MAX, 0.0f, title);
    const ImVec2 tw = body->CalcTextSizeA(bodySize, FLT_MAX, 0.0f, where.c_str());
    const ImVec2 th = body->CalcTextSizeA(bodySize, FLT_MAX, 0.0f, hint);
    const float icon = titleSize * 0.85f;
    const float padX = 32.0f * s, padY = 18.0f * s;
    const float textW = std::max(tt.x, std::max(tw.x, th.x));
    const float w = padX * 2.0f + icon * 2.0f + 18.0f * s + textW;
    const float h = padY * 2.0f + tt.y + tw.y + th.y + 10.0f * s;
    const ImVec2 p0(std::floor(io.DisplaySize.x * 0.5f - w * 0.5f), std::floor(io.DisplaySize.y - h - 14.0f * s));
    const ImVec2 p1(p0.x + w, p0.y + h);
    ImDrawList* dl = ImGui::GetForegroundDrawList();

    draw_wood_board(dl, p0, p1, s, chosen, 1.0f);

    // The Select button, or a check mark once chosen.
    const ImVec2 ic(p0.x + padX + icon, (p0.y + p1.y) * 0.5f);
    if (chosen) {
        dl->AddCircleFilled(ic, icon, IM_COL32(64, 140, 52, 255), 32);
        dl->AddCircle(ic, icon, IM_COL32(220, 245, 200, 255), 32, icon * 0.12f);
        dl->AddPolyline(std::array<ImVec2, 3>{ImVec2(ic.x - icon * 0.45f, ic.y + icon * 0.02f),
                                              ImVec2(ic.x - icon * 0.12f, ic.y + icon * 0.35f),
                                              ImVec2(ic.x + icon * 0.48f, ic.y - icon * 0.35f)}
                            .data(),
                        3, IM_COL32(255, 255, 255, 255), 0, icon * 0.2f);
    } else {
        draw_select_icon(dl, ic, icon, 1.0f);
    }

    // The words: yellow outlined title, cream lines.
    const float tx = p0.x + padX + icon * 2.0f + 18.0f * s;
    float y = p0.y + padY;
    outlined_text(dl, bold, titleSize, ImVec2(tx, y), chosen ? IM_COL32(190, 255, 150, 255) : IM_COL32(255, 228, 60, 255),
                  IM_COL32(48, 22, 6, 255), 2.2f * s, title);
    y += tt.y + 6.0f * s;
    outlined_text(dl, body, bodySize, ImVec2(tx, y), IM_COL32(255, 246, 222, 255), IM_COL32(70, 38, 14, 230), 1.4f * s,
                  where.c_str());
    y += tw.y + 4.0f * s;
    outlined_text(dl, body, bodySize, ImVec2(tx, y), IM_COL32(236, 214, 170, 255), IM_COL32(70, 38, 14, 230), 1.4f * s,
                  hint);
}

void draw_toast() {
    draw_autosave_notice();
    draw_gameover_choice();
    if (g_toast.empty() || now_seconds() > g_toastUntil) return;
    ImGuiIO& io = ImGui::GetIO();
    if (io.DisplaySize.x <= 0.0f || io.DisplaySize.y <= 0.0f) return;
    update_scale();
    const float s = g_scale;
    const ImVec2 ts = ImGui::CalcTextSize(g_toast.c_str());
    const ImVec2 p0(io.DisplaySize.x * 0.5f - ts.x * 0.5f - 18.0f * s, io.DisplaySize.y * 0.12f);
    const ImVec2 p1(p0.x + ts.x + 36.0f * s, p0.y + ts.y + 20.0f * s);
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    dl->AddRectFilled(p0, p1, IM_COL32(14, 30, 48, 230), 10.0f * s);
    dl->AddRect(p0, p1, IM_COL32(250, 214, 90, 200), 10.0f * s, 0, 2.0f * s);
    dl->AddText(ImVec2(p0.x + 18.0f * s, p0.y + 10.0f * s), IM_COL32(240, 244, 248, 255), g_toast.c_str());
}

}  // namespace

void pc_settings_menu_imgui_init(const AuroraWindowSize* size) {
    (void)size;
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;  // nothing to remember between runs (the window is always centered)
    // A mistake in the menu's ImGui calls is logged and recovered from, never a crash of the game.
    io.ConfigErrorRecoveryEnableAssert = false;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
    io.ConfigFlags |= ImGuiConfigFlags_NoMouse | ImGuiConfigFlags_NoMouseCursorChange;  // until opened
    // Latin-1 (accented letters), Œ œ and a few punctuation marks.
    static const ImWchar kRanges[] = {0x0020, 0x00FF, 0x0152, 0x0153, 0x2013, 0x2014, 0x2018, 0x201D, 0x2026, 0x2026, 0};
    std::string fonts;
    if (const char* windir = std::getenv("WINDIR")) {
        fonts = std::string(windir) + "\\Fonts\\";
    }
    ImFontConfig cfg;
    cfg.OversampleH = 2;
    cfg.OversampleV = 2;
    ImFont* font = nullptr;
    if (!fonts.empty()) {
        if (FILE* f = std::fopen((fonts + "segoeui.ttf").c_str(), "rb")) {
            std::fclose(f);
            font = io.Fonts->AddFontFromFileTTF((fonts + "segoeui.ttf").c_str(), kFontPixels, &cfg, kRanges);
        }
        if (font != nullptr) {
            if (FILE* f = std::fopen((fonts + "segoeuib.ttf").c_str(), "rb")) {
                std::fclose(f);
                g_titleFont = io.Fonts->AddFontFromFileTTF((fonts + "segoeuib.ttf").c_str(), kFontPixels, &cfg, kRanges);
            }
        }
    }
    if (font == nullptr) {
        ImFontConfig def;
        def.SizePixels = kFontPixels;
        io.Fonts->AddFontDefault(&def);
    }
    apply_style();
}

void pc_settings_menu_init(const char* userPath) {
    if (g_initialized) return;
    g_initialized = true;
    build_items();
    const std::string dir = userPath != nullptr ? userPath : "";
    // The same overrides as the modules (tests use scratch copies of the files).
    const char* controls = std::getenv("WWPC_CONTROLS_INI");
    const char* gameplay = std::getenv("WWPC_GAMEPLAY_INI");
    g_paths[INI_CONTROLS] = controls != nullptr && controls[0] != '\0' ? controls
                            : dir.empty()                              ? std::string()
                                                                       : dir + "controls.ini";
    g_paths[INI_GAMEPLAY] = gameplay != nullptr && gameplay[0] != '\0' ? gameplay
                            : dir.empty()                              ? std::string()
                                                                       : dir + "gameplay.ini";
    for (int i = 0; i < INI_COUNT; i++) {
        load_values((IniId)i);
    }
    pc_snapshots_init(userPath);
    for (const Item& it : g_items) {
        if (it.restart) {
            g_startValues[std::to_string(it.ini) + ":" + upper(it.key)] = value_of(it);
        }
    }
    if (ImGui::GetCurrentContext() != nullptr && !g_styled) {
        apply_style();  // (no init callback: default font)
    }
    if (const char* tab = std::getenv("WWPC_UI_TAB")) {
        g_tab = std::clamp(std::atoi(tab), 0, TAB_COUNT - 1);
        g_selectTab = true;
    }
    if (const char* openEnv = std::getenv("WWPC_UI_OPEN"); openEnv != nullptr && openEnv[0] != '0') {
        open_menu();
    }
}

bool pc_settings_menu_handle_event(const AuroraEvent* event) {
    if (!g_initialized || event->type != AURORA_SDL_EVENT) {
        return false;
    }
    if (g_open && g_capItem != nullptr) {
        // Waiting for a key for a key row (the first moment ignored: the press that chose the row).
        const bool early = now_seconds() - g_capStart < 0.15;
        if (event->sdl.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
            const int b = event->sdl.button.button;  // SDL_BUTTON_LEFT (1) -> PAD_KEY_MOUSE_LEFT (-2)
            if (!early && b >= SDL_BUTTON_LEFT && b <= SDL_BUTTON_X2) {
                assign_key(*g_capItem, g_capSlot, pc_kbm_input_name(-(b + 1)));
                end_capture();
            }
            return true;
        }
        if (event->sdl.type == SDL_EVENT_KEY_DOWN) {
            const SDL_KeyboardEvent& key = event->sdl.key;
            if (key.repeat || early) return true;
            if (key.scancode == SDL_SCANCODE_ESCAPE) {
                end_capture();
            } else if (key.scancode == SDL_SCANCODE_BACKSPACE || key.scancode == SDL_SCANCODE_DELETE) {
                assign_key(*g_capItem, g_capSlot, "");
                end_capture();
            } else if (key.key != SDLK_F1 && key.key != SDLK_F2 && key.key != SDLK_F11) {
                // (F1, F2 and F11 stay the menus' and fullscreen's.)
                assign_key(*g_capItem, g_capSlot, pc_kbm_input_name(key.scancode));
                end_capture();
            }
            return true;
        }
        return false;
    }
    if (event->sdl.type != SDL_EVENT_KEY_DOWN) {
        return false;
    }
    const SDL_KeyboardEvent& key = event->sdl.key;
    if (key.key == SDLK_F1) {
        if (!key.repeat && !g_snapOpen) toggle_menu();
        return true;
    }
    if (key.key == SDLK_F2) {
        if (!key.repeat && !g_open && pc_snapshots_gameover_shown() && !g_snapOpen) {
            pc_snapshots_set_continue_at_door(!pc_snapshots_continue_at_door());
        } else if (!key.repeat && !g_open) {
            if (g_snapOpen) {
                close_snapshots();
            } else {
                open_snapshots();
            }
        }
        return true;
    }
    if (g_snapOpen && key.key == SDLK_ESCAPE) {
        if (!key.repeat && !any_popup_open()) close_snapshots();
        return true;
    }
    if (g_open && key.key == SDLK_ESCAPE) {
        // Escape closes an open list or the confirmation first (ImGui handles that itself).
        if (!key.repeat && !any_popup_open()) close_menu();
        return true;  // never leaves fullscreen while the menu is open
    }
    return false;
}

bool pc_settings_menu_update() {
    if (!g_initialized) return false;
    bool back, start, east, anyButton, triggers;
    read_gamepads(&back, &start, &east, &anyButton, &triggers);
    g_backHeld = back;

    // Back + Start held for half a second toggles the menu (Start alone never does; the game doesn't
    // see Start while Back is held, see pc_settings_menu_filter_pads).
    const double t = now_seconds();
    if (back && start) {
        if (!g_comboHeld) {
            g_comboHeld = true;
            g_comboStart = t;
            g_comboFired = false;
        } else if (!g_comboFired && t - g_comboStart >= 0.5) {
            g_comboFired = true;
            toggle_menu();
        }
    } else {
        g_comboHeld = false;
    }

    if (g_open && g_capItem != nullptr && east && !g_prevB) {
        end_capture();  // B on a controller cancels a key capture
    }
    if (g_open) {
        // B or Start closes it, once the buttons that opened it were released (and not while a list is
        // open or a slider is being moved: B then cancels that first).
        if (!back && !start && !east) g_armed = true;
        if (g_armed && !g_comboHeld && ImGui::GetCurrentContext() != nullptr && !any_popup_open() &&
            !ImGui::IsAnyItemActive() && ((east && !g_prevB) || (start && !g_prevStart))) {
            close_menu();
        }
    }
    g_prevB = east;
    g_prevStart = start;

    // WWPC_SNAP_TEST=open@600,save1@700,close@800,load1@1500 (test runs): snapshot menu actions at
    // those frames.
    static const char* snapTest = std::getenv("WWPC_SNAP_TEST");
    static int snapFrame = 0;
    snapFrame++;
    for (const char* p = snapTest; p != nullptr && *p != '\0';) {
        char action[16] = {};
        int at = 0;
        if (std::sscanf(p, "%15[a-z0-9]@%d", action, &at) == 2 && at == snapFrame) {
            std::fprintf(stderr, "[pc] WWPC_SNAP_TEST: %s at frame %d\n", action, snapFrame);
            if (std::strcmp(action, "open") == 0) {
                open_snapshots();
            } else if (std::strcmp(action, "close") == 0) {
                close_snapshots();
            } else if (std::strncmp(action, "save", 4) == 0) {
                if (pc_snapshots_save(std::atoi(action + 4) - 1)) toast("Instantané enregistré.");
            } else if (std::strncmp(action, "load", 4) == 0) {
                pc_snapshots_load(std::atoi(action + 4) - 1);
                close_snapshots();
            }
        }
        p = std::strchr(p, ',');
        if (p != nullptr) p++;
    }

    // Back pressed and released on its own (not the Back + Start combo): the snapshots.
    if (back && !g_snapPrevBack) {
        g_snapBackDown = true;
        g_snapBackSpoiled = start || g_open;
    }
    if (back && start) g_snapBackSpoiled = true;
    if (!back && g_snapPrevBack && g_snapBackDown) {
        g_snapBackDown = false;
        if (!g_snapBackSpoiled && !g_open) {
            if (!g_snapOpen && pc_snapshots_gameover_shown()) {
                pc_snapshots_set_continue_at_door(!pc_snapshots_continue_at_door());
            } else if (!g_snapOpen) {
                open_snapshots();
            } else if (g_snapArmed && !any_popup_open()) {
                close_snapshots();
            }
        }
    }
    if (g_snapOpen) {
        if (!back && !east) g_snapArmed = true;
        if (g_snapArmed && ImGui::GetCurrentContext() != nullptr && !any_popup_open() && east && !g_snapPrevB) {
            close_snapshots();
        }
    }
    g_snapPrevBack = back;
    g_snapPrevB = east;

    if (g_guard && (t > g_guardUntil || !anything_held())) {
        g_guard = false;
    }
    if (!g_open && !g_snapOpen && pc_snapshots_autosave_update(t)) {
        g_autoSavedAt = t;
    }
    return g_open || g_snapOpen;
}

void pc_settings_menu_draw() {
    if (!g_initialized || ImGui::GetCurrentContext() == nullptr) return;
    if (g_snapOpen) draw_snapshots();
    draw_toast();
    if (!g_open) {
        flush(true);
        return;
    }
    draw_window();
    // Write while dragging a slider at most every 150 ms (display.ini changes show at once), and
    // everything as soon as nothing is being edited.
    flush(!ImGui::IsAnyItemActive());
    // Pick up changes made elsewhere (F11 writes display.ini) now and then.
    if (++g_refreshFrames % 60 == 0 && !ImGui::IsAnyItemActive()) {
        reload_all();
    }
}

bool pc_settings_menu_blocks_input() {
    return g_open || g_snapOpen || g_guard;
}

void pc_settings_menu_filter_pads(PADStatus* pads) {
    const bool block = pc_settings_menu_blocks_input();
    for (int i = 0; i < PAD_CHANMAX; i++) {
        PADStatus& p = pads[i];
        if (block) {
            p.button = 0;
            p.stickX = p.stickY = 0;
            p.substickX = p.substickY = 0;
            p.triggerLeft = p.triggerRight = 0;
            p.analogA = p.analogB = 0;
        } else if (g_backHeld) {
            p.button &= ~PAD_BUTTON_START;
        }
    }
}
