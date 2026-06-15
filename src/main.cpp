#include "lvgl.h"
#include <Arduino.h>

// --- Déclaration des 7 images ---
LV_IMAGE_DECLARE(supra_50x20);
LV_IMAGE_DECLARE(gtr_r34_50x20);
LV_IMAGE_DECLARE(f40_50x20);
LV_IMAGE_DECLARE(ae86_50x20);
LV_IMAGE_DECLARE(truck_50x20);
LV_IMAGE_DECLARE(cow);
LV_IMAGE_DECLARE(tank);

const lv_image_dsc_t* car_models[7] = {
    &supra_50x20,
    &gtr_r34_50x20,
    &f40_50x20,
    &ae86_50x20,
    &truck_50x20,
    &cow,
    &tank
};

const char* car_names[7] = {
    "Toyota Supra",
    "Nissan GTR",
    "Ferrari F40",
    "Toyota AE86",
    "Camion",
    "La Vache",
    "Le Tank"
};

#ifdef ARDUINO
#include "lvglDrivers.h"

// --- Configuration des broches ---
#define PIN_P1_ACCEL D2
#define PIN_P1_GEAR  D3
#define PIN_P2_ACCEL D4
#define PIN_P2_GEAR  D5
#define PIN_BUZZER   D6

// --- États du Jeu ---
enum GameState {
    STATE_MENU,
    STATE_SELECTION, // Ajout du menu de sélection
    STATE_COUNTDOWN,
    STATE_PLAYING,
    STATE_GAMEOVER
};
GameState current_state = STATE_MENU;

// --- Variables globales du jeu ---
lv_obj_t * car1;
lv_obj_t * car2;
lv_obj_t * rpm_bar1;
lv_obj_t * rpm_bar2;
lv_obj_t * rpm_title1;
lv_obj_t * rpm_title2;
lv_obj_t * speed_label1;
lv_obj_t * speed_label2;

lv_obj_t * menu_container;
lv_obj_t * menu_label;
lv_obj_t * win_label;

// UI Menu de Sélection
lv_obj_t * select_container;
lv_obj_t * img_preview1;
lv_obj_t * img_preview2;
lv_obj_t * lbl_name1;
lv_obj_t * lbl_name2;

lv_obj_t * traffic_light_box;
lv_obj_t * lights[3];

// Indices de sélection
int p1_model_idx = 0;
int p2_model_idx = 1;

// Éléments de décor pour l'illusion de vitesse
const int NUM_DASHES = 6;
lv_obj_t * road_dashes[NUM_DASHES];
float dash_offset = 0.0;

const int NUM_TREES = 4;
lv_obj_t * trees[NUM_TREES];
float tree_offset = 0.0;

lv_obj_t * finish_line_container;

// Logique de course
float p1_x = 20.0, p2_x = 20.0;
float p1_rpm = 0.0, p2_rpm = 0.0;
int p1_gear = 1, p2_gear = 1;
float p1_rpm_mult = 1.0, p2_rpm_mult = 1.0;
float p1_speed_kmh = 0.0, p2_speed_kmh = 0.0;

bool p1_gear_last = false;
bool p2_gear_last = false;
bool gameover_released = false; 
int countdown_frames = 0; 

const int FINISH_LINE_X = 450; // Position fixe de la ligne d'arrivée
const int MAX_GEAR = 6;
const float RPM_FILL_RATE = 1.11f; 

void reset_game_state();

// --- Fonction de gestion du clic sur le menu principal ---
static void menu_click_cb(lv_event_t * e) {
    if (current_state == STATE_MENU || current_state == STATE_GAMEOVER) {
        reset_game_state();
    }
}

