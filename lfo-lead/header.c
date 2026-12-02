/**
 *  @file header.c
 *  @brief LFO Lead - synthé lead mono pour piste multi engine du drumlogue
 */

#include "unit.h"

const __unit_header unit_header_t unit_header = {
    .header_size = sizeof(unit_header_t),
    .target = UNIT_TARGET_PLATFORM | k_unit_module_synth,
    .api = UNIT_API_VERSION,
    .dev_id = 0x4C44534EU,      // identifiant développeur (à personnaliser si tu publies l'unité)
    .unit_id = 0x1U,
    .version = 0x00010100U,     // v1.1.0 (ajout des presets)
    .name = "LFO Lead",
    .num_presets = 13,
    .num_params = 16,
    .params = {
        // Format: min, max, center, default, type, frac, frac_mode, reserved, name

        // Page 1 : les 4 potards principaux
        {-24, 24, 0, 0, k_unit_param_type_semi, 0, 0, 0, {"PITCH"}},
        {0, 100, 0, 40, k_unit_param_type_percent, 0, 0, 0, {"DECAY"}},
        {0, 100, 0, 20, k_unit_param_type_percent, 0, 0, 0, {"DRIVE"}},
        {0, 100, 0, 25, k_unit_param_type_percent, 0, 0, 0, {"REVERB"}},

        // Page 2 : oscillateur et filtre
        {0, 3, 0, 0, k_unit_param_type_strings, 0, 0, 0, {"WAVE"}},
        {0, 100, 0, 70, k_unit_param_type_percent, 0, 0, 0, {"CUTOFF"}},
        {0, 100, 0, 20, k_unit_param_type_percent, 0, 0, 0, {"RESO"}},
        {0, 100, 0, 0, k_unit_param_type_percent, 0, 0, 0, {"GLIDE"}},

        // Page 3 : LFO 1 (vibrato sur le pitch) et LFO 2 (sur le filtre)
        {0, 100, 0, 55, k_unit_param_type_percent, 0, 0, 0, {"VIB RATE"}},
        {0, 100, 0, 30, k_unit_param_type_percent, 0, 0, 0, {"VIB DEPTH"}},
        {0, 100, 0, 30, k_unit_param_type_percent, 0, 0, 0, {"FLT RATE"}},
        {0, 100, 0, 0, k_unit_param_type_percent, 0, 0, 0, {"FLT DEPTH"}},

        // Page 4 : formes des LFO, taille de la reverb, volume
        {0, 3, 0, 0, k_unit_param_type_strings, 0, 0, 0, {"VIB WAVE"}},
        {0, 3, 0, 1, k_unit_param_type_strings, 0, 0, 0, {"FLT WAVE"}},
        {0, 100, 0, 60, k_unit_param_type_percent, 0, 0, 0, {"REV SIZE"}},
        {0, 100, 0, 85, k_unit_param_type_percent, 0, 0, 0, {"VOLUME"}},

        // Pages 5 et 6 : inutilisées
        {0, 0, 0, 0, k_unit_param_type_none, 0, 0, 0, {""}},
        {0, 0, 0, 0, k_unit_param_type_none, 0, 0, 0, {""}},
        {0, 0, 0, 0, k_unit_param_type_none, 0, 0, 0, {""}},
        {0, 0, 0, 0, k_unit_param_type_none, 0, 0, 0, {""}},
        {0, 0, 0, 0, k_unit_param_type_none, 0, 0, 0, {""}},
        {0, 0, 0, 0, k_unit_param_type_none, 0, 0, 0, {""}},
        {0, 0, 0, 0, k_unit_param_type_none, 0, 0, 0, {""}},
        {0, 0, 0, 0, k_unit_param_type_none, 0, 0, 0, {""}}}};
