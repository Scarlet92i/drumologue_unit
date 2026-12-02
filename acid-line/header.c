/**
 *  @file header.c
 *  @brief Acid Line - basse acid façon 303 pour piste multi engine du drumlogue
 */

#include "unit.h"

const __unit_header unit_header_t unit_header = {
    .header_size = sizeof(unit_header_t),
    .target = UNIT_TARGET_PLATFORM | k_unit_module_synth,
    .api = UNIT_API_VERSION,
    .dev_id = 0x4C44534EU,      // même identifiant développeur que LFO Lead
    .unit_id = 0x2U,            // unique pour chaque synthé de ce développeur
    .version = 0x00010000U,     // v1.0.0
    .name = "Acid Line",
    .num_presets = 12,
    .num_params = 15,
    .params = {
        // Format: min, max, center, default, type, frac, frac_mode, reserved, name

        // Page 1 : le cœur du son acid
        {0, 100, 0, 35, k_unit_param_type_percent, 0, 0, 0, {"CUTOFF"}},
        {0, 100, 0, 70, k_unit_param_type_percent, 0, 0, 0, {"RESO"}},
        {0, 100, 0, 60, k_unit_param_type_percent, 0, 0, 0, {"ENV MOD"}},
        {0, 100, 0, 40, k_unit_param_type_percent, 0, 0, 0, {"DECAY"}},

        // Page 2 : oscillateur, accent, saturation
        {-24, 24, 0, 0, k_unit_param_type_semi, 0, 0, 0, {"PITCH"}},
        {0, 1, 0, 0, k_unit_param_type_strings, 0, 0, 0, {"WAVE"}},
        {0, 100, 0, 60, k_unit_param_type_percent, 0, 0, 0, {"ACCENT"}},
        {0, 100, 0, 30, k_unit_param_type_percent, 0, 0, 0, {"DRIVE"}},

        // Page 3 : slide, reverb, LFO sur le filtre
        {0, 100, 0, 40, k_unit_param_type_percent, 0, 0, 0, {"SLIDE"}},
        {0, 100, 0, 10, k_unit_param_type_percent, 0, 0, 0, {"REVERB"}},
        {0, 100, 0, 40, k_unit_param_type_percent, 0, 0, 0, {"LFO RATE"}},
        {0, 100, 0, 0, k_unit_param_type_percent, 0, 0, 0, {"LFO DEPTH"}},

        // Page 4
        {0, 3, 0, 1, k_unit_param_type_strings, 0, 0, 0, {"LFO WAVE"}},
        {0, 100, 0, 50, k_unit_param_type_percent, 0, 0, 0, {"REV SIZE"}},
        {0, 100, 0, 80, k_unit_param_type_percent, 0, 0, 0, {"VOLUME"}},
        {0, 0, 0, 0, k_unit_param_type_none, 0, 0, 0, {""}},

        // Pages 5 et 6 : inutilisées
        {0, 0, 0, 0, k_unit_param_type_none, 0, 0, 0, {""}},
        {0, 0, 0, 0, k_unit_param_type_none, 0, 0, 0, {""}},
        {0, 0, 0, 0, k_unit_param_type_none, 0, 0, 0, {""}},
        {0, 0, 0, 0, k_unit_param_type_none, 0, 0, 0, {""}},
        {0, 0, 0, 0, k_unit_param_type_none, 0, 0, 0, {""}},
        {0, 0, 0, 0, k_unit_param_type_none, 0, 0, 0, {""}},
        {0, 0, 0, 0, k_unit_param_type_none, 0, 0, 0, {""}},
        {0, 0, 0, 0, k_unit_param_type_none, 0, 0, 0, {""}}}};