// --- Fonction de gestion des boutons tactiles du menu ---
static void select_event_cb(lv_event_t * e) {
    intptr_t action = (intptr_t)lv_event_get_user_data(e);

    if (action == 1) { p1_model_idx = (p1_model_idx - 1 + 7) % 7; }      // J1 Haut
    else if (action == 2) { p1_model_idx = (p1_model_idx + 1) % 7; }     // J1 Bas
    else if (action == 3) { p2_model_idx = (p2_model_idx - 1 + 7) % 7; } // J2 Haut
    else if (action == 4) { p2_model_idx = (p2_model_idx + 1) % 7; }     // J2 Bas
    else if (action == 5) { // PRÊT !
        lv_obj_add_flag(select_container, LV_OBJ_FLAG_HIDDEN);
        
        lv_image_set_src(car1, car_models[p1_model_idx]);
        lv_image_set_src(car2, car_models[p2_model_idx]);
        
        p1_x = 20.0; p2_x = 20.0;
        p1_rpm = 0.0; p2_rpm = 0.0;
        p1_gear = 1; p2_gear = 1;
        p1_rpm_mult = 1.0; p2_rpm_mult = 1.0;
        p1_speed_kmh = 0.0; p2_speed_kmh = 0.0;
        dash_offset = 0.0; tree_offset = 0.0;
        countdown_frames = 0;
        
        lv_label_set_text(rpm_title1, "Tr/min - Rap. 1");
        lv_label_set_text(rpm_title2, "Tr/min - Rap. 1");
        lv_label_set_text(speed_label1, "0 Km/h");
        lv_label_set_text(speed_label2, "0 Km/h");

        lv_bar_set_value(rpm_bar1, 0, LV_ANIM_OFF);
        lv_bar_set_value(rpm_bar2, 0, LV_ANIM_OFF);
        lv_obj_set_x(car1, (int)p1_x);
        lv_obj_set_x(car2, (int)p2_x);
        
        for (int i = 0; i < 3; i++) {
            lv_obj_set_style_bg_color(lights[i], lv_color_hex(0x440000), 0);
        }
        
        lv_obj_clear_flag(traffic_light_box, LV_OBJ_FLAG_HIDDEN);
        current_state = STATE_COUNTDOWN;
        return;
    }

    // Mise à jour de l'affichage dans le menu
    lv_image_set_src(img_preview1, car_models[p1_model_idx]);
    lv_image_set_src(img_preview2, car_models[p2_model_idx]);
    lv_label_set_text(lbl_name1, car_names[p1_model_idx]);
    lv_label_set_text(lbl_name2, car_names[p2_model_idx]);
}

