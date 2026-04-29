#include "engine/render/assets.hpp"
#include "engine/common/common.hpp"

const std::array<std::string, texture_count> texture_paths = {
    textures_path("invaders/blue_1.png"),
    textures_path("invaders/grey_dead.png"),
    textures_path("towers/tower01.png"),
    textures_path("towers/tower04.png"),
    textures_path("towers/tower05.png"),
    textures_path("projectiles/small_dart.png"),
    textures_path("projectiles/projectile_1.png"),
    textures_path("projectiles/sword.png"),
    textures_path("crosshair/crosshair_red.png"),
    textures_path("crosshair/crosshair_green.png"),

    textures_path("characters/prototype_character_standing_no_background.png"),

    textures_path("characters/prototype_character_running_1.png"),
    textures_path("characters/prototype_character_running_2.png"),
    textures_path("characters/prototype_character_running_3.png"),
    textures_path("characters/prototype_character_running_4.png"),
    textures_path("characters/prototype_character_running_5.png"),
    textures_path("characters/prototype_character_running_6.png"),
    textures_path("characters/prototype_character_running_7.png"),

    textures_path("characters/prototype_character_walking_aiming_1.png"),
    textures_path("characters/prototype_character_walking_aiming_2.png"),
    textures_path("characters/prototype_character_walking_aiming_3.png"),

    textures_path("enemies/prototype/prototype_enemy_standing.png"),
    textures_path("enemies/prototype/prototype_enemy_walking_1.png"),
    textures_path("enemies/prototype/prototype_enemy_walking_2.png"),
    textures_path("enemies/prototype/prototype_enemy_walking_3.png"),
    textures_path("enemies/prototype/prototype_enemy_walking_4.png"),
    textures_path("enemies/prototype/prototype_enemy_walking_5.png"),
    textures_path("invaders/blue_1.png"),
    textures_path("invaders/blue_3.png"),

    textures_path("characters/prototype_character_aiming.png"),

    textures_path("characters/prototype_character_attacked.png"),

    textures_path("characters/prototype_character_death_1.png"),
    textures_path("characters/prototype_character_death_2.png"),
    textures_path("characters/prototype_character_death_3.png"),
    textures_path("characters/prototype_character_death_4.png"),

    textures_path("characters/prototype_character_dodge.png"),
    textures_path("characters/prototype_character_jump.png"),

    textures_path("characters/prototype_character_execution.png"),

    textures_path("characters/prototype_character_ultimate_skill_1.png"),
    textures_path("characters/prototype_character_ultimate_skill_2.png"),
    textures_path("characters/prototype_character_ultimate_skill_3.png"),

    textures_path("characters/prototype_character_e_skill_1.png"),
    textures_path("characters/prototype_character_e_skill_2.png"),
    textures_path("characters/prototype_character_e_skill_3.png"),
    textures_path("characters/prototype_character_e_skill_4.png"),

    textures_path("characters/character_file.png"),
    textures_path("characters/mzcy_head.jpg"),
    textures_path("characters/mzcy_head.jpg"),
    textures_path("characters/yingxuan.png"),

    textures_path("characters/character_1/fence_standing.png"),

    textures_path("characters/character_1/fence_running_1.png"),
    textures_path("characters/character_1/fence_running_2.png"),
    textures_path("characters/character_1/fence_running_3.png"),
    textures_path("characters/character_1/fence_running_4.png"),
    textures_path("characters/character_1/fence_running_5.png"),
    textures_path("characters/character_1/fence_running_6.png"),
    textures_path("characters/character_1/fence_running_7.png"),

    textures_path("characters/character_1/fence_aiming_pistol.png"),
    textures_path("characters/character_1/fence_aiming_pistol_walking_1.png"),
    textures_path("characters/character_1/fence_aiming_pistol_walking_2.png"),
    textures_path("characters/character_1/fence_aiming_pistol_walking_3.png"),
    textures_path("characters/character_1/fence_aiming_pistol_walking_4.png"),

    textures_path("characters/character_1/fence_aiming_shotgun.png"),
    textures_path("characters/character_1/fence_aiming_shotgun_walking_1.png"),
    textures_path("characters/character_1/fence_aiming_shotgun_walking_2.png"),
    textures_path("characters/character_1/fence_aiming_shotgun_walking_3.png"),
    textures_path("characters/character_1/fence_aiming_shotgun_walking_4.png"),

    textures_path("characters/character_1/fence_aiming_magnum.png"),
    textures_path("characters/character_1/fence_aiming_magnum_walking_1.png"),
    textures_path("characters/character_1/fence_aiming_magnum_walking_2.png"),
    textures_path("characters/character_1/fence_aiming_magnum_walking_3.png"),
    textures_path("characters/character_1/fence_aiming_magnum_walking_4.png"),

    textures_path("characters/character_1/fence_attacked.png"),
    textures_path("characters/character_1/fence_dodge.png"),
    textures_path("characters/character_1/fence_jump.png"),
    textures_path("characters/character_1/fence_execution.png"),

    textures_path("characters/character_1/fence_e_skill_1.png"),
    textures_path("characters/character_1/fence_e_skill_2.png"),
    textures_path("characters/character_1/fence_e_skill_3.png"),
    textures_path("characters/character_1/fence_e_skill_4.png"),
    textures_path("characters/character_1/fence_e_skill_5.png"),

    textures_path("characters/character_1/fence_ultimate_skill_1.png"),
    textures_path("characters/character_1/fence_ultimate_skill_2.png"),
    textures_path("characters/character_1/fence_ultimate_skill_3.png"),

    textures_path("characters/character_1/fence_reloading_1.png"),
    textures_path("characters/character_1/fence_reloading_2.png"),
    textures_path("characters/character_1/fence_reloading_3.png"),

    textures_path("characters/character_1/fence_shooting.png"),
    textures_path("characters/character_1/fence_shooting_running_1.png"),
    textures_path("characters/character_1/fence_shooting_running_2.png"),
    textures_path("characters/character_1/fence_shooting_running_3.png"),
    textures_path("characters/character_1/fence_shooting_running_4.png"),
    textures_path("characters/character_1/fence_shooting_running_5.png"),
    textures_path("characters/character_1/fence_shooting_running_6.png"),

    textures_path("characters/character_1/fence_break_container.png"),

    textures_path("characters/character_2/yingxuan_standing.png"),

    textures_path("characters/character_2/yingxuan_running_1.png"),
    textures_path("characters/character_2/yingxuan_running_2.png"),
    textures_path("characters/character_2/yingxuan_running_3.png"),
    textures_path("characters/character_2/yingxuan_running_4.png"),
    textures_path("characters/character_2/yingxuan_running_5.png"),
    textures_path("characters/character_2/yingxuan_running_6.png"),
    textures_path("characters/character_2/yingxuan_running_7.png"),

    textures_path("characters/character_2/yingxuan_aiming_pistol.png"),
    textures_path("characters/character_2/yingxuan_aiming_pistol_walking_1.png"),
    textures_path("characters/character_2/yingxuan_aiming_pistol_walking_2.png"),
    textures_path("characters/character_2/yingxuan_aiming_pistol_walking_3.png"),
    textures_path("characters/character_2/yingxuan_aiming_pistol_walking_4.png"),

    textures_path("characters/character_2/yingxuan_aiming_shotgun.png"),
    textures_path("characters/character_2/yingxuan_aiming_shotgun_walking_1.png"),
    textures_path("characters/character_2/yingxuan_aiming_shotgun_walking_2.png"),
    textures_path("characters/character_2/yingxuan_aiming_shotgun_walking_3.png"),
    textures_path("characters/character_2/yingxuan_aiming_shotgun_walking_4.png"),

    textures_path("characters/character_2/yingxuan_aiming_magnum.png"),
    textures_path("characters/character_2/yingxuan_aiming_magnum_walking_1.png"),
    textures_path("characters/character_2/yingxuan_aiming_magnum_walking_2.png"),
    textures_path("characters/character_2/yingxuan_aiming_magnum_walking_3.png"),
    textures_path("characters/character_2/yingxuan_aiming_magnum_walking_4.png"),

    textures_path("characters/character_2/yingxuan_attacked.png"),
    textures_path("characters/character_2/yingxuan_dodge_1.png"),
    textures_path("characters/character_2/yingxuan_dodge_2.png"),
    textures_path("characters/character_2/yingxuan_dodge_3.png"),
    textures_path("characters/character_2/yingxuan_dodge_4.png"),
    textures_path("characters/character_2/yingxuan_jump.png"),
    textures_path("characters/character_2/yingxuan_execution_1.png"),
    textures_path("characters/character_2/yingxuan_execution_2.png"),
    textures_path("characters/character_2/yingxuan_execution_3.png"),
    textures_path("characters/character_2/yingxuan_execution_4.png"),
    textures_path("characters/character_2/yingxuan_execution_5.png"),

    textures_path("characters/character_2/yingxuan_e_skill_1.png"),
    textures_path("characters/character_2/yingxuan_e_skill_2.png"),
    textures_path("characters/character_2/yingxuan_e_skill_3.png"),
    textures_path("characters/character_2/yingxuan_e_skill_4.png"),
    textures_path("characters/character_2/yingxuan_e_skill_5.png"),

    textures_path("characters/character_2/yingxuan_ultimate_skill_1.png"),
    textures_path("characters/character_2/yingxuan_ultimate_skill_2.png"),
    textures_path("characters/character_2/yingxuan_ultimate_skill_3.png"),

    textures_path("characters/character_2/yingxuan_reloading_1.png"),
    textures_path("characters/character_2/yingxuan_reloading_2.png"),
    textures_path("characters/character_2/yingxuan_reloading_3.png"),
    textures_path("characters/character_2/yingxuan_reloading_4.png"),

    textures_path("characters/character_2/yingxuan_shooting.png"),
    textures_path("characters/character_2/yingxuan_shooting_running_1.png"),
    textures_path("characters/character_2/yingxuan_shooting_running_2.png"),
    textures_path("characters/character_2/yingxuan_shooting_running_3.png"),
    textures_path("characters/character_2/yingxuan_shooting_running_4.png"),
    textures_path("characters/character_2/yingxuan_shooting_running_5.png"),
    textures_path("characters/character_2/yingxuan_shooting_running_6.png"),

    textures_path("characters/character_2/yingxuan_break_container.png"),

    textures_path("ui/tutorial_1.png"),
    textures_path("ui/tutorial_2.png"),
    textures_path("ui/tutorial_3.png"),
    textures_path("ui/tutorial_4.png"),
    textures_path("ui/tutorial_5.png"),
    textures_path("ui/tutorial_6.png"),
    textures_path("ui/tutorial_7.png"),
    textures_path("ui/tutorial_8.png"),
    textures_path("ui/tutorial_9.png"),
    textures_path("ui/tutorial_10.png"),
    textures_path("ui/tutorial_11.png"),
    textures_path("ui/tutorial_12.png"),

    textures_path("hit_effect/hit_effect.png"),
    textures_path("hit_effect/hit_effect_precision.png"),
    textures_path("hit_effect/hit_effect_headshot.png"),
    textures_path("effects/shield.png"),

    textures_path("enemies/prototype/prototype_enemy_stun_hit.png"),
    textures_path("enemies/prototype/prototype_enemy_stun_weak.png"),

    textures_path("enemies/prototype/prototype_enemy_attacked.png"),
    textures_path("enemies/prototype/prototype_enemy_dead.png"),

    textures_path("items/gold.png"),
    textures_path("items/ammo.png"),
    textures_path("items/pill.png"),
    textures_path("items/woodbox.png"),
    textures_path("ui/gameover.png"), 
    
    textures_path("ui/start_screenbackground1.jpg"),
    textures_path("ui/title.png"),
    textures_path("ui/white.png"),
    textures_path("ui/gray.png"),
    textures_path("ui/highlight.png"),
    textures_path("ui/red.png"),
    textures_path("ui/black_50.png"),
    textures_path("ui/panel_dark.png"),

    textures_path("ground/ground_1.png"),
    textures_path("ground/ground_base.png"),

    backgrounds_path("base.png"),
    backgrounds_path("scene1_far.png"),
    backgrounds_path("scene1_middle.png"),
    backgrounds_path("scene1_close.png"),

    textures_path("items/Rapid_Cycling_Core.png"),
    textures_path("items/Overdrive_Catalyst.png"),
    textures_path("items/Fortified_Marrow_Node.png"),
    textures_path("items/HomewardBone.png"),

    textures_path("readable_doc/weapon_1.png"),
    textures_path("readable_doc/weapon_2.png"),
    textures_path("readable_doc/weapon_3.png"),
    textures_path("readable_doc/file_fence.png"),
    textures_path("readable_doc/file_liangyi.png"),
    textures_path("readable_doc/background_file.png"),
    textures_path("readable_doc/ACIA_summary.png"),
    textures_path("readable_doc/file_red_moon.png"),
    textures_path("readable_doc/file_boss.png"),
    textures_path("readable_doc/map_note_1.png"),
    textures_path("readable_doc/map_note_2.png"),
    textures_path("readable_doc/map_note_3.png"),
    textures_path("readable_doc/map_note_4.png"),
    textures_path("readable_doc/map_note_5.png"),
    textures_path("readable_doc/map_note_6.png"),
    textures_path("readable_doc/map_note_7.png"),
    textures_path("readable_doc/map_note_8.png"),
    textures_path("readable_doc/map_note_9.png"),
    textures_path("readable_doc/map_note_10.png"),

    textures_path("boss/boss_father/boss_father_standing.png"),
    textures_path("boss/boss_father/boss_father_idle_1.png"),
    textures_path("boss/boss_father/boss_father_idle_2.png"),
    textures_path("boss/boss_father/boss_father_walking_1.png"),
    textures_path("boss/boss_father/boss_father_walking_2.png"),

    textures_path("boss/boss_father/boss_father_slam_1.png"),
    textures_path("boss/boss_father/boss_father_slam_2.png"),
    textures_path("boss/boss_father/boss_father_slam_3.png"),
    textures_path("boss/boss_father/boss_father_slam_4.png"),
    textures_path("boss/boss_father/boss_father_slam_5.png"),

    textures_path("boss/boss_father/boss_father_doublecombo_1.png"),
    textures_path("boss/boss_father/boss_father_doublecombo_2.png"),
    textures_path("boss/boss_father/boss_father_doublecombo_3.png"),
    textures_path("boss/boss_father/boss_father_doublecombo_4.png"),
    textures_path("boss/boss_father/boss_father_doublecombo_5.png"),

    textures_path("boss/boss_father/boss_father_lungeshove_1.png"),
    textures_path("boss/boss_father/boss_father_lungeshove_2.png"),
    textures_path("boss/boss_father/boss_father_lungeshove_3.png"),

    textures_path("boss/boss_father/boss_father_turnsweep_1.png"),
    textures_path("boss/boss_father/boss_father_turnsweep_2.png"),
    textures_path("boss/boss_father/boss_father_turnsweep_3.png"),
    textures_path("boss/boss_father/boss_father_turnsweep_4.png"),
    textures_path("boss/boss_father/boss_father_turnsweep_5.png"),

    textures_path("boss/boss_father/boss_father_chargerush_1.png"),
    textures_path("boss/boss_father/boss_father_chargerush_2.png"),
    textures_path("boss/boss_father/boss_father_chargerush_3.png"),

    textures_path("boss/boss_father/boss_father_chargerushimpact_1.png"),
    textures_path("boss/boss_father/boss_father_chargerushimpact_2.png"),
    textures_path("boss/boss_father/boss_father_chargerushimpact_3.png"),

    textures_path("boss/boss_father/boss_father_rapidcombo_1.png"),
    textures_path("boss/boss_father/boss_father_rapidcombo_2.png"),
    textures_path("boss/boss_father/boss_father_rapidcombo_3.png"),
    textures_path("boss/boss_father/boss_father_rapidcombo_4.png"),

    textures_path("boss/boss_father/boss_father_disabled.png"),
    textures_path("boss/boss_father/boss_father_revive_1.png"),
    textures_path("boss/boss_father/boss_father_revive_2.png"),
    textures_path("boss/boss_father/boss_father_revive_3.png"),

    textures_path("boss/boss_son/boss_son_idle.png"),
    textures_path("boss/boss_son/boss_son_shield.png"),
    textures_path("boss/boss_son/boss_son_exposed.png"),
    textures_path("boss/boss_son/boss_son_terminal.png"),

    textures_path("enemies/elite/elite_enemy_1.png"),
    textures_path("enemies/elite/elite_enemy_2.png"),
    textures_path("enemies/elite/elite_enemy_standing.png"),
    textures_path("enemies/elite/elite_enemy_stun.png"),
    textures_path("enemies/elite/elite_enemy_death.png"),

    textures_path("environment/gate_boss.png"),
    textures_path("environment/gate_level_1.png"),
    textures_path("environment/gate_level_2.png"),
    textures_path("environment/gate_safe.png"),
    textures_path("environment/warehouse.png"),
    textures_path("environment/trade.png")
};

const std::array<std::string, effect_count> effect_paths = {
    shader_path("coloured"),
    shader_path("egg"),
    shader_path("chicken"),
    shader_path("textured"),
    shader_path("vignette"),
    shader_path("yingxuan_aim_particle"),
    shader_path("projectile_pixel_trail")
};

const std::array<std::pair<GEOMETRY_BUFFER_ID, std::string>, mesh_path_count> mesh_paths = {{
    std::pair<GEOMETRY_BUFFER_ID, std::string>(GEOMETRY_BUFFER_ID::CHICKEN, mesh_path("chicken.obj"))
}};