// --- Fonction pour lancer le menu de sélection ---
void reset_game_state() {
    lv_obj_add_flag(menu_container, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(win_label, LV_OBJ_FLAG_HIDDEN);
    
    lv_obj_clear_flag(select_container, LV_OBJ_FLAG_HIDDEN);
    current_state = STATE_SELECTION;
}

void update_bar_color(lv_obj_t * bar, float rpm) {
    if (rpm < 80.0) lv_obj_set_style_bg_color(bar, lv_color_hex(0xFFA500), LV_PART_INDICATOR); 
    else if (rpm <= 90.0) lv_obj_set_style_bg_color(bar, lv_color_hex(0x00FF00), LV_PART_INDICATOR); 
    else lv_obj_set_style_bg_color(bar, lv_color_hex(0xFF0000), LV_PART_INDICATOR);
}

// --- Boucle principale du jeu ---
static void game_loop_cb(lv_timer_t * timer)
{
    bool p1_acc = (digitalRead(PIN_P1_ACCEL) == LOW);
    bool p2_acc = (digitalRead(PIN_P2_ACCEL) == LOW);
    bool p1_btn = (digitalRead(PIN_P1_GEAR) == LOW);
    bool p2_btn = (digitalRead(PIN_P2_GEAR) == LOW);
    bool any_button = p1_acc || p2_acc || p1_btn || p2_btn;
    
    if (current_state == STATE_MENU) {
        if (any_button) reset_game_state();
        return; 
    }

    if (current_state == STATE_SELECTION) {
        return; // Le menu tactile gère tout
    }

    if (current_state == STATE_GAMEOVER) {
        if (!any_button) gameover_released = true; 
        if (gameover_released && any_button) reset_game_state();
        // On continue de ralentir l'environnement pour un bel effet de fin
        if(p1_speed_kmh > 0) p1_speed_kmh -= 2.0f;
        if(p2_speed_kmh > 0) p2_speed_kmh -= 2.0f;
        if(p1_speed_kmh < 0) p1_speed_kmh = 0;
        if(p2_speed_kmh < 0) p2_speed_kmh = 0;
    }

    if (current_state == STATE_COUNTDOWN) {
        countdown_frames++;
        if (countdown_frames > 15 && countdown_frames < 120) {
            if (p1_acc || p2_acc) {
                current_state = STATE_GAMEOVER;
                gameover_released = false;
                lv_obj_clear_flag(menu_container, LV_OBJ_FLAG_HIDDEN);
                lv_obj_clear_flag(win_label, LV_OBJ_FLAG_HIDDEN);
                lv_label_set_text(menu_label, "Appuyez sur un bouton\npour REJOUER");
                
                #ifdef ARDUINO
                tone(PIN_BUZZER, 150, 500); 
                #endif
                
                if (p1_acc && !p2_acc) {
                    lv_label_set_text(win_label, "FAUX DEPART J1 !\nJOUEUR 2 GAGNE");
                    lv_obj_set_style_text_color(win_label, lv_color_hex(0x4444FF), LV_PART_MAIN);
                } else if (p2_acc && !p1_acc) {
                    lv_label_set_text(win_label, "FAUX DEPART J2 !\nJOUEUR 1 GAGNE");
                    lv_obj_set_style_text_color(win_label, lv_color_hex(0xFF4444), LV_PART_MAIN);
                } else {
                    lv_label_set_text(win_label, "DOUBLE FAUX DEPART");
                    lv_obj_set_style_text_color(win_label, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
                }
                return;
            }
        }

        if (countdown_frames == 30) {
            lv_obj_set_style_bg_color(lights[0], lv_color_hex(0xFF0000), 0); 
            #ifdef ARDUINO
            tone(PIN_BUZZER, 440, 200);
            #endif
        } else if (countdown_frames == 60) {
            lv_obj_set_style_bg_color(lights[1], lv_color_hex(0xFF0000), 0); 
            #ifdef ARDUINO
            tone(PIN_BUZZER, 440, 200);
            #endif
        } else if (countdown_frames == 90) {
            lv_obj_set_style_bg_color(lights[2], lv_color_hex(0xFF0000), 0); 
            #ifdef ARDUINO
            tone(PIN_BUZZER, 440, 200);
            #endif
        } else if (countdown_frames == 120) {
            for (int i = 0; i < 3; i++) lv_obj_set_style_bg_color(lights[i], lv_color_hex(0x00FF00), 0); 
            #ifdef ARDUINO
            tone(PIN_BUZZER, 880, 500); 
            #endif
            current_state = STATE_PLAYING;
        }
        return; 
    }

    if (current_state == STATE_PLAYING) {
        countdown_frames++;
        if (countdown_frames == 150) lv_obj_add_flag(traffic_light_box, LV_OBJ_FLAG_HIDDEN);

        // --- JOUEUR 1 ---
        if (p1_acc) {
            p1_rpm += RPM_FILL_RATE * p1_rpm_mult;
            if (p1_rpm > 100.0) p1_rpm = 100.0;
        } else {
            p1_rpm -= 2.0; 
            if (p1_rpm < 0.0) p1_rpm = 0.0;
        }

        if (p1_btn && !p1_gear_last) {
            if (p1_rpm < 80.0) {
                p1_rpm -= 50.0; 
                if (p1_rpm < 0.0) p1_rpm = 0.0;
            } else if (p1_gear < MAX_GEAR) {
                p1_gear++;
                if (p1_rpm <= 90.0) p1_rpm_mult = 1.0; 
                else p1_rpm_mult = 0.4; 
                p1_rpm = 0.0; 
            }
            lv_label_set_text_fmt(rpm_title1, "Tr/min - Rap. %d", p1_gear);
        }
        p1_gear_last = p1_btn;

        p1_speed_kmh = (p1_gear - 1) * 40.0f + (p1_rpm / 100.0f) * 40.0f;
        p1_x += p1_speed_kmh * 0.008f; 

        // --- JOUEUR 2 ---
        if (p2_acc) {
            p2_rpm += RPM_FILL_RATE * p2_rpm_mult;
            if (p2_rpm > 100.0) p2_rpm = 100.0;
        } else {
            p2_rpm -= 2.0;
            if (p2_rpm < 0.0) p2_rpm = 0.0;
        }

        if (p2_btn && !p2_gear_last) {
            if (p2_rpm < 80.0) {
                p2_rpm -= 50.0;
                if (p2_rpm < 0.0) p2_rpm = 0.0;
            } else if (p2_gear < MAX_GEAR) {
                p2_gear++;
                if (p2_rpm <= 90.0) p2_rpm_mult = 1.0;
                else p2_rpm_mult = 0.4;
                p2_rpm = 0.0;
            }
            lv_label_set_text_fmt(rpm_title2, "Tr/min - Rap. %d", p2_gear);
        }
        p2_gear_last = p2_btn;

        p2_speed_kmh = (p2_gear - 1) * 40.0f + (p2_rpm / 100.0f) * 40.0f;
        p2_x += p2_speed_kmh * 0.008f;
        
        // --- CONDITIONS DE FIN ---
        if (p1_x + 50 >= FINISH_LINE_X || p2_x + 50 >= FINISH_LINE_X) {
            current_state = STATE_GAMEOVER;
            gameover_released = false; 
            
            lv_obj_clear_flag(menu_container, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(win_label, LV_OBJ_FLAG_HIDDEN);
            lv_label_set_text(menu_label, "Appuyez sur un bouton\npour REJOUER");
            
            if (p1_x > p2_x) {
                lv_label_set_text(win_label, "JOUEUR 1 GAGNE");
                lv_obj_set_style_text_color(win_label, lv_color_hex(0xFF4444), LV_PART_MAIN);
            } else if (p2_x > p1_x) {
                lv_label_set_text(win_label, "JOUEUR 2 GAGNE");
                lv_obj_set_style_text_color(win_label, lv_color_hex(0x4444FF), LV_PART_MAIN);
            } else {
                lv_label_set_text(win_label, "EGALITE !");
                lv_obj_set_style_text_color(win_label, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
            }
        }
    }

    // --- ANIMATION DE L'ENVIRONNEMENT ---
    float avg_speed = (p1_speed_kmh + p2_speed_kmh) / 2.0f;
    
    dash_offset -= avg_speed * 0.2f;
    if (dash_offset <= -100.0f) dash_offset += 100.0f; 
    for (int i = 0; i < NUM_DASHES; i++) {
        lv_obj_set_x(road_dashes[i], (int)dash_offset + (i * 100));
    }

    tree_offset -= avg_speed * 0.1f;
    if (tree_offset <= -160.0f) tree_offset += 160.0f; 
    for (int i = 0; i < NUM_TREES; i++) {
        lv_obj_set_x(trees[i], (int)tree_offset + (i * 160));
    }

    // --- MISE A JOUR DES VISUELS HUD ---
    lv_bar_set_value(rpm_bar1, (int)p1_rpm, LV_ANIM_OFF);
    lv_bar_set_value(rpm_bar2, (int)p2_rpm, LV_ANIM_OFF);
    update_bar_color(rpm_bar1, p1_rpm);
    update_bar_color(rpm_bar2, p2_rpm);

    lv_label_set_text_fmt(speed_label1, "%d Km/h", (int)p1_speed_kmh);
    lv_label_set_text_fmt(speed_label2, "%d Km/h", (int)p2_speed_kmh);

    lv_obj_set_x(car1, (int)p1_x);
    lv_obj_set_x(car2, (int)p2_x);
}

void initGame()
{
    // Ciel et route
    lv_obj_set_style_bg_color(lv_screen_active(), lv_color_hex(0x333333), LV_PART_MAIN);
    lv_obj_remove_flag(lv_screen_active(), LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t * sky = lv_obj_create(lv_screen_active());
    lv_obj_set_size(sky, 480, 80);
    lv_obj_align(sky, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(sky, lv_color_hex(0x87CEEB), 0); // Bleu ciel
    lv_obj_set_style_border_width(sky, 0, 0);
    lv_obj_remove_flag(sky, LV_OBJ_FLAG_SCROLLABLE);

    // Création du décor
    for(int i = 0; i < NUM_TREES; i++) {
        trees[i] = lv_obj_create(lv_screen_active());
        lv_obj_set_size(trees[i], 40, 40);
        lv_obj_align(trees[i], LV_ALIGN_TOP_LEFT, i * 160, 40);
        lv_obj_set_style_bg_color(trees[i], lv_color_hex(0x228B22), 0); 
        lv_obj_set_style_radius(trees[i], 10, 0);
        lv_obj_set_style_border_width(trees[i], 0, 0);
        lv_obj_remove_flag(trees[i], LV_OBJ_FLAG_SCROLLABLE);
    }

    // --- Ligne d'arrivée FIXE - Damier ---
    finish_line_container = lv_obj_create(lv_screen_active());
    lv_obj_set_size(finish_line_container, 30, 272); 
    lv_obj_align(finish_line_container, LV_ALIGN_LEFT_MID, FINISH_LINE_X, 0);    
    lv_obj_set_style_bg_color(finish_line_container, lv_color_hex(0x000000), 0); 
    lv_obj_set_style_border_width(finish_line_container, 0, 0);
    
    lv_obj_set_style_pad_all(finish_line_container, 0, 0);
    lv_obj_remove_flag(finish_line_container, LV_OBJ_FLAG_SCROLLABLE);

    int square_size = 10;
    int num_cols = 3;
    int num_rows = 272 / square_size + 1; 
    for (int r = 0; r < num_rows; r++) {
        for (int c = 0; c < num_cols; c++) {
            lv_obj_t * square = lv_obj_create(finish_line_container);
            lv_obj_set_size(square, square_size, square_size);
            lv_obj_align(square, LV_ALIGN_TOP_LEFT, c * square_size, r * square_size);
            lv_obj_set_style_border_width(square, 0, 0);
            lv_obj_set_style_radius(square, 0, 0); 
            lv_obj_remove_flag(square, LV_OBJ_FLAG_SCROLLABLE);

            if ((r + c) % 2 == 0) {
                lv_obj_set_style_bg_color(square, lv_color_hex(0xFFFFFF), 0);
            } else {
                lv_obj_set_style_bg_color(square, lv_color_hex(0x000000), 0);
            }
        }
    }

    // Création des bandes blanches (route)
    for(int i = 0; i < NUM_DASHES; i++) {
        road_dashes[i] = lv_obj_create(lv_screen_active());
        lv_obj_set_size(road_dashes[i], 50, 4);
        lv_obj_align(road_dashes[i], LV_ALIGN_LEFT_MID, i * 100, 10);
        lv_obj_set_style_bg_color(road_dashes[i], lv_color_hex(0xFFFFFF), 0);
        lv_obj_set_style_border_width(road_dashes[i], 0, 0);
        lv_obj_remove_flag(road_dashes[i], LV_OBJ_FLAG_SCROLLABLE);
    }

    // --- INSTANCIATION DES VOITURES ---
    car1 = lv_image_create(lv_screen_active());
    lv_image_set_src(car1, car_models[p1_model_idx]); 
    lv_obj_align(car1, LV_ALIGN_LEFT_MID, 20, -30);
    car2 = lv_image_create(lv_screen_active());
    lv_image_set_src(car2, car_models[p2_model_idx]); 
    lv_obj_align(car2, LV_ALIGN_LEFT_MID, 20, 50); 

    // --- FEU TRICOLORE ---
    traffic_light_box = lv_obj_create(lv_screen_active());
    lv_obj_set_size(traffic_light_box, 110, 40);
    lv_obj_align(traffic_light_box, LV_ALIGN_CENTER, 0, 10);
    lv_obj_set_style_bg_color(traffic_light_box, lv_color_hex(0x222222), 0);
    lv_obj_set_style_border_color(traffic_light_box, lv_color_hex(0x555555), 0);
    lv_obj_set_style_border_width(traffic_light_box, 2, 0);
    
    lv_obj_set_style_pad_all(traffic_light_box, 0, 0);
    lv_obj_add_flag(traffic_light_box, LV_OBJ_FLAG_HIDDEN); 
    lv_obj_remove_flag(traffic_light_box, LV_OBJ_FLAG_SCROLLABLE);

    for (int i = 0; i < 3; i++) {
        lights[i] = lv_obj_create(traffic_light_box);
        lv_obj_set_size(lights[i], 24, 24);
        lv_obj_align(lights[i], LV_ALIGN_LEFT_MID, 9 + (i * 34), 0);
        lv_obj_set_style_radius(lights[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(lights[i], lv_color_hex(0x440000), 0);
        lv_obj_set_style_border_width(lights[i], 0, 0);
        lv_obj_remove_flag(lights[i], LV_OBJ_FLAG_SCROLLABLE);
    }

    // --- INTERFACE HUD ---
    rpm_bar1 = lv_bar_create(lv_screen_active());
    lv_obj_set_size(rpm_bar1, 120, 15);
    lv_obj_align(rpm_bar1, LV_ALIGN_TOP_LEFT, 10, 40);
    lv_bar_set_range(rpm_bar1, 0, 100);
    lv_bar_set_value(rpm_bar1, 0, LV_ANIM_OFF);
    lv_obj_set_style_radius(rpm_bar1, 2, LV_PART_MAIN);
    lv_obj_set_style_radius(rpm_bar1, 2, LV_PART_INDICATOR);
    
    rpm_title1 = lv_label_create(lv_screen_active());
    lv_label_set_text(rpm_title1, "Tr/min - Rap. 1");
    lv_obj_set_style_text_color(rpm_title1, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(rpm_title1, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_align_to(rpm_title1, rpm_bar1, LV_ALIGN_OUT_TOP_LEFT, 0, -2);

    speed_label1 = lv_label_create(lv_screen_active());
    lv_label_set_text(speed_label1, "0 Km/h");
    lv_obj_set_style_text_color(speed_label1, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(speed_label1, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_align_to(speed_label1, rpm_bar1, LV_ALIGN_OUT_RIGHT_MID, 10, 0);

    rpm_bar2 = lv_bar_create(lv_screen_active());
    lv_obj_set_size(rpm_bar2, 120, 15);
    lv_obj_align(rpm_bar2, LV_ALIGN_BOTTOM_LEFT, 10, -25);
    lv_bar_set_range(rpm_bar2, 0, 100);
    lv_bar_set_value(rpm_bar2, 0, LV_ANIM_OFF);
    lv_obj_set_style_radius(rpm_bar2, 2, LV_PART_MAIN);
    lv_obj_set_style_radius(rpm_bar2, 2, LV_PART_INDICATOR);
    
    rpm_title2 = lv_label_create(lv_screen_active());
    lv_label_set_text(rpm_title2, "Tr/min - Rap. 1");
    lv_obj_set_style_text_color(rpm_title2, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(rpm_title2, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_align_to(rpm_title2, rpm_bar2, LV_ALIGN_OUT_TOP_LEFT, 0, -2);

    speed_label2 = lv_label_create(lv_screen_active());
    lv_label_set_text(speed_label2, "0 Km/h");
    lv_obj_set_style_text_color(speed_label2, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_set_style_text_font(speed_label2, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_obj_align_to(speed_label2, rpm_bar2, LV_ALIGN_OUT_RIGHT_MID, 10, 0);

    int percentages[] = {0, 20, 40, 60, 80, 90, 100};
    for (int p : percentages) {
        lv_obj_t * tick = lv_obj_create(lv_screen_active());
        int tick_w = (p == 80 || p == 90) ? 2 : 1;
        int tick_h = (p == 80 || p == 90) ? 6 : 4;
        lv_obj_set_size(tick, tick_w, tick_h);
        lv_obj_set_style_bg_color(tick, (p == 80 || p == 90) ? lv_color_hex(0x00FF00) : lv_color_hex(0xAAAAAA), 0);
        lv_obj_set_style_border_width(tick, 0, 0);
        lv_obj_remove_flag(tick, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_align_to(tick, rpm_bar1, LV_ALIGN_OUT_BOTTOM_LEFT, (120 * p) / 100, 2);
    }
    for (int p : percentages) {
        lv_obj_t * tick = lv_obj_create(lv_screen_active());
        int tick_w = (p == 80 || p == 90) ? 2 : 1;
        int tick_h = (p == 80 || p == 90) ? 6 : 4;
        lv_obj_set_size(tick, tick_w, tick_h);
        lv_obj_set_style_bg_color(tick, (p == 80 || p == 90) ? lv_color_hex(0x00FF00) : lv_color_hex(0xAAAAAA), 0);
        lv_obj_set_style_border_width(tick, 0, 0);
        lv_obj_remove_flag(tick, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_align_to(tick, rpm_bar2, LV_ALIGN_OUT_BOTTOM_LEFT, (120 * p) / 100, 2);
    }

    // =========================================================
    // MENU DE SÉLECTION DES VÉHICULES (TACTILE)
    // =========================================================
    select_container = lv_obj_create(lv_screen_active());
    lv_obj_set_size(select_container, 480, 272);
    lv_obj_center(select_container);
    lv_obj_set_style_bg_color(select_container, lv_color_hex(0x1A1A1A), 0);
    lv_obj_set_style_border_width(select_container, 0, 0);
    lv_obj_remove_flag(select_container, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(select_container, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t * sel_title = lv_label_create(select_container);
    lv_label_set_text(sel_title, "CHOIX DES VEHICULES");
    lv_obj_set_style_text_color(sel_title, lv_color_hex(0x00FF00), 0);
    lv_obj_set_style_text_font(sel_title, &lv_font_montserrat_20, 0);
    lv_obj_align(sel_title, LV_ALIGN_TOP_MID, 0, 0);

    // --- Colonne JOUEUR 1 ---
    lv_obj_t * lbl_j1 = lv_label_create(select_container);
    lv_label_set_text(lbl_j1, "JOUEUR 1");
    lv_obj_set_style_text_color(lbl_j1, lv_color_hex(0xFF4444), 0);
    lv_obj_align(lbl_j1, LV_ALIGN_CENTER, -120, -90);

    lv_obj_t * btn_up1 = lv_button_create(select_container);
    lv_obj_set_size(btn_up1, 60, 40);
    lv_obj_align(btn_up1, LV_ALIGN_CENTER, -120, -50);
    lv_obj_t * t_up1 = lv_label_create(btn_up1); 
    lv_label_set_text(t_up1, LV_SYMBOL_UP); 
    lv_obj_center(t_up1);
    lv_obj_add_event_cb(btn_up1, select_event_cb, LV_EVENT_CLICKED, (void*)1);

    img_preview1 = lv_image_create(select_container);
    lv_image_set_src(img_preview1, car_models[p1_model_idx]);
    lv_obj_align(img_preview1, LV_ALIGN_CENTER, -120, 0);

    lv_obj_t * btn_down1 = lv_button_create(select_container);
    lv_obj_set_size(btn_down1, 60, 40);
    lv_obj_align(btn_down1, LV_ALIGN_CENTER, -120, 50);
    lv_obj_t * t_down1 = lv_label_create(btn_down1); 
    lv_label_set_text(t_down1, LV_SYMBOL_DOWN); 
    lv_obj_center(t_down1);
    lv_obj_add_event_cb(btn_down1, select_event_cb, LV_EVENT_CLICKED, (void*)2);

    lbl_name1 = lv_label_create(select_container);
    lv_label_set_text(lbl_name1, car_names[p1_model_idx]);
    lv_obj_set_style_text_color(lbl_name1, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(lbl_name1, LV_ALIGN_CENTER, -120, 90);

    // --- Colonne JOUEUR 2 ---
    lv_obj_t * lbl_j2 = lv_label_create(select_container);
    lv_label_set_text(lbl_j2, "JOUEUR 2");
    lv_obj_set_style_text_color(lbl_j2, lv_color_hex(0x4444FF), 0);
    lv_obj_align(lbl_j2, LV_ALIGN_CENTER, 120, -90);

    lv_obj_t * btn_up2 = lv_button_create(select_container);
    lv_obj_set_size(btn_up2, 60, 40);
    lv_obj_align(btn_up2, LV_ALIGN_CENTER, 120, -50);
    lv_obj_t * t_up2 = lv_label_create(btn_up2); 
    lv_label_set_text(t_up2, LV_SYMBOL_UP); 
    lv_obj_center(t_up2);
    lv_obj_add_event_cb(btn_up2, select_event_cb, LV_EVENT_CLICKED, (void*)3);

    img_preview2 = lv_image_create(select_container);
    lv_image_set_src(img_preview2, car_models[p2_model_idx]);
    lv_obj_align(img_preview2, LV_ALIGN_CENTER, 120, 0);

    lv_obj_t * btn_down2 = lv_button_create(select_container);
    lv_obj_set_size(btn_down2, 60, 40);
    lv_obj_align(btn_down2, LV_ALIGN_CENTER, 120, 50);
    lv_obj_t * t_down2 = lv_label_create(btn_down2); 
    lv_label_set_text(t_down2, LV_SYMBOL_DOWN); 
    lv_obj_center(t_down2);
    lv_obj_add_event_cb(btn_down2, select_event_cb, LV_EVENT_CLICKED, (void*)4);

    lbl_name2 = lv_label_create(select_container);
    lv_label_set_text(lbl_name2, car_names[p2_model_idx]);
    lv_obj_set_style_text_color(lbl_name2, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(lbl_name2, LV_ALIGN_CENTER, 120, 90);

    // --- Bouton Central Ready ---
    lv_obj_t * btn_ready = lv_button_create(select_container);
    lv_obj_set_size(btn_ready, 100, 50);
    lv_obj_set_style_bg_color(btn_ready, lv_color_hex(0x228B22), 0); 
    lv_obj_align(btn_ready, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_obj_t * t_ready = lv_label_create(btn_ready);
    lv_label_set_text(t_ready, "READY!");
    lv_obj_set_style_text_font(t_ready, &lv_font_montserrat_18, 0);
    lv_obj_center(t_ready);
    lv_obj_add_event_cb(btn_ready, select_event_cb, LV_EVENT_CLICKED, (void*)5);


    // =========================================================
    // ECRAN D'ACCUEIL / GAMEOVER
    // =========================================================
    menu_container = lv_obj_create(lv_screen_active());
    lv_obj_set_size(menu_container, 480, 272);
    lv_obj_center(menu_container);
    lv_obj_set_style_bg_color(menu_container, lv_color_hex(0x111111), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(menu_container, 220, LV_PART_MAIN);
    lv_obj_set_style_border_width(menu_container, 0, LV_PART_MAIN);
    lv_obj_remove_flag(menu_container, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(menu_container, LV_OBJ_FLAG_CLICKABLE); 
    lv_obj_add_event_cb(menu_container, menu_click_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t * logo_container = lv_obj_create(menu_container);
    lv_obj_set_size(logo_container, 200, 60); 
    lv_obj_align(logo_container, LV_ALIGN_TOP_MID, 0, 20); 
    lv_obj_set_style_bg_opa(logo_container, 0, 0);
    lv_obj_set_style_border_width(logo_container, 0, 0);
    lv_obj_remove_flag(logo_container, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t * logo_run_race_outline = lv_label_create(logo_container);
    lv_label_set_text(logo_run_race_outline, "RUN RACE");
    lv_obj_set_style_text_color(logo_run_race_outline, lv_color_hex(0x00FF00), LV_PART_MAIN); 
    lv_obj_set_style_text_font(logo_run_race_outline, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_align(logo_run_race_outline, LV_ALIGN_CENTER, 2, 2); 

    lv_obj_t * logo_run_race_text = lv_label_create(logo_container);
    lv_label_set_text(logo_run_race_text, "RUN RACE");
    lv_obj_set_style_text_color(logo_run_race_text, lv_color_hex(0xFFFFFF), LV_PART_MAIN); 
    lv_obj_set_style_text_font(logo_run_race_text, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_align(logo_run_race_text, LV_ALIGN_CENTER, 0, 0); 

    win_label = lv_label_create(menu_container);
    lv_obj_set_style_text_font(win_label, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_set_style_text_align(win_label, LV_TEXT_ALIGN_CENTER, 0); 
    lv_obj_align(win_label, LV_ALIGN_CENTER, 0, 0); 
    lv_obj_add_flag(win_label, LV_OBJ_FLAG_HIDDEN);

    menu_label = lv_label_create(menu_container);
    lv_label_set_text(menu_label, "- Ne demarrez pas avant le feu VERT !\n- Maintenez pour accelerer(bouton bleu)\n- Passez la vitesse au VERT (bouton jaune)\n\nAppuyez pour commencer");
    lv_obj_set_style_text_align(menu_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_style_text_color(menu_label, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    lv_obj_align(menu_label, LV_ALIGN_BOTTOM_MID, 0, -15); 

    // Cadence ~30 FPS
    lv_timer_create(game_loop_cb, 33, NULL);
}

void mySetup()
{
    pinMode(PIN_P1_ACCEL, INPUT_PULLUP);
    pinMode(PIN_P1_GEAR, INPUT_PULLUP);
    pinMode(PIN_P2_ACCEL, INPUT_PULLUP);
    pinMode(PIN_P2_GEAR, INPUT_PULLUP);
    pinMode(PIN_BUZZER, OUTPUT); 

    initGame();
}

void loop() {}

void myTask(void *pvParameters)
{
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000)); 
    }
}

#else
#include "app_hal.h"
#include <cstdio>

int main(void)
{
  printf("LVGL Simulator\n");
  fflush(stdout);
  lv_init();
  hal_setup();
  hal_loop();
  return 0;
}
#endif